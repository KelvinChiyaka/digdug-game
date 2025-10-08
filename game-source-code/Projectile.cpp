/**
 * @file Projectile.cpp
 * @brief Implements the harpoon movement with range limiting and rope linger.
 */
#include "Projectile.h"
#include "EarthGrid.h"

/**
 * @brief Convert a Direction to a (dx,dy) step.
 * @param d Direction to convert.
 * @param[out] dx Receives delta X.
 * @param[out] dy Receives delta Y.
 */
static inline void StepDir(Direction d, int& dx, int& dy) {
    dx = 0; dy = 0;
    switch (d) {
        case Direction::Left:  dx = -1; break;
        case Direction::Right: dx =  1; break;
        case Direction::Up:    dy = -1; break;
        case Direction::Down:  dy =  1; break;
    }
}

void Projectile::Update(EarthGrid& grid, float dt) {
    if (!active) {
        if (ropeHold > 0.0f) ropeHold -= dt;
        return;
    }

    acc += speed * dt;

    int dx, dy;
    StepDir(dir, dx, dy);

    while (acc >= 1.0f && active) {
        acc -= 1.0f;

        const int nx = x + dx;
        const int ny = y + dy;

        // Stop at bounds
        if (!grid.InBounds(nx, ny)) {
            active = false;
            ropeHold = ropeHoldMax;  // linger
            break;
        }

        // The harpoon NEVER digs. It can only travel through existing tunnels.
        if (!grid.IsTunnel(nx, ny)) {
            active = false;
            break;
        }

        x = nx; y = ny;
        lastX = x; lastY = y;
        traveled += 1; 

        // Stop if it has traveled the max range
        if (traveled >= maxRangeTiles) {
            active   = false;
            ropeHold = ropeHoldMax;  // linger at max extension
            break;
        }
    }
}
