#include "Game.h"
#include "Direction.h"
#include "ChaserMonster.h"
#include "raylib-cpp.hpp"

#include <string>
#include <array>

// --- path helpers to find resources no matter where you run from ---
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

    // load textures
    m_playerTexture     = TryLoadTexture("digdug.png",        m_hasPlayerTexture);
    m_earthTexture      = TryLoadTexture("earth.png",         m_hasEarthTexture);
    m_redMonsterTexture = TryLoadTexture("red-monster.png",   m_hasRedTexture);
    if (m_hasEarthTexture) SetTextureFilter(m_earthTexture, TEXTURE_FILTER_BILINEAR);

    // --- Spawn monsters (polymorphic) ---
    // Guarantee at least one in the SAME tunnel as the player: dig adjacent and place there.
    int sx = m_player.X() + 1;
    int sy = m_player.Y();
    if (!m_grid.InBounds(sx, sy)) sx = m_player.X() - 1;
    if (m_grid.InBounds(sx, sy)) m_grid.Dig(sx, sy);
    m_monsters.emplace_back(std::make_unique<ChaserMonster>(sx, sy, 2.5f));

    // A couple more elsewhere (ensure they start on tunnels)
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
    if (m_state == ScreenState::Splash) {
        if (m_input.HandleSplashInput()) m_state = ScreenState::Playing;
        return;
    }
    // player movement + digging
    m_input.UpdateAndMove(m_player, m_grid);

    // monsters chase the player through tunnels
    float dt = GetFrameTime();
    for (auto& m : m_monsters) {
        m->Update(m_grid, m_player.X(), m_player.Y(), dt); // polymorphic call
    }
}

void Game::Draw() const {
    BeginDrawing();
    ClearBackground(BLACK);
    if (m_state == ScreenState::Splash) DrawSplash();
    else DrawWorld();
    EndDrawing();
}

void Game::DrawSplash() const {
    const int titleSize = 38;
    DrawText("DIG DUG - Second Submission", 40, 60, titleSize, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);

    // Show texture status
    int y = 300;
    DrawText(m_hasPlayerTexture ? "Player texture OK" : "Player texture MISSING", 60, y, 18, m_hasPlayerTexture ? GREEN : RED); y += 24;
    DrawText(m_hasEarthTexture  ? "Earth texture OK"  : "Earth texture MISSING",  60, y, 18, m_hasEarthTexture  ? GREEN : RED); y += 24;
    DrawText(m_hasRedTexture    ? "Monster texture OK": "Monster texture MISSING",60, y, 18, m_hasRedTexture    ? GREEN : RED);
}

void Game::DrawWorld() const {
    DrawGrid();
    DrawPlayer();
    DrawMonsters();
}

void Game::DrawGrid() const {
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    const int t    = GameConstants::Tile;

    // Size of grid in pixels
    const float gridW = cols * (float)t;
    const float gridH = rows * (float)t;

    // Map grid pixels -> earth.png pixels (so the whole image covers the whole grid once)
    const float sxPerPx = m_hasEarthTexture ? (m_earthTexture.width  / gridW) : 1.0f;
    const float syPerPx = m_hasEarthTexture ? (m_earthTexture.height / gridH) : 1.0f;

    for (std::size_t i = 0; i < m_grid.Count(); ++i) {
        int x  = (int)(i % cols);
        int y  = (int)(i / cols);
        int px = x * t;
        int py = y * t;

        if (m_grid.Get(x, y) == Cell::Earth) {
            if (m_hasEarthTexture) {
                Rectangle src{
                    px * sxPerPx,
                    py * syPerPx,
                    t  * sxPerPx,
                    t  * syPerPx
                };
                Rectangle dst{ (float)px, (float)py, (float)t, (float)t };
                DrawTexturePro(m_earthTexture, src, dst, {0,0}, 0.0f, WHITE);
            } else {
                DrawRectangle(px, py, t, t, Color{139,69,19,255});
            }
        } else {
            DrawRectangle(px, py, t, t, Color{222,184,135,255}); // tunnel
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
