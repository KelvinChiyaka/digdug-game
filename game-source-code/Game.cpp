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


void Game::DrawWorld() const {
    DrawPlayer();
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
