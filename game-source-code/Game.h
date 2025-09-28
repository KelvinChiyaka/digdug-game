#ifndef GAME
#define GAME

#include "EarthGrid.h"
#include "DigDug.h"
#include "InputHandler.h"
#include "GameConstants.h"
#include "raylib-cpp.hpp"   // for Texture2D
#include <vector>
#include <utility>    // std::pair

enum class ScreenState { Splash, Playing };

class Game {
public:
    Game();
    ~Game();

    void Update();
    void Draw() const;

private:
    void DrawSplash() const;
    void DrawWorld() const;
    void DrawGrid() const;
    void DrawPlayer() const;
    void DrawMonsters() const;   // NEW

    EarthGrid   m_grid;
    DigDug      m_player;
    ScreenState m_state;
    InputHandler m_input;

    // Textures
    Texture2D m_playerTexture{};    bool m_hasPlayerTexture = false;
    Texture2D m_earthTexture{};     bool m_hasEarthTexture  = false;
    Texture2D m_redMonsterTexture{};bool m_hasRedTexture    = false;

    // Very simple “multiple monsters” proof (tile positions)
    std::vector<std::pair<int,int>> m_monsters;
};

#endif /* GAME */
