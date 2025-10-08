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

/**
 * @brief Read-only access to the earth texture.
 * @return Constant reference to the earth Texture2D.
 * @pre HasEarthTexture() must be true.
 */
const Texture2D& EarthTexture()   const { return m_earthTexture; }

/**
 * @brief Whether the player texture is available.
 * @return true if the player texture was loaded successfully.
 */
bool HasPlayerTexture()  const noexcept { return m_hasPlayerTexture; }

/**
 * @brief Read-only access to the player texture.
 * @return Constant reference to the player Texture2D.
 * @pre HasPlayerTexture() must be true.
 */
const Texture2D& PlayerTexture()  const { return m_playerTexture; }

/**
 * @brief Whether the red monster texture is available.
 * @return true if the red monster texture was loaded successfully.
 */
bool HasRedTexture()     const noexcept { return m_hasRedTexture; }

/**
 * @brief Read-only access to the red monster texture.
 * @return Constant reference to the red monster Texture2D.
 * @pre HasRedTexture() must be true.
 */
const Texture2D& RedMonsterTexture() const { return m_redMonsterTexture; }

/**
 * @brief Whether the fruit texture is available.
 * @return true if the fruit texture was loaded successfully.
 */
bool HasFruitTexture()   const noexcept { return m_hasFruitTexture; }

/**
 * @brief Read-only access to the fruit texture.
 * @return Constant reference to the fruit Texture2D.
 * @pre HasFruitTexture() must be true.
 */
const Texture2D& FruitTexture()   const { return m_fruitTexture; }

/**
 * @brief Whether the rock texture is available.
 * @return true if the rock texture was loaded successfully.
 */
bool HasRockTexture()    const noexcept { return m_hasRockTexture; }

/**
 * @brief Read-only access to the rock texture.
 * @return Constant reference to the rock Texture2D.
 * @pre HasRockTexture() must be true.
 */
const Texture2D& RockTexture()    const { return m_rockTexture; }

/**
 * @brief Read-only access to all active monsters.
 * @return Constant reference to the vector of unique_ptr<Monster>.
 */
const std::vector<std::unique_ptr<Monster>>& Monsters() const noexcept { return m_monsters; }

/**
 * @brief Read-only view of the harpoon projectile.
 * @return Constant reference to the Projectile state.
 */
const Projectile& Bullet() const noexcept { return m_bullet; }

/**
 * @brief Whether the player is currently inflating a monster.
 * @return true if inflation is in progress.
 */
bool   IsInflating()        const noexcept { return m_isInflating; }

/**
 * @brief Index of the monster currently being inflated.
 * @return Zero-based index into Monsters(), or -1 if none.
 */
int    InflatingIndex()     const noexcept { return m_inflatingIdx; }

/**
 * @brief Timestamp when the current inflation started.
 * @return Wall-clock time (seconds) at inflation start.
 */
double InflateStartTime()   const noexcept { return m_inflateStartTime; }

/**
 * @brief Visual duration used for the “inflate to pop” effect.
 * @return Time in seconds for the inflation visual to reach pop.
 */
float  TimeToPopVis()       const noexcept { return m_timeToPopVis; }

/**
 * @brief Whether the bonus fruit is currently visible.
 * @return true if fruit is active on the grid.
 */
bool FruitActive() const noexcept { return m_fruitActive; }

/**
 * @brief Fruit x-coordinate (tile units).
 * @return X tile position of the fruit.
 */
int  FruitX()      const noexcept { return m_fruitX; }

/**
 * @brief Fruit y-coordinate (tile units).
 * @return Y tile position of the fruit.
 */
int  FruitY()      const noexcept { return m_fruitY; }

/**
 * @brief Read-only access to all rocks.
 * @return Constant reference to the vector of Rock.
 */
const std::vector<Rock>& Rocks() const noexcept { return m_rocks; }


    // Non-copyable (owns textures/resources).
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

private:

 // -------- Round or life management -------

    /**
     * @brief Starts/Restarts a round (rebuild grid, respawn, re-seed visited).
     */
    void ResetRound();  // Round or life

    /**
     * @brief Lose a life; ends the game if lives reach zero, otherwise resets round.
     */
    void LoseLife();

    // -------- State-routed updates --------

    void UpdateSplash();                 ///< Handle Splash input -> start.
    void UpdateGameOver();               ///< Handle restart on GameOver.

    /**
     * @brief Main gameplay update (Playing): movement, shooting, monsters, rocks, fruit, collisions.
     * @param dt Delta time (seconds).
     */
    void UpdatePlaying(float dt);

    // -------- Playing sub-steps --------

    /**
     * @brief Handle inflation progress/cancel/pop while the pump key is held.
     * @param dt Delta time (seconds).
     */
    void HandleInflation(float dt);

    /**
     * @brief Move the player by input and award dig points on first-time tiles.
     */
    void HandleMovementAndDigPoints();

    /**
     * @brief Handle fire, advance projectile, and resolve monster hits.
     * @param dt Delta time (seconds).
     */
    void HandleShootingAndHits(float dt);

    /**
     * @brief If all monsters are gone after a pop, set result to Won and switch to GameOver.
     */
    void CheckWinAfterPop();   // if all monsters gone -> win

    /**
     * @brief Update non-inflating monsters (pathfinding/chase).
     * @param dt Delta time (seconds).
     */
    void UpdateMonsters(float dt);

    /**
     * @brief If any monster shares the player's tile, lose a life.
     */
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
