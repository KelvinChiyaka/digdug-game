#include "Game.h"
#include "Direction.h"
#include "ChaserMonster.h"
#include "raylib-cpp.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

static void DigHLine(EarthGrid& grid, int y, int x0, int x1)
{
    if (x0 > x1) std::swap(x0, x1);
    for (int x = x0; x <= x1; ++x)
        if (grid.InBounds(x, y)) grid.Dig(x, y);
}

static void DigSpan(EarthGrid& grid, int cx, int cy, bool horizontal, int halfLen)
{
    for (int d = -halfLen; d <= halfLen; ++d) {
        const int x = horizontal ? (cx + d) : cx;
        const int y = horizontal ? cy : (cy + d);
        if (grid.InBounds(x, y)) grid.Dig(x, y);
    }
}

// Free utility to find a resource path 
static std::string FindInResources(const char* filename) {
    const std::array<const char*, 4> roots = { "resources", "../resources", "../../resources", "../../../resources" };
    for (auto root : roots) {
        std::string p = std::string(root) + "/" + filename;
        if (FileExists(p.c_str())) return p;
    }
    return {};
}
static Texture2D TryLoadTexture(const char* name, bool& outOk) {
    outOk = false;
    std::string p = FindInResources(name);
    if (!p.empty()) {
        Texture2D t = LoadTexture(p.c_str());
        if (t.id != 0) { outOk = true; return t; }
    }
    return Texture2D{};
}

// ----------------------- GAME IMPLEMENTATION -----------------------
Game::Game()
: m_grid(GameConstants::Columns, GameConstants::Rows),
  m_player(GameConstants::Columns / 2, GameConstants::Rows / 2),
  m_state(ScreenState::Splash)
{
    m_player.PlaceOn(m_grid);
    m_input.SetRepeatRate(8.0f);

    // textures
    m_playerTexture     = TryLoadTexture("digdug.png",        m_hasPlayerTexture);
    m_earthTexture      = TryLoadTexture("earth.png",         m_hasEarthTexture);
    m_redMonsterTexture = TryLoadTexture("red-monster.png",   m_hasRedTexture);
    m_fruitTexture      = TryLoadTexture("fruit.png",         m_hasFruitTexture);
    m_rockTexture = TryLoadTexture("rock.png", m_hasRockTexture);

    if (m_hasEarthTexture)   SetTextureFilter(m_earthTexture, TEXTURE_FILTER_BILINEAR);
    if (m_hasRedTexture)     SetTextureFilter(m_redMonsterTexture, TEXTURE_FILTER_POINT);
    if (m_hasPlayerTexture)  SetTextureFilter(m_playerTexture, TEXTURE_FILTER_POINT);
    if (m_hasFruitTexture)   SetTextureFilter(m_fruitTexture, TEXTURE_FILTER_POINT);
    if (m_hasRockTexture) SetTextureFilter(m_rockTexture, TEXTURE_FILTER_POINT);

    // spawn monsters (ensure one shares the player's tunnel)
    int sx = m_player.X() + 1, sy = m_player.Y();
    if (!m_grid.InBounds(sx, sy)) sx = m_player.X() - 1;
    if (m_grid.InBounds(sx, sy)) m_grid.Dig(sx, sy);
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(sx, sy, 4.0f));

    int mx1 = GameConstants::Columns - 4, my1 = 3;
    int mx2 = 4, my2 = GameConstants::Rows - 5;
    if (m_grid.InBounds(mx1,my1)) m_grid.Dig(mx1,my1);
    if (m_grid.InBounds(mx2,my2)) m_grid.Dig(mx2,my2);
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(mx1, my1, 3.8f));
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(mx2, my2, 3.6f));
    // scoring
    LoadHighScore();
    // fruit placement (centre tile)
    m_fruitX = GameConstants::Columns / 2;
    m_fruitY = GameConstants::Rows    / 2;
    m_fruitActive = false;
    m_nextFruitSpawnTime = GetTime() + 5.0; // first one soon-ish
    SpawnInitialRocks();
}

Game::~Game() {
    // persist high score on exit (safe if unchanged)
    SaveHighScore();
    if (m_hasPlayerTexture)   { UnloadTexture(m_playerTexture);     m_hasPlayerTexture = false; }
    if (m_hasEarthTexture)    { UnloadTexture(m_earthTexture);      m_hasEarthTexture  = false; }
    if (m_hasRedTexture)      { UnloadTexture(m_redMonsterTexture); m_hasRedTexture    = false; }
    if (m_hasFruitTexture)    { UnloadTexture(m_fruitTexture);      m_hasFruitTexture  = false; }
}

