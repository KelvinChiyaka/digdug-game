#ifndef GAME
#define GAME

#include "EarthGrid.h"
#include "DigDug.h"
#include "InputHandler.h"
#include "GameConstants.h"
#include "Monster.h"
#include "raylib.h"
#include "Projectile.h"
#include "ChaserMonster.h"

#include <vector>
#include <memory>

/** @brief Main game logic and state manager for Dig Dug. */
enum class ScreenState { Splash, Playing, GameOver };
enum class GameResult   { None, Won, Lost };

class Game {
public:
    Game();
    ~Game();

    void Update();
    void Draw() const;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

private:
    void DrawSplash() const;
    void DrawWorld() const;
    void DrawGrid() const;
    void DrawPlayer() const;
    void DrawMonsters() const;
    void DrawBullet() const;
    void DrawLives() const;        // NEW: lives HUD
    void DrawGameOver() const;
    void ResetRound();
    void LoseLife();               // NEW: lives decrement / game over

    EarthGrid    m_grid;
    DigDug       m_player;
    ScreenState  m_state  = ScreenState::Splash;
    GameResult   m_result = GameResult::None;
    InputHandler m_input;

    // Textures
    Texture2D m_playerTexture{};     bool m_hasPlayerTexture = false;
    Texture2D m_earthTexture{};      bool m_hasEarthTexture  = false;
    Texture2D m_redMonsterTexture{}; bool m_hasRedTexture    = false;

    // Polymorphic enemies
    std::vector<std::unique_ptr<Monster>> m_monsters;

    // Shooting
    Projectile m_bullet;

    // --- Inflation session state (kept from your current code) ---
    bool   m_isInflating = false;
    int    m_inflatingIdx = -1;   // index into m_monsters while inflating
    double m_inflateStartTime = 0.0;
    float  m_timeToPopVis = 1.8f;
    // --- Lives (minor feature) ---
    static constexpr int kStartLives = 3;
    int m_lives = kStartLives;
};

#endif /* GAME */
