#ifndef PROJECTILE
#define PROJECTILE

#include "Direction.h"

class EarthGrid;

struct Projectile {
    float speed = 20.0f;      // tiles per second
    bool  active = false;

    int x = 0, y = 0;         // current tile
    Direction dir = Direction::Right;

    int   lastX = -1, lastY = -1; // most recently occupied tile
    float acc   = 0.0f;           // movement accumulator (tiles)

    // Limiting the range of the harpoon that it can shoot
    int   maxRangeTiles = 4; 
    int   traveled = 0;

    float ropeHold     = 0.0f;   // time left to keep rendering the rope
    float ropeHoldMax  = 0.15f;  // 150 ms

    void Fire(int sx, int sy, Direction d) {
        active = true;
        x = sx; y = sy; dir = d;
        lastX = -1; lastY = -1;
        acc = 0.0f;
        traveled = 0;
        ropeHold = 0.0f;
    }

    void Update(EarthGrid& grid, float dt);
};

#endif /* PROJECTILE */
