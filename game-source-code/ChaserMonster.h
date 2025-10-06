#ifndef CHASER_MONSTER_H
#define CHASER_MONSTER_H

#include "Monster.h"

// Simple chaser that plans a BFS path through tunnels toward the target.
class ChaserMonster : public Monster {
public:
    using Monster::Monster; // inherit constructors

protected:
    // Compute a path from (m_x,m_y) to (targetX,targetY) using BFS on tunnels.
    void PlanPath(EarthGrid& grid, int targetX, int targetY) override;
};

#endif // CHASER_MONSTER_H