// ----------------------- update/draw -----------------------
void Game::Update() {
    const float dt = GetFrameTime();

    switch (m_state) {
        case ScreenState::Splash:    UpdateSplash();           return;
        case ScreenState::GameOver:  UpdateGameOver();         return;
        case ScreenState::Playing:   UpdatePlaying(dt);        return;
    }
}

void Game::UpdateSplash() {
    if (m_input.HandleSplashInput()) {   // resets live + ResetRound()
        m_lives = kStartLives;
        m_score = 0;
        ResetRound();
    }
}

void Game::UpdateMonsters(float dt) {
    for (std::size_t i = 0; i < m_monsters.size(); ++i) {
        if ((int)i == m_inflatingIdx) continue;
        if (m_monsters[i]->IsDead()) continue;
        m_monsters[i]->Update(m_grid, m_player.X(), m_player.Y(), dt);
    }
}

void Game::CheckPlayerMonsterCollision() {
    for (const auto& m : m_monsters) {
        if (!m->IsDead() && m->X() == m_player.X() && m->Y() == m_player.Y()) {
            LoseLife();
            return;
        }
    }
}

void Game::UpdatePlaying(float dt) {
    if (m_isInflating) {
        HandleInflation(dt);
    } else {
        HandleMovementAndDigPoints();
        HandleShootingAndHits(dt);
    }

    UpdateMonsters(dt);          
    UpdateFruit(dt);
    UpdateRocks(dt);
    CheckPlayerMonsterCollision(); 
}

void Game::UpdateGameOver() {
    if (IsKeyPressed(KEY_R)) {
        m_lives = kStartLives;
        m_score = 0;
        ResetRound();
    }
}

void Game::HandleInflation(float dt) {
    if (!IsKeyDown(KEY_F)) {
        if (m_inflatingIdx >= 0 && m_inflatingIdx < (int)m_monsters.size()){
            m_monsters[m_inflatingIdx]->CancelInflation();

           const auto& mon = m_monsters[m_inflatingIdx];
            m_bullet.lastX = mon->X();
            m_bullet.lastY = mon->Y();
            m_bullet.ropeHold = m_bullet.ropeHoldMax;
        } 

        m_isInflating = false;
        m_inflatingIdx = -1;
        m_bullet.active = false;
        return;
    }

    if (m_inflatingIdx >= 0 && m_inflatingIdx < (int)m_monsters.size()) {
        bool popped = m_monsters[m_inflatingIdx]->UpdateInflation(dt);
        if (popped) {
            AddScore(POINT_KILL);
            m_monsters.erase(m_monsters.begin() + m_inflatingIdx);
            m_isInflating = false;
            m_inflatingIdx = -1;
            m_bullet.active = false;
            CheckWinAfterPop();
        }
    } else {
        // safety reset
        m_isInflating = false;
        m_inflatingIdx = -1;
        m_bullet.active = false;
    }
}

void Game::CheckWinAfterPop() {
    if (m_monsters.empty()) {
        m_state  = ScreenState::GameOver;
        m_result = GameResult::Won;
    }
}

void Game::HandleMovementAndDigPoints() {
    const int prevX = m_player.X();
    const int prevY = m_player.Y();

    m_input.UpdateAndMove(m_player, m_grid);

    // Award dig points when first visiting a dug tile
    if (m_player.X() != prevX || m_player.Y() != prevY) {
        const int cols = m_grid.Columns();
        const int idx = m_player.Y() * cols + m_player.X();
        if (idx >= 0 && idx < (int)m_visited.size()) {
            if (m_grid.IsDug(m_player.X(), m_player.Y()) && m_visited[idx] == 0) {
                m_visited[idx] = 1;
                AddScore(POINT_DIG);
            }
        }
    }
}

void Game::HandleShootingAndHits(float dt) {
    // Fire input
    if (!m_bullet.active && IsKeyPressed(KEY_F)) {
        m_bullet.Fire(m_player.X(), m_player.Y(), m_player.Facing());
    }

    // Always update so ropeHold, can decay even when inactive
    m_bullet.Update(m_grid, dt);
    if (!m_bullet.active || m_bullet.lastX < 0) return;

    // Resolve hits only when the projectile is active and has a valid tip
    for (std::size_t i = 0; i < m_monsters.size(); ++i) {
        auto& mon = m_monsters[i];
        if (mon->IsDead()) continue;

        if (mon->X() == m_bullet.lastX && mon->Y() == m_bullet.lastY) {
            // Start inflation, rope stays visible via DrawBullet() inflating branch
            mon->BeginInflation();
            m_isInflating      = true;
            m_inflatingIdx     = static_cast<int>(i);
            m_bullet.active    = false;           
            m_inflateStartTime = GetTime();    
            break;
        }
    }
}


