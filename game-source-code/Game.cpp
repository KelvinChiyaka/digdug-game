#include "Game.h"
#include "Direction.h"
#include "ChaserMonster.h"   
#include "raylib-cpp.hpp"
#include <string>
#include <array>
#include <algorithm>

// Digs a horizontal line on row y from x0..x1 (inclusive)
static void DigHLine(EarthGrid& grid, int y, int x0, int x1)
{
    if (x0 > x1) std::swap(x0, x1);
    for (int x = x0; x <= x1; ++x)
        if (grid.InBounds(x, y)) grid.Dig(x, y);
}


// Helper to dig a span of tiles in the grid, centered at (cx,cy).
static void DigSpan(EarthGrid& grid, int cx, int cy, bool horizontal, int halfLen)
{
    for (int d = -halfLen; d <= halfLen; ++d) {
        const int x = horizontal ? (cx + d) : cx;
        const int y = horizontal ? cy : (cy + d);
        if (grid.InBounds(x, y)) grid.Dig(x, y);
    }
}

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

    m_playerTexture     = TryLoadTexture("digdug.png",        m_hasPlayerTexture);
    m_earthTexture      = TryLoadTexture("earth.png",         m_hasEarthTexture);
    m_redMonsterTexture = TryLoadTexture("red-monster.png",   m_hasRedTexture);
    if (m_hasEarthTexture) SetTextureFilter(m_earthTexture, TEXTURE_FILTER_BILINEAR);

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
            ResetRound();                // start a fresh round
        }
        return;
    }

    // --- Game over screen ---
    if (m_state == ScreenState::GameOver) {
        if (IsKeyPressed(KEY_R)) {
            ResetRound();
        }
        return;
    }

    m_input.UpdateAndMove(m_player, m_grid);

    // Fire harpoon
    if (!m_bullet.active && IsKeyPressed(KEY_F)) {
        m_bullet.Fire(m_player.X(), m_player.Y(), m_player.Facing());
    }


    if (m_bullet.active) {
        m_bullet.Update(m_grid, dt);

        if (m_bullet.active && m_bullet.lastX >= 0) {
            for (std::size_t i = 0; i < m_monsters.size(); ++i) {
                if (m_monsters[i]->X() == m_bullet.lastX &&
                    m_monsters[i]->Y() == m_bullet.lastY) {
                    // Hit a monster: remove it and stop the harpoon
                    m_monsters.erase(m_monsters.begin() + i);
                    m_bullet.active = false;
                    break;
                }
            }
            // Win condition
            if (m_monsters.empty()) {
                m_state  = ScreenState::GameOver;
                m_result = GameResult::Won;
                return;
            }
        }
    }

    // Update monsters, then check collision with player (lose condition)
    for (auto& m : m_monsters)
        m->Update(m_grid, m_player.X(), m_player.Y(), dt);

    for (const auto& m : m_monsters) {
        if (m->X() == m_player.X() && m->Y() == m_player.Y()) {
            m_state  = ScreenState::GameOver;
            m_result = GameResult::Lost;
            break;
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
    DrawText("DIG DUG - Second Submission", 40, 60, titleSize, RAYWHITE);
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
}

void Game::DrawGrid() const {
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    const int t    = GameConstants::Tile;

    // Size of grid in pixels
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
    for (const auto& m : m_monsters) {
        const int px = m->X() * t;
        const int py = m->Y() * t;
        if (m_hasRedTexture) {
            Rectangle src{0, 0, (float)m_redMonsterTexture.width, (float)m_redMonsterTexture.height};
            Rectangle dst{(float)px, (float)py, (float)t, (float)t};
            DrawTexturePro(m_redMonsterTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            DrawRectangle(px, py, t, t, RED);
        }
    }
}

void Game::DrawBullet() const
{
    if (!m_bullet.active || m_bullet.lastX < 0) return;

    const int t = GameConstants::Tile; // your tile size in pixels

    Vector2 a{ m_player.X()*t + t*0.5f, m_player.Y()*t + t*0.5f };
    Vector2 b{ m_bullet.lastX*t + t*0.5f, m_bullet.lastY*t + t*0.5f };

    DrawLineEx(a, b, t * 0.25f, YELLOW);
    // tip
    DrawCircleV(b, t * 0.15f, GOLD);
}

void Game::DrawGameOver() const {
    const char* msg = (m_result == GameResult::Won) ? "YOU WIN!" : "GameOver!";
    int fontSize = 32;
    int w = MeasureText(msg, fontSize);
    int x = (GameConstants::ScreenW - w) / 2;
    int y = 20;
    DrawRectangle(0, 0, GameConstants::ScreenW, 60, Fade(BLACK, 0.5f));
    DrawText(msg, x, y, fontSize, RAYWHITE);

    DrawText("Press R to restart", 20, GameConstants::ScreenH - 30, 20, RAYWHITE);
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

    // 5) Put ONE monster in the SAME tunnel as the player,
    // far enough away to avoid an instant collision.
    const int minGap = 8;                             // tiles away from player
    const int sameX  = std::min(cols - 4, startCol + minGap);

    // Carve a slim horizontal corridor from the player's stub edge to the monster
    DigHLine(m_grid, startRow, startCol + 2, sameX);

    // Spawn the same-tunnel monster
    m_monsters.clear();
    m_monsters.push_back(std::make_unique<ChaserMonster>(sameX, startRow, 1.6f));

    // 6) Spawn THREE more monsters in small pocket tunnels elsewhere
    auto farEnough = [&](int x, int y) {
        // keep spawns away from both the player position and the same-tunnel monster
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




