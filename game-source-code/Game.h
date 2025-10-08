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
    // Read-only interface for Renderer presentation layer
ScreenState State()     const noexcept { return m_state; }
GameResult  Result()    const noexcept { return m_result; }

int  Score()     const noexcept { return m_score; }
int  HighScore() const noexcept { return m_highScore; }
int  Lives()     const noexcept { return m_lives; }

const EarthGrid& Grid() const noexcept { return m_grid; }

// Player view
int PlayerX() const noexcept { return m_player.X(); }
int PlayerY() const noexcept { return m_player.Y(); }

// Textures (earth / player / monsters / fruit / rock)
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
   friend class Renderer;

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
    bool TileIsSupported(int x, int y) const;  // earth under the rock
    void SpawnInitialRocks();                   
    void ResolveRockCrushAt(int rx, int ry);  

    Projectile m_bullet;        // Shooting
    Renderer m_renderer;

};

#endif /* GAME */
