#ifndef MONSTER_H
#define MONSTER_H

#include "EarthGrid.h"
#include <utility>
#include <vector>

class Monster {
public:
    virtual ~Monster() = default;
    Monster(int x, int y, float tilesPerSecond = 2.0f)
        : m_x(x), m_y(y), m_speed(tilesPerSecond) {}

    int X() const { return m_x; }
    int Y() const { return m_y; }

    // Polymorphic update — derived classes define how to plan the path.
    inline void Update(EarthGrid& grid, int targetX, int targetY, float dt) {
        // Re-plan if needed (target changed, timer elapsed, or no path yet)
        m_repathTimer -= dt;
        if (m_repathTimer <= 0.0f ||
            m_path.empty() ||
            targetX != m_lastTargetX || targetY != m_lastTargetY) {
            m_lastTargetX = targetX; m_lastTargetY = targetY;
            PlanPath(grid, targetX, targetY);
            m_repathTimer = 0.25f; // re-path ~4x per second
        }

        if (m_path.size() < 2) return;   // nowhere to go
        m_moveCooldown -= dt;
        if (m_moveCooldown > 0.0f) return;

        // Move one step along the path
        auto next = m_path[1];
        if (IsTunnel(grid, next.first, next.second)) {
            m_x = next.first; m_y = next.second;
            m_path.erase(m_path.begin()); // drop current node
        } else {
            // Grid changed — force a re-plan
            m_path.clear();
            m_repathTimer = 0.0f;
        }
        m_moveCooldown = 1.0f / (m_speed <= 0 ? 2.0f : m_speed);
    }

protected:
    int   m_x, m_y;
    float m_speed;            // tiles/sec
    float m_moveCooldown = 0; // time until next step
    float m_repathTimer  = 0; // time until re-planning
    int   m_lastTargetX = -9999, m_lastTargetY = -9999;

    // Planned path as tiles [current, ..., goal]
    std::vector<std::pair<int,int>> m_path;

    // Derived classes implement their own path planning (BFS, A*, random, etc.)
    virtual void PlanPath(EarthGrid& grid, int targetX, int targetY) = 0;

    static inline bool IsTunnel(const EarthGrid& grid, int x, int y) {
        return grid.InBounds(x,y) && grid.Get(x,y) == Cell::Tunnel;
    }
};

#endif // MONSTER_H
