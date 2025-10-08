/**
 * @file Projectile.h
 * @brief Declares the Projectile struct for the harpoon.
 */
#ifndef PROJECTILE
#define PROJECTILE

#include "Direction.h"

class EarthGrid;

/**
 * @struct Projectile
 * @brief Harpoon state: position, movement, range limit, and rope linger timing.
 */

struct Projectile {
    float speed = 20.0f; ///< Movement speed in tiles/second.
    bool  active = false; ///< True while the harpoon is flying.

    /**
     * @brief Current x tile position.
     */
    int x = 0;
    /**
     * @brief Current y tile position.
     */
    int y = 0;
    Direction dir = Direction::Right; ///< Travel direction.

    /**
     * @brief Most recently occupied x tile.
     */
    int   lastX = -1;
    /**
     * @brief Most recently occupied y tile.
     */
    int   lastY = -1;
    float acc   = 0.0f;  ///< Accumulator for sub-tile motion.

    /** @brief Maximum travel distance (tiles). */
    int   maxRangeTiles = 4; 
    /** @brief Tiles traveled since firing (resets on Fire). */
    int   traveled = 0;

    /** @brief Time left to keep drawing the rope after stopping (seconds). */
    float ropeHold     = 0.0f;
    /** @brief Max linger time used when stopping (seconds). */
    float ropeHoldMax  = 0.15f;

    /**
     * @brief Start a new shot from (sx, sy) in direction @p d.
     * @param sx Start x tile.
     * @param sy Start y tile.
     * @param d  Direction to travel.
     */
    void Fire(int sx, int sy, Direction d) {
        active = true;
        x = sx; y = sy; dir = d;
        lastX = -1; lastY = -1;
        acc = 0.0f;
        traveled = 0;
        ropeHold = 0.0f;
    }

     /**
     * @brief Advance the harpoon by @p dt, respecting tunnels and max range.
     * @param grid World grid used for bounds/tunnel checks.
     * @param dt Delta time (seconds).
     */

    void Update(EarthGrid& grid, float dt);
};

#endif /* PROJECTILE */
