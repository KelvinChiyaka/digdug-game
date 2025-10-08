/**
 * @file Game.h
 * @brief Declares the Game class which manages all game state and logic.
 *
 * The Game class coordinates all subsystems—player, monsters, rocks,
 * projectiles, scoring, fruit timing, and rendering. It implements the
 * main update loop and exposes read-only getters for the Renderer.
 */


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

/**
 * @enum ScreenState
 * @brief High-level screens of the game.
 */
enum class ScreenState { Splash, Playing, GameOver };

/**
 * @enum GameResult
 * @brief Outcome of a game session.
 */
enum class GameResult   { None, Won, Lost };

/**
 * @brief 
 * 
 * @enum RockState
 * @brief Rock lifecycle state.
 *
 * Resting:  Rock sits on supported earth.
 * Shaking:  Rock is unsupported and warning player before falling.
 * Falling:  Rock falls tile-by-tile through tunnel space.
 * Smashed:  Rock finished falling; ready for removal.
 */
enum class RockState { Resting, Shaking, Falling, Smashed };

/**
 * @struct Rock
 * @brief Rock entity with position and falling/shaking state.
 */
struct Rock {
    int  x = 0;                             ///< Tile x.
    int  y = 0;                             ///< Tile y.
    RockState state = RockState::Resting;   ///< Current state.
    double shakeUntil = 0.0;                ///< Wall-clock time when shaking ends.
    float fallSpeedTilesPerSec = 12.0f;     ///< Falling speed (tiles/s).
    float fallAcc = 0.0f;                   ///< Sub-tile accumulator for falling.
};

class Renderer;

/**
 * @class Game
 * @brief Central controller for state, updates, and draw delegation.
 *
 * @details
 * Responsibilities:
 *  - Owns world objects (grid, player, monsters, rocks, projectile).
 *  - Runs the main state machine (splash → playing → game-over).
 *  - Handles input via InputHandler and scoring/fruit timers.
 *  - Delegates all rendering to Renderer via read-only getters.
 */
class Game {
public:
    /**
     * @brief Constructs a new Game, loads textures, spawns entities, and schedules fruit.
     */
    Game();

    /**
     * @brief Destructor persists high score and unloads textures.
     */
    ~Game();

    /**
     * @brief Per-frame update: routes by ScreenState and steps gameplay.
     */
    void Update();

    /**
     * @brief Per-frame draw: delegates to Renderer (presentation layer).
     */
    void Draw() const noexcept;

// -------- Read-only interface for the Renderer --------

/// @name High-level state
///@{
/// @brief Current screen (Splash/Playing/GameOver).
ScreenState State()     const noexcept { return m_state; }

/// @brief Final result if GameOver, or None.
GameResult  Result()    const noexcept { return m_result; }
///@}

/// @name Score & lives
///@{
/// @brief Current score.
int  Score()     const noexcept { return m_score; }

/// @brief Persistent high score (saved to disk).
int  HighScore() const noexcept { return m_highScore; }

 /// @brief Remaining lives.
int  Lives()     const noexcept { return m_lives; }
///@}

/// @name World access
///@{
/// @brief Read-only grid view.
const EarthGrid& Grid() const noexcept { return m_grid; }
 ///@}

/// @name Player view
///@{
/// @brief Player x tile.
int PlayerX() const noexcept { return m_player.X(); }

/// @brief Player y tile.
int PlayerY() const noexcept { return m_player.Y(); }
///@}

/**
 * @brief Whether the earth texture is available.
 * @return true if the earth texture was loaded successfully.
 */
bool HasEarthTexture()   const noexcept { return m_hasEarthTexture; }
const Texture2D& EarthTexture()   const { return m_earthTexture; }

bool HasPlayerTexture()  const noexcept { return m_hasPlayerTexture; }
const Texture2D& PlayerTexture()  const { return m_playerTexture; }

bool HasRedTexture()     const noexcept { return m_hasRedTexture; }
const Texture2D& RedMonsterTexture() const { return m_redMonsterTexture; }

bool HasFruitTexture()   const noexcept { return m_hasFruitTexture; }
const Texture2D& FruitTexture()   const { return m_fruitTexture; }

bool HasRockTexture()    const noexcept { return m_hasRockTexture; }
const Texture2D& RockTexture()    const { return m_rockTexture; }

// Monsters, bullet , inflation
const std::vector<std::unique_ptr<Monster>>& Monsters() const noexcept { return m_monsters; }
const Projectile& Bullet() const noexcept { return m_bullet; }

bool   IsInflating()        const noexcept { return m_isInflating; }
int    InflatingIndex()     const noexcept { return m_inflatingIdx; }
double InflateStartTime()   const noexcept { return m_inflateStartTime; }
float  TimeToPopVis()       const noexcept { return m_timeToPopVis; }

// Fruit read-only
bool FruitActive() const noexcept { return m_fruitActive; }
int  FruitX()      const noexcept { return m_fruitX; }
int  FruitY()      const noexcept { return m_fruitY; }

// Rocks read-only
const std::vector<Rock>& Rocks() const noexcept { return m_rocks; }
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

private:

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

    // Inflation 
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

    std::vector<uint8_t> m_visited; 
    void InitVisitedFromGrid();

    // Fruit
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
    bool TileIsSupported(int x, int y) const;  // earth under the rock
    void SpawnInitialRocks();                   
    void ResolveRockCrushAt(int rx, int ry);  

    Projectile m_bullet;        // Shooting
    Renderer m_renderer;

};

#endif /* GAME */
