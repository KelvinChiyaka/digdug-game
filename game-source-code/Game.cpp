#include "Game.h"
#include "Direction.h" 
#include "raylib.h"

Game::Game()
: m_grid(GameConstants::Columns, GameConstants::Rows),
  m_player(GameConstants::Columns / 2, GameConstants::Rows / 2),
  m_state(ScreenState::Splash) {

    m_player.PlaceOn(m_grid);

    
    m_input.SetRepeatRate(8.0f);    // 8 moves / second when holding key

    
    if (FileExists("assets/digdug.png")) {  // Try to load player texture
        m_playerTexture = LoadTexture("assets/digdug.png");
        m_hasTexture = m_playerTexture.id != 0;
    }
}

Game::~Game() {
    if (m_hasTexture) {
        UnloadTexture(m_playerTexture);
        m_hasTexture = false;
    }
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
    // title and instructions
    const int titleSize = 42;
    DrawText("DIG DUG - FIRST SUBMISSION", 40, 60, titleSize, RAYWHITE);

    DrawText("Controls:", 40, 140, 24, RAYWHITE);
    DrawText("Press respective arrows to move dig-dug in the wanted direction", 60, 180, 20, RAYWHITE);
    DrawText("Hold Arrow to move continuously in that direction", 60, 210, 20, GRAY);
    DrawText("Press ENTER/SPACE to start the game", 60, 240, 20, RAYWHITE);
    DrawText("Press ESC to Quit", 60, 270, 20, RAYWHITE);

    // player sprite or circle
    const int t = GameConstants::Tile;
    const int px = 40;
    const int py = 320;
    if (m_hasTexture) {
        Rectangle src{0, 0, (float)m_playerTexture.width, (float)m_playerTexture.height};
        Rectangle dst{(float)px, (float)py, (float)(t*2), (float)(t*2)};
        Vector2   origin{0, 0};
        DrawTexturePro(m_playerTexture, src, dst, origin, 0.0f, WHITE);
        DrawText("Player", px + t*2 + 12, py + t/2, 20, RAYWHITE);
    } else {
        DrawCircle(px + t, py + t, (float)t * 0.9f, SKYBLUE);
        DrawText("Player", px + t*2 + 12, py + t/2, 20, RAYWHITE);
    }

    // blinking "Press Enter" message
    const double tsec = GetTime();
    if (((int)(tsec * 2)) % 2 == 0) {
        DrawText("Press ENTER/SPACE to start", 40, py + t*2 + 40, 22, YELLOW);
    }
}

void Game::DrawWorld() const {
    DrawGrid();
    DrawPlayer();
}

void Game::DrawGrid() const {
    const int cols = m_grid.Columns();
    const int rows = m_grid.Rows();
    const int t    = GameConstants::Tile;

    for (std::size_t i = 0; i < m_grid.Count(); ++i) {
        int x = (int)(i % cols);
        int y = (int)(i / cols);
        const int px = x * t;
        const int py = y * t;

        Color c = (m_grid.Get(x, y) == Cell::Earth)
                    ? Color{139, 69, 19, 255}
                    : Color{222, 184, 135, 255};
        DrawRectangle(px, py, t, t, c);
    }
}

void Game::DrawPlayer() const {
    const int t = GameConstants::Tile;
    const int px = m_player.X() * t;
    const int py = m_player.Y() * t;

    if (m_hasTexture) {
        Rectangle src{0, 0, (float)m_playerTexture.width, (float)m_playerTexture.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        Vector2   origin{0, 0};
        DrawTexturePro(m_playerTexture, src, dst, origin, 0.0f, WHITE);
    } else {
        
        Vector2 center{ px + t * 0.5f, py + t * 0.5f };     //// fallback: simple circle
        DrawCircleV(center, (float)t * 0.4f, SKYBLUE);
    }
}
