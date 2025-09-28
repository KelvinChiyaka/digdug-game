#include "Game.h"
#include "Direction.h"
#include "raylib.h"
#include <string>
#include <array>

// Helper: try common relative paths so it works from project root *and* build/
static std::string FindInResources(const char* filename) {
    const std::array<const char*, 4> roots = { "resources", "../resources", "../../resources", "../../../resources" };
    for (auto root : roots) {
        std::string p = std::string(root) + "/" + filename;
        if (FileExists(p.c_str())) return p;
    }
    return {}; // not found
}

static Texture2D TryLoadTexture(const char* name, bool& outOk) {
    outOk = false;
    std::string p = FindInResources(name);
    if (!p.empty()) {
        Texture2D t = LoadTexture(p.c_str());
        if (t.id != 0) { outOk = true; return t; }
    }
    return Texture2D{}; // zero-initialized (invalid)
}

Game::Game()
: m_grid(GameConstants::Columns, GameConstants::Rows),
  m_player(GameConstants::Columns / 2, GameConstants::Rows / 2),
  m_state(ScreenState::Splash)
{
    m_player.PlaceOn(m_grid);

    m_input.SetRepeatRate(8.0f);    // 8 moves / second when holding key

    // --- LOAD TEXTURES (from resources folder) ---
    m_playerTexture     = TryLoadTexture("digdug.png",        m_hasPlayerTexture);
    m_earthTexture      = TryLoadTexture("earth.png",         m_hasEarthTexture);
    m_redMonsterTexture = TryLoadTexture("red-monster.png",   m_hasRedTexture);

    // Quick proof that “multiple monsters” textures load
    // (later we’ll replace with your Monster class/AI)
    m_monsters = { {3,3}, {12,5}, {20,10} };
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
    m_input.UpdateAndMove(m_player, m_grid); // handle input and move player
}

void Game::Draw() const {
    BeginDrawing();
    ClearBackground(BLACK);
    if (m_state == ScreenState::Splash) DrawSplash();
    else DrawWorld();
    EndDrawing();
}

void Game::DrawSplash() const {
    const int titleSize = 42;
    DrawText("DIG DUG - SECOND SUBMISSION (textures)", 40, 60, titleSize, RAYWHITE);

    DrawText("Press ENTER/SPACE to start the game", 60, 240, 20, RAYWHITE);

    // Show the player texture preview if loaded
    const int t  = GameConstants::Tile;
    const int px = 40, py = 320;
    if (m_hasPlayerTexture) {
        Rectangle src{0, 0, (float)m_playerTexture.width, (float)m_playerTexture.height};
        Rectangle dst{(float)px, (float)py, (float)(t*2), (float)(t*2)};
        DrawTexturePro(m_playerTexture, src, dst, {0,0}, 0.0f, WHITE);
        DrawText("Player texture OK", px + t*2 + 12, py + t/2, 20, GREEN);
    } else {
        DrawCircle(px + t, py + t, (float)t * 0.9f, SKYBLUE);
        DrawText("Player texture MISSING", px + t*2 + 12, py + t/2, 20, RED);
    }
}

void Game::DrawWorld() const {
    DrawGrid();
    DrawPlayer();
    DrawMonsters(); // NEW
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
                // Source rectangle picks the matching piece of the big earth image
                Rectangle src{
                    px * sxPerPx,            // left in source image
                    py * syPerPx,            // top in source image
                    t  * sxPerPx,            // width  in source image
                    t  * syPerPx             // height in source image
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
    if (!m_hasRedTexture) return;
    const int t = GameConstants::Tile;
    for (auto [mx, my] : m_monsters) {
        Rectangle src{0, 0, (float)m_redMonsterTexture.width, (float)m_redMonsterTexture.height};
        Rectangle dst{(float)(mx * t), (float)(my * t), (float)t, (float)t};
        DrawTexturePro(m_redMonsterTexture, src, dst, {0,0}, 0.0f, WHITE);
    }
}
