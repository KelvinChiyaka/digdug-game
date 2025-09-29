#include "Game.h"
#include "Direction.h"
#include "ChaserMonster.h"   // your concrete AI
#include "raylib.h"
#include <string>
#include <array>
#include <algorithm>
#include <cmath>

// Digs a horizontal line on row y from x0..x1 (inclusive)
static void DigHLine(EarthGrid& grid, int y, int x0, int x1)
{
    if (x0 > x1) std::swap(x0, x1);
    for (int x = x0; x <= x1; ++x)
        if (grid.InBounds(x, y)) grid.Dig(x, y);
}

// Digs a short horizontal/vertical span centered at (cx,cy)
static void DigSpan(EarthGrid& grid, int cx, int cy, bool horizontal, int halfLen)
{
    for (int d = -halfLen; d <= halfLen; ++d) {
        const int x = horizontal ? (cx + d) : cx;
        const int y = horizontal ? cy : (cy + d);
        if (grid.InBounds(x, y)) grid.Dig(x, y);
    }
}

// --- find resources no matter where you run from ---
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
    if (m_hasRedTexture)    SetTextureFilter(m_redMonsterTexture, TEXTURE_FILTER_POINT);
    if (m_hasEarthTexture)  SetTextureFilter(m_earthTexture, TEXTURE_FILTER_BILINEAR);
    if (m_hasPlayerTexture) SetTextureFilter(m_playerTexture, TEXTURE_FILTER_POINT);

    // spawn monsters (ensure one shares the player's tunnel)
    int sx = m_player.X() + 1, sy = m_player.Y();
    if (!m_grid.InBounds(sx, sy)) sx = m_player.X() - 1;
    if (m_grid.InBounds(sx, sy)) m_grid.Dig(sx, sy);
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(sx, sy, 2.5f));

    int mx1 = GameConstants::Columns - 4, my1 = 3;
    int mx2 = 4, my2 = GameConstants::Rows - 5;
    if (m_grid.InBounds(mx1,my1)) m_grid.Dig(mx1,my1);
    if (m_grid.InBounds(mx2,my2)) m_grid.Dig(mx2,my2);
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(mx1, my1, 2.0f));
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(mx2, my2, 1.8f));
}

Game::~Game() {
    if (m_hasPlayerTexture)   { UnloadTexture(m_playerTexture);     m_hasPlayerTexture = false; }
    if (m_hasEarthTexture)    { UnloadTexture(m_earthTexture);      m_hasEarthTexture  = false; }
    if (m_hasRedTexture)      { UnloadTexture(m_redMonsterTexture); m_hasRedTexture    = false; }
}

