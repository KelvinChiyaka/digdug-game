#ifndef PROJECTILE
#define PROJECTILE

#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "Direction.h"
#include "EarthGrid.h"

class Projectile {
public:
    // Speed in tiles per second
    float speed = 10.0f;

    // Is the projectile alive?
    bool active = false;

    // Current tile
    int x = 0, y = 0;
    Direction dir = Direction::Right;

    // Start from (sx,sy) heading 'd'
    inline void Fire(int sx, int sy, Direction d) {
        x = sx; y = sy; dir = d; active = true;
        _accum = 0.0f;
    }

    // Move through tunnels; die when hitting earth or leaving bounds.
    inline void Update(EarthGrid& grid, float dt) {
        if (!active) return;
        _accum += dt * speed;
        while (active && _accum >= 1.0f) {
            _accum -= 1.0f;
            int dx, dy;
            directionToDelta(dir, dx, dy);
            int nx = x + dx;
            int ny = y + dy;
            if (!grid.InBounds(nx, ny)) { active = false; break; }
            if (grid.Get(nx, ny) != Cell::Tunnel) { active = false; break; }
            x = nx; y = ny;
        }
    }

private:
    float _accum = 0.0f; // tile step accumulator
};
#endif /* PROJECTILE_H */


#endif /* PROJECTILE */