// earth beneath a tile means "supported"; ground counts as support
bool Game::TileIsSupported(int x, int y) const {
    const int rows = m_grid.Rows();
    if (y + 1 >= rows) return true; // bottom of map = support
    return m_grid.Get(x, y + 1) == Cell::Earth;
}

// resolve crushes at a tile, player or monsters
void Game::ResolveRockCrushAt(int rx, int ry) {
    if (m_player.X() == rx && m_player.Y() == ry) {
        LoseLife();
        return;
    }
    for (auto& m : m_monsters) {
        if (m->IsDead()) continue;
        if (m->X() == rx && m->Y() == ry) {
            m->KillInstant();
            AddScore(POINT_KILL);
        }
    }
}

void Game::UpdateRocks(float dt) {
    const double now = GetTime();

    for (auto& r : m_rocks) {
        switch (r.state) {
        case RockState::Resting: {
            // If player digs out the tile beneath, rock becomes unsupported and starts shaking
            const bool supported = TileIsSupported(r.x, r.y);
            if (!supported) {
                r.state = RockState::Shaking;
                r.shakeUntil = now + 0.5; // half second warning
            }
            break;
        }
        case RockState::Shaking: {
            if (TileIsSupported(r.x, r.y)) {
                r.state = RockState::Resting;
                break;
            }
            // If timer elapses and still unsupported, start falling
            if (now >= r.shakeUntil) {
                r.state = RockState::Falling;
                r.fallAcc = 0.0f;
            }
            break;
        }
        case RockState::Falling: {
            // Accumulate vertical fall in tiles
            r.fallAcc += r.fallSpeedTilesPerSec * dt;

            while (r.fallAcc >= 1.0f) {
                r.fallAcc -= 1.0f;

                const int nx = r.x;
                const int ny = r.y + 1;

                // If out of bounds or hits earth, it stops here and smashes
                if (!m_grid.InBounds(nx, ny) || m_grid.Get(nx, ny) == Cell::Earth) {
                    r.state = RockState::Smashed;
                    // Resolve crush at the last valid tile
                    ResolveRockCrushAt(r.x, r.y);
                    break;
                }

                // Move one tile down through tunnel space
                r.y = ny;

                // Anything in the tile we just entered is crushed
                ResolveRockCrushAt(r.x, r.y);
                // If the player got crushed, LoseLife, already early-returns the frame;
                // a falling rock can continue crushing monsters in this frame.
            }
            break;
        }
        case RockState::Smashed:
            break;
        }
    }

    // delete smashed rocks
    m_rocks.erase(std::remove_if(m_rocks.begin(), m_rocks.end(),
    [](const Rock& r){ return r.state == RockState::Smashed; }),
    m_rocks.end());
}

void Game::Draw() const {
    BeginDrawing();
    ClearBackground(BLACK);
    if (m_state == ScreenState::Splash) DrawSplash();
    else {
        DrawWorld();
        if (m_state == ScreenState::GameOver) DrawGameOver();
    }
    EndDrawing();
}

void Game::DrawSplash() const {
    const int titleSize = 38;
    DrawText("DIG DUG - Second Submission", 40, 60, titleSize, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);
    DrawText("Move: Arrows   Fire: F   Restart: R", 60, 270, 20, RAYWHITE);
    DrawText("Press and hold F to explode the monsters", 60, 300, 20, RAYWHITE);
    DrawText("DigDug only fires in the direction that it is facing", 60, 330, 20, RAYWHITE);
    DrawText("Rocks fall and crash the monsters including dig-dug if not careful", 60, 360, 20, RAYWHITE);
}

void Game::DrawWorld() const {
    DrawGrid();
    DrawPlayer();
    DrawMonsters();
    DrawBullet();
    DrawFruit();
    DrawLives();
    DrawScore();
    DrawRocks();
}

