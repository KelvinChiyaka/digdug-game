#ifndef GAME
#define GAME

#include "EarthGrid.h"
#include "DigDug.h"
#include "InputHandler.h"
#include "GameConstants.h"
#include "raylib.h"   // for Texture2D

enum class ScreenState { Splash, Playing };

class Game {
public:
    Game();
    ~Game(); // unloads texture if loaded

    void Update();
    void Draw() const;

private:
    void DrawSplash() const;
    void DrawWorld() const;
    void DrawGrid() const;
    void DrawPlayer() const;

    EarthGrid   m_grid;
    DigDug      m_player;
    ScreenState m_state;
    InputHandler m_input;

    // Texture 
    Texture2D m_playerTexture{};
    bool      m_hasTexture = false;
};


#endif /* GAME */