void Game::Update() {
    const float dt = GetFrameTime();

    // --- Splash screen ---
    if (m_state == ScreenState::Splash) {
        if (m_input.HandleSplashInput()) {
            // Start with full lives
            m_lives = kStartLives;
            ResetRound();                // start a fresh round
        }
        return;
    }
    // --- Game over screen ---
    if (m_state == ScreenState::GameOver) {
        if (IsKeyPressed(KEY_R)) {
            // Reset lives on full restart
            m_lives = kStartLives;
            ResetRound();
        }
        return;
    }

    // --- Playing ---
    if (m_isInflating) {
        // Player is locked in place while inflating.
        // Stop early if F is released (deflate).
        if (!IsKeyDown(KEY_F)) {
            if (m_inflatingIdx >= 0 && m_inflatingIdx < (int)m_monsters.size())
                m_monsters[m_inflatingIdx]->CancelInflation();
            m_isInflating = false;
            m_inflatingIdx = -1;
            m_bullet.active = false; // hide hose
        } else {
            // Continue pumping — monster may pop.
            if (m_inflatingIdx >= 0 && m_inflatingIdx < (int)m_monsters.size()) {
                bool popped = m_monsters[m_inflatingIdx]->UpdateInflation(dt);
                if (popped) {
                    m_monsters.erase(m_monsters.begin() + m_inflatingIdx);
                    m_isInflating = false;
                    m_inflatingIdx = -1;
                    m_bullet.active = false;
                    // Win condition
                    if (m_monsters.empty()) {
                        m_state  = ScreenState::GameOver;
                        m_result = GameResult::Won;
                        return;
                    }
                }
                // else: keep hose drawn (m_bullet.lastX/Y already on target)
            } else {
                // Safety: invalid index — end session
                m_isInflating = false;
                m_inflatingIdx = -1;
                m_bullet.active = false;
            }
        }
    } else {
        // Normal movement allowed when not inflating
        m_input.UpdateAndMove(m_player, m_grid);

        // Fire harpoon (start)
        if (!m_bullet.active && IsKeyPressed(KEY_F)) {
            m_bullet.Fire(m_player.X(), m_player.Y(), m_player.Facing());
        }

        // Advance harpoon & resolve hits
        if (m_bullet.active) {
            m_bullet.Update(m_grid, dt);

            if (m_bullet.active && m_bullet.lastX >= 0) {
                for (std::size_t i = 0; i < m_monsters.size(); ++i) {
                    auto& mon = m_monsters[i];
                    if (mon->IsDead()) continue;
                    if (mon->X() == m_bullet.lastX && mon->Y() == m_bullet.lastY) {
                        // Begin inflation session: player locks, hose stays connected.
                        mon->BeginInflation();
                        m_isInflating  = true;
                        m_inflatingIdx = static_cast<int>(i);
                        // Start timer NOW (so Draw can show progress/scale)
                        m_inflateStartTime = GetTime();
                        // Keep the tip pinned to the monster
                        m_bullet.lastX = mon->X();
                        m_bullet.lastY = mon->Y();
                        break;
                    }
                }
            }
        }
    }

    // Update other monsters; target one (inflating) does not move.
    for (std::size_t i = 0; i < m_monsters.size(); ++i) {
        if ((int)i == m_inflatingIdx) continue;
        if (m_monsters[i]->IsDead()) continue;
        m_monsters[i]->Update(m_grid, m_player.X(), m_player.Y(), dt);
    }

    // Lose condition: any alive monster collides with player.
    for (const auto& m : m_monsters) {
        if (!m->IsDead() && m->X() == m_player.X() && m->Y() == m_player.Y()) {
            LoseLife();
            return;
        }
    }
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
    DrawText("DIG DUG - Chase & Shoot", 40, 60, titleSize, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);
    DrawText("Move: Arrows   Fire: F   Restart: R", 60, 270, 20, RAYWHITE);

    int y = 320;
    DrawText(m_hasPlayerTexture ? "Player texture OK" : "Player texture MISSING", 60, y, 18, m_hasPlayerTexture ? GREEN : RED); y += 24;
    DrawText(m_hasEarthTexture  ? "Earth texture OK"  : "Earth texture MISSING",  60, y, 18, m_hasEarthTexture  ? GREEN : RED); y += 24;
    DrawText(m_hasRedTexture    ? "Monster texture OK": "Monster texture MISSING",60, y, 18, m_hasRedTexture    ? GREEN : RED);
}

void Game::DrawWorld() const {
    DrawGrid();
    DrawPlayer();
    DrawMonsters();
    DrawBullet();
    DrawLives();   // NEW: HUD on top
}

