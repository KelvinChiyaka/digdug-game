/**
 * @file Game.cpp
 * @brief Implements the Game class: construction, update steps, scoring, fruit, rocks, and draw delegation.
 */

#include "Game.h"
#include "Direction.h"
#include "ChaserMonster.h"
#include "raylib-cpp.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

/**
 * @brief Dig a horizontal tunnel segment (inclusive).
 * @param grid EarthGrid to modify.
 * @param y Row to dig.
 * @param x0 Start column (tile).
 * @param x1 End column (tile).
 */
static void DigHLine(EarthGrid& grid, int y, int x0, int x1)
{
    if (x0 > x1) std::swap(x0, x1);
    for (int x = x0; x <= x1; ++x)
        if (grid.InBounds(x, y)) grid.Dig(x, y);
}

/**
 * @brief Dig a cross “span” with configurable orientation and half-length.
 * @param grid EarthGrid to modify.
 * @param cx Center x (tile).
 * @param cy Center y (tile).
 * @param horizontal If true, span along X; otherwise along Y.
 * @param halfLen Half length on each side of center (total length = 2*halfLen+1).
 */
static void DigSpan(EarthGrid& grid, int cx, int cy, bool horizontal, int halfLen)
{
    for (int d = -halfLen; d <= halfLen; ++d) {
        const int x = horizontal ? (cx + d) : cx;
        const int y = horizontal ? cy : (cy + d);
        if (grid.InBounds(x, y)) grid.Dig(x, y);
    }
}

/**
 * @brief Search common resource roots for a file.
 * @param filename File to locate (relative).
 * @return Resolved path or empty string if not found.
 */
static std::string FindInResources(const char* filename) {
    const std::array<const char*, 4> roots = { "resources", "../resources", "../../resources", "../../../resources" };
    for (auto root : roots) {
        std::string p = std::string(root) + "/" + filename;
        if (FileExists(p.c_str())) return p;
    }
    return {};
}

/**
 * @brief Attempt to load a texture by name from resources.
 * @param name File name within resources.
 * @param[out] outOk Set true if the load succeeded.
 * @return Texture2D (id==0 if load failed).
 */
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
: m_grid(GameConstants::Columns, GameConstants::Rows),m_player(GameConstants::Columns / 2, GameConstants::Rows / 2),
m_state(ScreenState::Splash)
{
    // Initial placement & input repeat
    m_player.PlaceOn(m_grid);
    m_input.SetRepeatRate(8.0f);

    // Load textures if present in resources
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

    // Spawn monsters, ensure one shares the player's tunnel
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

/**
 * @brief Handle Splash screen input to start the game.
 */
void Game::UpdateSplash() {
    if (m_input.HandleSplashInput()) {   
        m_lives = kStartLives;
        m_score = 0;
        ResetRound();
    }
}

/**
 * @brief Tick non-inflating monsters so they continue to chase.
 * @param dt Delta time (seconds).
 */
void Game::UpdateMonsters(float dt) {
    for (std::size_t i = 0; i < m_monsters.size(); ++i) {
        if ((int)i == m_inflatingIdx) continue;
        if (m_monsters[i]->IsDead()) continue;
        m_monsters[i]->Update(m_grid, m_player.X(), m_player.Y(), dt);
    }
}

/**
 * @brief Lose a life if any monster shares the player's tile.
 */
void Game::CheckPlayerMonsterCollision() {
    for (const auto& m : m_monsters) {
        if (!m->IsDead() && m->X() == m_player.X() && m->Y() == m_player.Y()) {
            LoseLife();
            return;
        }
    }
}

/**
 * @brief Main gameplay loop (while Playing).
 * @param dt Delta time (seconds).
 */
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

/**
 * @brief Handle restart on GameOver screen.
 */
void Game::UpdateGameOver() {
    if (IsKeyPressed(KEY_R)) {
        m_lives = kStartLives;
        m_score = 0;
        ResetRound();
    }
}

/**
 * @brief Handle inflation progress/cancel/pop while the pump key is held.
 * @param dt Delta time (seconds).
 */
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

/**
 * @brief If all monsters are gone after a pop, set win result and go to GameOver.
 */
void Game::CheckWinAfterPop() {
    if (m_monsters.empty()) {
        m_state  = ScreenState::GameOver;
        m_result = GameResult::Won;
    }
}

/**
 * @brief Move the player and award points on first-time dug tiles.
 */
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

/**
 * @brief Handle shooting and resolve hits; keep rope linger timing updated.
 * @param dt Delta time (seconds).
 */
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

/**
 * @brief True if the tile under (x,y) is earth or the map bottom (support).
 * @param x X tile.
 * @param y Y tile.
 */
bool Game::TileIsSupported(int x, int y) const {
    const int rows = m_grid.Rows();
    if (y + 1 >= rows) return true; // bottom of map = support
    return m_grid.Get(x, y + 1) == Cell::Earth;
}

/**
 * @brief Resolve crush at (rx, ry) for player or monsters.
 * @param rx Tile x.
 * @param ry Tile y.
 */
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

/**
 * @brief Update rocks: detect support, shake, fall with crush, and remove smashed.
 * @param dt Delta time (seconds).
 */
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

/**
 * @brief Delegate draw to Presenter/Renderer.
 */
void Game::Draw() const noexcept {
    m_renderer.Draw(*this);
}

/**
 * @brief Reset a round (grid, player, monsters, rocks, visited, fruit schedule).
 */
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

/**
 * @brief Decrement life, update high score, and either reset or end the game.
 */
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

/**
 * @brief Add points and persist high score if improved.
 * @param pts Points to add (>=0).
 */
void Game::AddScore(int pts)
{
    m_score += pts;
    if (m_score > m_highScore) {
        m_highScore = m_score;
        SaveHighScore();
    }
}

/**
 * @brief Load high score from disk (best-effort).
 */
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

/**
 * @brief Save high score to disk (best-effort).
 */
void Game::SaveHighScore() const
{
    std::ofstream out("highscore.txt", std::ios::trunc);
    if (out) out << m_highScore;
}

// ----------------------- fruit logic -----------------------

/**
 * @brief Step fruit spawn/despawn timers and resolve pick-ups.
 * @param dt Delta time (unused).
 */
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

/**
 * @brief Randomize the next fruit spawn time after [min,max] seconds.
 * @param now Current time.
 */
void Game::ScheduleNextFruit(double now)
{
    int delay = GetRandomValue(FRUIT_RESPAWN_MIN_SEC, FRUIT_RESPAWN_MAX_SEC);
    m_nextFruitSpawnTime = now + (double)delay;
}

/**
 * @brief Spawn a handful of initial rocks on valid earth with earth beneath.
 */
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

/**
 * @brief Initialize m_visited from the current tunnels so only new digs score.
 */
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