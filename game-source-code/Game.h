#ifndef GAME
#define GAME

#include "EarthGrid.h"
#include "DigDug.h"
#include "InputHandler.h"
#include "GameConstants.h"
#include "Monster.h"
#include "raylib-cpp.hpp"
#include "Projectile.h"
#include "ChaserMonster.h"
#include "Renderer.h"

#include <vector>
#include <memory>
#include <string>
#include <cstdint>

/** @brief Main game logic and state manager for Dig Dug. */
enum class ScreenState { Splash, Playing, GameOver };
enum class GameResult   { None, Won, Lost };

// Rock mechanism
enum class RockState { Resting, Shaking, Falling, Smashed };

struct Rock {
    int  x = 0, y = 0;            // tile position
    RockState state = RockState::Resting;
    double shakeUntil = 0.0;      // time when shaking ends (then it may fall)
    float fallSpeedTilesPerSec = 12.0f; // falling speed (tiles/sec)
    float fallAcc = 0.0f;         // sub-tile accumulator for falling
};

class Renderer;

class Game {
public:
    Game();
    ~Game();

    void Update();
    void Draw() const;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

private:
    friend class Renderer;
    // Drawing
    void DrawSplash() const;
    void DrawWorld() const;
    void DrawGrid() const;
    void DrawPlayer() const;
    void DrawMonsters() const;
    void DrawBullet() const;
    void DrawLives() const;
    void DrawScore() const;     // score/high-score HUD
    void DrawFruit() const;     // fruit sprite
    void DrawGameOver() const;

    // Round / life
    void ResetRound();
    void LoseLife();

    void UpdateSplash();
    void UpdateGameOver();
    void UpdatePlaying(float dt);

    // Playing sub-steps
    void HandleInflation(float dt);
    void HandleMovementAndDigPoints();
    void HandleShootingAndHits(float dt);
    void CheckWinAfterPop();   // if all monsters gone -> win
    void UpdateMonsters(float dt);
    void CheckPlayerMonsterCollision();

    // Inflation (kept)
    bool   m_isInflating = false;
    int    m_inflatingIdx = -1;
    double m_inflateStartTime = 0.0;
    float  m_timeToPopVis = 1.8f;

    // Lives
    static constexpr int kStartLives = 3;
    int m_lives = kStartLives;

    // Score & High score
    int  m_score = 0;
    int  m_highScore = 0;
    static constexpr int POINT_DIG   = 1;
    static constexpr int POINT_KILL  = 100;
    static constexpr int POINT_FRUIT = 250;
    void AddScore(int pts);
    void LoadHighScore();
    void SaveHighScore() const;

    // Tiles already counted for dig points
    std::vector<uint8_t> m_visited; 
    void InitVisitedFromGrid();

    // Fruit (bonus item)
    Texture2D m_fruitTexture{}; bool m_hasFruitTexture = false;
    bool   m_fruitActive = false;
    int    m_fruitX = 0, m_fruitY = 0;
    double m_fruitDespawnTime = 0.0;
    double m_nextFruitSpawnTime = 0.0;
    void   UpdateFruit(float dt);
    void   ScheduleNextFruit(double now);
    static constexpr double FRUIT_VISIBLE_SECS = 6.0;
    static constexpr int    FRUIT_RESPAWN_MIN_SEC = 10;
    static constexpr int    FRUIT_RESPAWN_MAX_SEC = 18;

    // Core state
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
    
    // Add rock textures and rock state
    Texture2D m_rockTexture{};  bool m_hasRockTexture = false;
    std::vector<Rock> m_rocks;

    void UpdateRocks(float dt);
    void DrawRocks() const;
    bool TileIsSupported(int x, int y) const;  // earth under the rock
    void SpawnInitialRocks();                   
    void ResolveRockCrushAt(int rx, int ry);  

    Projectile m_bullet;        // Shooting
    Renderer m_renderer;

};

#endif /* GAME */