void Game::DrawGrid() const {
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    const int t    = GameConstants::Tile;

    const float gridW = cols * (float)t;
    const float gridH = rows * (float)t;

    const float sxPerPx = m_hasEarthTexture ? (m_earthTexture.width  / gridW) : 1.0f;
    const float syPerPx = m_hasEarthTexture ? (m_earthTexture.height / gridH) : 1.0f;

    for (std::size_t i = 0; i < m_grid.Count(); ++i) {
        int x  = (int)(i % cols);
        int y  = (int)(i / cols);
        int px = x * t;
        int py = y * t;

        if (m_grid.Get(x, y) == Cell::Earth) {
            if (m_hasEarthTexture) {
                Rectangle src{ px * sxPerPx, py * syPerPx, t * sxPerPx, t * syPerPx };
                Rectangle dst{ (float)px, (float)py, (float)t, (float)t };
                DrawTexturePro(m_earthTexture, src, dst, {0,0}, 0.0f, WHITE);
            } else {
                DrawRectangle(px, py, t, t, Color{139,69,19,255});
            }
        } else {
            DrawRectangle(px, py, t, t, BLACK);
        }
    }
}

void Game::DrawPlayer() const {
    const int t  = GameConstants::Tile;
    const int px = m_player.X() * t;
    const int py = m_player.Y() * t;
    if (m_hasPlayerTexture) {
        Rectangle src{0, 0, (float)m_playerTexture.width, (float)m_playerTexture.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        DrawTexturePro(m_playerTexture, src, dst, {0,0}, 0.0f, WHITE);
    } else {
        DrawCircle(px + t/2, py + t/2, (float)t * 0.4f, SKYBLUE);
    }
}

void Game::DrawMonsters() const {
    const int t = GameConstants::Tile;
    for (std::size_t i = 0; i < m_monsters.size(); ++i) {
        const auto& mon = m_monsters[i];
        if (mon->IsDead()) continue;

        const int px = mon->X() * t;
        const int py = mon->Y() * t;

        float scale = 1.0f;
        if (m_isInflating && (int)i == m_inflatingIdx) {
            double elapsed = GetTime() - m_inflateStartTime;
            float p = (float)(elapsed / m_timeToPopVis);
            if (p < 0.0f) p = 0.0f; if (p > 1.0f) p = 1.0f;
            float eased = p * p * (3.0f - 2.0f * p);   // smoothstep
            scale = 2.0f + 0.6f * eased + 0.05f * (float)std::sin(GetTime() * 12.0);
        }

        if (m_hasRedTexture) {
            Rectangle src{0, 0, (float)m_redMonsterTexture.width, (float)m_redMonsterTexture.height};
            float w = t * scale;
            float h = t * scale;
            Rectangle dst{ px + (t - w)*0.5f, py + (t - h)*0.5f, w, h };
            DrawTexturePro(m_redMonsterTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            float w = t * scale;
            float h = t * scale;
            DrawRectangle((int)(px + (t - w)*0.5f), (int)(py + (t - h)*0.5f), (int)w, (int)h, RED);
        }
    }
}

void Game::DrawBullet() const
{
    const int t = GameConstants::Tile;

    const bool inflating =
        m_isInflating && m_inflatingIdx >= 0 &&
        m_inflatingIdx < (int)m_monsters.size();

    // Check whether we have a valid endpoint from the projectile?
    const bool hasTip = (m_bullet.lastX >= 0 && m_bullet.lastY >= 0);

    // Checking if there is anything to draw
    if (!inflating && !m_bullet.active && !(hasTip && m_bullet.ropeHold > 0.0f)) return;

    const Vector2 a{ m_player.X()*t + t*0.5f, m_player.Y()*t + t*0.5f };
    Vector2 b{};

    if (inflating) {
        const auto& mon = m_monsters[m_inflatingIdx];
        b = { mon->X()*t + t*0.5f, mon->Y()*t + t*0.5f };
    }
    
    else if (m_bullet.active && hasTip) {
        b = { m_bullet.lastX*t + t*0.5f, m_bullet.lastY*t + t*0.5f };
        }   
        else if (hasTip && m_bullet.ropeHold > 0.0f) {
            const float k = 1.0f - (m_bullet.ropeHold / m_bullet.ropeHoldMax); 
            const Vector2 tip{ m_bullet.lastX*t + t*0.5f, m_bullet.lastY*t + t*0.5f };
            b = { a.x + (tip.x - a.x) * (1.0f - k), a.y + (tip.y - a.y) * (1.0f - k) };
            } 
            else {
        return;
    }

    // Thicker while inflating
    const float ropeThickness = inflating ? (t * 0.28f) : (t * 0.18f);

    DrawLineEx(a, b, ropeThickness, YELLOW);
    DrawCircleV(b, t * 0.15f, GOLD);
}


// draw rocks
void Game::DrawRocks() const {
    const int t = GameConstants::Tile;

    for (const auto& r : m_rocks) {
        const int px = r.x * t;
        const int py = r.y * t;

        // shaking rocks 
        float offset = 0.0f;
        if (r.state == RockState::Shaking) {
            offset = (std::sin(GetTime() * 40.0) > 0.0) ? 1.0f : -1.0f;
        }

        if (m_hasRockTexture) {
            Rectangle src{0,0,(float)m_rockTexture.width,(float)m_rockTexture.height};
            Rectangle dst{(float)px + offset, (float)py, (float)t, (float)t};
            DrawTexturePro(m_rockTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            
            Color c = (r.state == RockState::Smashed) ? Color{120,120,120,255}
            : Color{180,180,180,255};
            DrawRectangle(px + (int)offset, py, t, t, c);
        }
    }
}

void Game::DrawLives() const
{
    if (m_lives <= 0) return;

    const int t   = GameConstants::Tile;
    const int pad = 10;
    const int gap = 6;
    const int icon = (int)(t * 0.8f);
    const int y = pad;

    for (int i = 0; i < m_lives; ++i) {
        int x = GameConstants::ScreenW - pad - (i+1)*icon - i*gap;
        if (m_hasPlayerTexture) {
            Rectangle src{0, 0, (float)m_playerTexture.width, (float)m_playerTexture.height};
            Rectangle dst{(float)x, (float)y, (float)icon, (float)icon};
            DrawTexturePro(m_playerTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            DrawCircle(x + icon/2, y + icon/2, icon * 0.4f, SKYBLUE);
        }
    }
}

void Game::DrawScore() const
{
    const int pad = 10;
    const int fs  = 22;
    DrawText(TextFormat("SCORE: %d", m_score), pad, pad, fs, RAYWHITE);
    DrawText(TextFormat("HI: %d", m_highScore), pad, pad + fs + 4, 20, Color{255, 215, 0, 255});
}

void Game::DrawFruit() const
{
    if (!m_fruitActive) return;

    const int t = GameConstants::Tile;
    const int px = m_fruitX * t;
    const int py = m_fruitY * t;

    if (m_hasFruitTexture) {
        Rectangle src{0, 0, (float)m_fruitTexture.width, (float)m_fruitTexture.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        DrawTexturePro(m_fruitTexture, src, dst, {0,0}, 0.0f, WHITE);
    } else {
        DrawCircle(px + t/2, py + t/2, (float)t * 0.35f, ORANGE);
    }
}





void Game::ResetRound()
{
    //  State
    m_state  = ScreenState::Playing;
    m_result = GameResult::None;

    //  Clear transient stuff
    m_bullet = {};
    m_bullet.active = false;
    m_input.ResetHold();
    m_isInflating = false;
    m_inflatingIdx = -1;

    //  Rebuild the grid with the SAME size it already has
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    m_grid = EarthGrid(cols, rows);

    //  Place the player 
    const int startRow = rows / 2;
    const int startCol = cols / 4;
    m_player = DigDug(startCol, startRow);

    // Short starting tunnel for the player 
    DigSpan(m_grid, startCol, startRow, true, 2);

    //  Put ONE monster in the SAME tunnel as the player, far away
    const int minGap = 8;
    const int sameX  = std::min(cols - 4, startCol + minGap);

    DigHLine(m_grid, startRow, startCol + 2, sameX);

    // Spawn the same-tunnel monster
    m_monsters.clear();
    m_monsters.push_back(std::make_unique<ChaserMonster>(sameX, startRow, 3.0f));

    //  Spawn THREE more monsters in small pocket tunnels elsewhere
    auto farEnough = [&](int x, int y) {
        int d1 = std::abs(x - startCol) + std::abs(y - startRow);
        int d2 = std::abs(x - sameX)    + std::abs(y - startRow);
        return d1 >= 10 && d2 >= 10;
    };

    auto randCol = [&](){ return GetRandomValue(3, cols - 4); };
    auto randRow = [&](){ return GetRandomValue(2, rows - 3); };

    const int numExtra = 3;
    for (int i = 0; i < numExtra; ++i) {
        int mx, my;
        do { mx = randCol(); my = randRow(); } while (!farEnough(mx, my));

        const bool horizontal = (i % 2 == 0);
        const int halfLen = 2; // 5-tile pocket
        DigSpan(m_grid, mx, my, horizontal, halfLen);

        m_monsters.push_back(std::make_unique<ChaserMonster>(mx, my, 3.0f));
    }

    SpawnInitialRocks();

    //  Rebuild "visited" from current tunnels so only NEW digging earns points
    InitVisitedFromGrid();

    //  Fruit scheduling continues across lives
    if (!m_fruitActive && m_nextFruitSpawnTime <= 0.0) {
        m_nextFruitSpawnTime = GetTime() + 5.0; 
    }
}

void Game::LoseLife()
{
    if (m_lives > 0) --m_lives;
    if (m_lives <= 0) {
        if (m_score > m_highScore) { m_highScore = m_score; SaveHighScore(); }
        m_state  = ScreenState::GameOver;
        m_result = GameResult::Lost;
        return;
    }
    ResetRound();
}
// ----------------------- score / highscore -----------------------
void Game::AddScore(int pts)
{
    m_score += pts;
    if (m_score > m_highScore) {
        m_highScore = m_score;
        SaveHighScore();
    }
}
void Game::LoadHighScore()
{
    std::ifstream in("highscore.txt");
    if (in) {
        int x = 0;
        in >> x;
        if (in) m_highScore = std::max(0, x);
    } else {
        m_highScore = 0;
    }
}
void Game::SaveHighScore() const
{
    std::ofstream out("highscore.txt", std::ios::trunc);
    if (out) out << m_highScore;
}
// ----------------------- fruit logic -----------------------
void Game::UpdateFruit(float)
{
    const double now = GetTime();
    // Spawn if it's time
    if (!m_fruitActive && now >= m_nextFruitSpawnTime) {
        m_fruitActive = true;
        m_fruitDespawnTime = now + FRUIT_VISIBLE_SECS;
    }
    if (m_fruitActive && now >= m_fruitDespawnTime) {
        m_fruitActive = false;
        ScheduleNextFruit(now);
    }
    if (m_fruitActive && m_player.X() == m_fruitX && m_player.Y() == m_fruitY) {
        AddScore(POINT_FRUIT);
        m_fruitActive = false;
        ScheduleNextFruit(now);
    }
}
void Game::ScheduleNextFruit(double now)
{
    int delay = GetRandomValue(FRUIT_RESPAWN_MIN_SEC, FRUIT_RESPAWN_MAX_SEC);
    m_nextFruitSpawnTime = now + (double)delay;
}

// place a handful of rocks on earth with earth beneath them
void Game::SpawnInitialRocks() {
    m_rocks.clear();

    // Place 4–6 rocks at spaced locations, ensuring earth beneath
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();

    auto placeRock = [&](int rx, int ry) {
        if (!m_grid.InBounds(rx, ry)) return;
        // Don’t place in tunnels, we want them embedded in earth initially
        if (m_grid.Get(rx, ry) != Cell::Earth) return;
        // Ensure there is earth below to start supported
        const bool hasFloor = (ry + 1 >= rows) || (m_grid.Get(rx, ry + 1) == Cell::Earth);
        if (!hasFloor) return;
        m_rocks.push_back(Rock{rx, ry, RockState::Resting, 0.0, 12.0f, 0.0f});
    };

    placeRock(cols / 3,  rows / 4);
    placeRock(2*cols/3, rows / 3);
    placeRock(cols / 2,  rows / 2 - 2);
    placeRock(cols / 4,  2*rows/3);
    placeRock(3*cols/4,  rows / 2);

}

// ----------------------- visited / digging -----------------------
void Game::InitVisitedFromGrid()
{
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    m_visited.assign((size_t)(cols * rows), 0);
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            if (m_grid.IsDug(x, y)) {
                m_visited[(size_t)(y * cols + x)] = 1; // pre-existing tunnels won't score
            }
        }
    }
}

// ----------------------- game over banner -----------------------
void Game::DrawGameOver() const {
    const char* msg = (m_result == GameResult::Won) ? "YOU WIN!" : "GAMEOVER!";
    int fontSize = 32;
    int w = MeasureText(msg, fontSize);
    int x = (GameConstants::ScreenW - w) / 2;
    int y = 20;
    DrawRectangle(0, 0, GameConstants::ScreenW, 60, Fade(BLACK, 0.5f));
    DrawText(msg, x, y, fontSize, RAYWHITE);

    DrawText("Press R to restart", 20, GameConstants::ScreenH - 30, 20, RAYWHITE);
}
