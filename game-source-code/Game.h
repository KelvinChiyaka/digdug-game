#ifndef GAME
#define GAME

#include "EarthGrid.h"
#include "DigDug.h"
#include "InputHandler.h"
#include "GameConstants.h"
#include "Monster.h"      // NEW
#include "raylib-cpp.hpp"

#include <vector>
#include <memory>         // NEW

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
    void DrawMonsters() const;

    EarthGrid   m_grid;
    DigDug      m_player;
    ScreenState m_state;
    InputHandler m_input;

    // Textures
    Texture2D m_playerTexture{};     bool m_hasPlayerTexture = false;
    Texture2D m_earthTexture{};      bool m_hasEarthTexture  = false;
    Texture2D m_redMonsterTexture{}; bool m_hasRedTexture    = false;

    // Polymorphic enemies
    std::vector<std::unique_ptr<Monster>> m_monsters;
};

#endif /* GAME */