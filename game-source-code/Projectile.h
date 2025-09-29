#pragma once
#include "EarthGrid.h"
#include "Direction.h"

struct Projectile
{
    float     speed  = 12.0f;     // tiles per second
    bool      active = false;

    
    int       x = 0,  y = 0;
    int       lastX = -1, lastY = -1;
    Direction dir = Direction::Right;
    float     acc = 0.0f;         // tiles of progress accumulated

    void Fire(int sx, int sy, Direction d)
    {
        dir = d;
        acc = 0.0f;
        active = true;
        lastX = lastY = -1;

        switch (dir) {
            case Direction::Up:    x = sx;   y = sy - 1; break;
            case Direction::Down:  x = sx;   y = sy + 1; break;
            case Direction::Left:  x = sx - 1; y = sy;   break;
            case Direction::Right: x = sx + 1; y = sy;   break;
        }
    }

    // Returns true while still active
    bool Update(EarthGrid& grid, float dt)
    {
        if (!active) return false;

        acc += speed * dt;

        int dx = 0, dy = 0;
        switch (dir) {
            case Direction::Up:    dy = -1; break;
            case Direction::Down:  dy =  1; break;
            case Direction::Left:  dx = -1; break;
            case Direction::Right: dx =  1; break;
        }

        while (acc >= 1.0f) {
            acc -= 1.0f;

            // Stop at bounds
            if (x < 0 || y < 0 || x >= grid.Columns() || y >= grid.Rows()) {
                active = false;
                break;
            }

            // Carve the tile we just reached
            grid.Dig(x, y);
            lastX = x; lastY = y;

            // Advance tip to next tile
            x += dx; y += dy;
        }

        return active;
    }
};
