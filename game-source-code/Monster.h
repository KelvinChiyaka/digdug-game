/**
 * @file Monster.h
 * @brief Declares the Monster base class and inflation/AI interfaces.
 */
#ifndef MONSTER
#define MONSTER

#include <vector>
#include <utility>

class EarthGrid;
/**
 * @enum MState
 * @brief Monster state for behaviour/animation.
 */
enum class MState { Normal, Inflating, Dead };

/**
 * @class Monster
 * @brief Base class for all monsters (movement, inflation lifecycle).
 *
 * @details
 * Child classes implement @ref PlanPath to fill @ref m_path with tunnel tiles.
 * @ref Update then steps one tile at a cadence given by @ref m_speed.
 */

class Monster {
public:
    virtual ~Monster() = default;

     /**
     * @brief Construct a monster at (x,y) with the given speed.
     * @param x Start x (tile).
     * @param y Start y (tile).
     * @param tilesPerSecond Movement speed in tiles per second.
     */
    Monster(int x, int y, float tilesPerSecond = 2.0f);

    // Position
    /** @brief Current x tile. */ int X() const noexcept { return m_x; }
    /** @brief Current y tile. */ int Y() const noexcept { return m_y; }

    // --- Inflation API ---
    /** @brief Start pumping (only if in Normal). */ void BeginInflation();
    /** @brief Cancel pumping (if Inflating → Normal). */ void CancelInflation();
    /**
     * @brief Advance inflation timer.
     * @param dt Delta time (seconds).
     * @return true if the monster popped this frame.
     */
    bool UpdateInflation(float dt); // advance pump; true if popped this frame

    /** @brief Is the monster dead? */ bool IsDead() const noexcept      { return m_state == MState::Dead; }
    /** @brief Is the monster normal? */ bool IsNormal() const noexcept    { return m_state == MState::Normal; }
    /** @brief Is the monster inflating? */ bool IsInflating() const noexcept { return m_state == MState::Inflating; }

    /**
     * @brief Per-frame AI step (no movement while inflating or dead).
     * @param grid World grid (read queries).
     * @param targetX Player x (tile).
     * @param targetY Player y (tile).
     * @param dt Delta time (seconds).
     */
    void Update(EarthGrid& grid, int targetX, int targetY, float dt);

protected:
    /**
     * @brief Child classes compute a path through tunnels to (targetX,targetY).
     * @param grid World grid.
     * @param targetX Destination x.
     * @param targetY Destination y.
     */
    virtual void PlanPath(EarthGrid& grid, int targetX, int targetY) = 0;

    /** @brief Planned path tiles [current, ..., goal]. */
    std::vector<std::pair<int,int>> m_path;

    // Speed/timing
    float m_speed;  ///< tiles/sec movement speed.
    float m_moveCooldown = 0.0f; ///< cooldown before next step.
    float m_repathTimer  = 0.0f; ///< timer to trigger replanning.

    // Last target (for replan decisions)
    /** @brief Last target x position (for replan decisions). */
    int m_lastTargetX = -9999;
    /** @brief Last target y position (for replan decisions). */
    int m_lastTargetY = -9999;

    // Location
    /** @brief Current x tile position. */
    int m_x;
    /** @brief Current y tile position. */
    int m_y;

    // Inflation state
    MState m_state      = MState::Normal; ///< Current state.
    float  m_inflateTime = 0.0f; ///< Seconds pumped so far.
    float  m_timeToPop   = 1.8f; ///< Seconds of pumping to pop.


private:
    // --- small helpers to keep Update() short & readable ---
    /**
     * @brief Decide if a new path is needed this frame.
     * @param dt Delta time.
     * @param targetX Current target x.
     * @param targetY Current target y.
     * @return true if a replan should occur.
     */
    bool needsReplan(float dt, int targetX, int targetY) noexcept;
    
    /**
     * @brief Clear and request a new plan from the child class.
     * @param grid World grid.
     * @param targetX Target x.
     * @param targetY Target y.
     */

    void rebuildPath(EarthGrid& grid, int targetX, int targetY) noexcept;
    
    /**
     * @brief Check if (nx,ny) is a traversable tunnel tile.
     */

    bool canStepToTunnel(const EarthGrid& grid, int nx, int ny) const noexcept;
    
    /**
     * @brief Consume the next path tile (advance position by 1).
     */

    void advanceOneStep(); // consume the next path tile
    
    /**
     * @brief Kill immediately (used by Game for rock crush).
     */
    
    void KillInstant() noexcept { m_state = MState::Dead; }
    friend class Game; // allow Game to rock-crush monsters
};

#endif /* MONSTER */