void Game::DrawGrid() const {
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    const int t    = GameConstants::Tile;

    // Size of grid in pixels
    const float gridW = cols * (float)t;
    const float gridH = rows * (float)t;

    // map grid pixels -> earth.png pixels so the whole image covers the grid once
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
            DrawRectangle(px, py, t, t, Color{222,184,135,255});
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

        // Compute scale: normal 1.0 → bigger as it inflates
        float scale = 1.0f;
        if (m_isInflating && (int)i == m_inflatingIdx) {
            double elapsed = GetTime() - m_inflateStartTime;
            float p = (float)(elapsed / m_timeToPopVis);
            if (p < 0.0f) p = 0.0f; if (p > 1.0f) p = 1.0f;
            // ease a bit and add a tiny wobble
            float eased = p * p * (3.0f - 2.0f * p);   // smoothstep
            scale = 2.0f + 0.6f * eased + 0.05f * (float)std::sin(GetTime() * 12.0);
        }

        // Draw centered with scaling
        if (m_hasRedTexture) {
            Rectangle src{0, 0, (float)m_redMonsterTexture.width, (float)m_redMonsterTexture.height};
            float w = t * scale;
            float h = t * scale;
            Rectangle dst{ px + (t - w)*0.5f, py + (t - h)*0.5f, w, h };
            DrawTexturePro(m_redMonsterTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            // Fallback: scale the block
            float w = t * scale;
            float h = t * scale;
            DrawRectangle((int)(px + (t - w)*0.5f), (int)(py + (t - h)*0.5f),
                          (int)w, (int)h, RED);
        }
    }
}

void Game::DrawBullet() const
{
    if (!m_bullet.active || m_bullet.lastX < 0) return;

    const int t = GameConstants::Tile; // your tile size in pixels
    Vector2 a{ m_player.X()*t + t*0.5f, m_player.Y()*t + t*0.5f };
    Vector2 b{ m_bullet.lastX*t + t*0.5f, m_bullet.lastY*t + t*0.5f };
    // draw a chunky line for the hose/harpoon
    DrawLineEx(a, b, t * 0.25f, YELLOW);
    // tip
    DrawCircleV(b, t * 0.15f, GOLD);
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

void Game::ResetRound()
{
    // 1) State
    m_state  = ScreenState::Playing;
    m_result = GameResult::None;

    // 2) Clear transient stuff
    m_bullet = {};
    m_bullet.active = false;
    m_input.ResetHold();
    m_isInflating = false;
    m_inflatingIdx = -1;

    // 3) Rebuild the grid with the SAME size it already has
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    m_grid = EarthGrid(cols, rows);

    // 4) Place the player (middle row, left-ish column)
    const int startRow = rows / 2;
    const int startCol = cols / 4;
    m_player = DigDug(startCol, startRow);

    // Short starting tunnel for the player (5 tiles wide: startCol-2 .. startCol+2)
    DigSpan(m_grid, startCol, startRow, /*horizontal=*/true, /*halfLen=*/2);

    // 5) Put ONE monster in the SAME tunnel as the player, far away
    const int minGap = 8;                             // tiles away from player
    const int sameX  = std::min(cols - 4, startCol + minGap);

    // Carve a slim horizontal corridor from the player's stub edge to the monster
    DigHLine(m_grid, startRow, startCol + 2, sameX);

    // Spawn the same-tunnel monster
    m_monsters.clear();
    m_monsters.push_back(std::make_unique<ChaserMonster>(sameX, startRow, 1.6f));

    // 6) Spawn THREE more monsters in small pocket tunnels elsewhere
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

        m_monsters.push_back(std::make_unique<ChaserMonster>(mx, my, 1.6f));
    }
}
void Game::LoseLife()
{
    if (m_lives > 0) --m_lives;
    if (m_lives <= 0) {
        m_state  = ScreenState::GameOver;
        m_result = GameResult::Lost;
        return;
    }
    // Lives remain
    ResetRound();
}

void Game::DrawGameOver() const {
    const char* msg = (m_result == GameResult::Won) ? "YOU WIN!" : "GAME OVER!";
    int fontSize = 32;
    int w = MeasureText(msg, fontSize);
    int x = (GameConstants::ScreenW - w) / 2;
    int y = 20;
    DrawRectangle(0, 0, GameConstants::ScreenW, 60, Fade(BLACK, 0.5f));
    DrawText(msg, x, y, fontSize, RAYWHITE);

    DrawText("Press R to restart", 20, GameConstants::ScreenH - 30, 20, RAYWHITE);
}