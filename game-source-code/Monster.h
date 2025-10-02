#ifndef MONSTER
#define MONSTER

#include <vector>
#include <utility>
#include "EarthGrid.h"   // for Cell and bounds

class EarthGrid;

enum class MState { Normal, Inflating, Dead };

class Monster {
public:
    virtual ~Monster() = default;
    Monster(int x, int y, float tilesPerSecond = 2.0f)
        : m_x(x), m_y(y), m_speed(tilesPerSecond) {}

    int X() const { return m_x; }
    int Y() const { return m_y; }

    // --- Inflation API ---
    void BeginInflation()  {
        if (m_state == MState::Normal) {
            m_state = MState::Inflating;
            m_inflateTime = 0.0f;
        }
    }
    void CancelInflation() {
        if (m_state == MState::Inflating) {
            m_state = MState::Normal;
            m_inflateTime = 0.0f;
        }
    }
    // Advance inflation; return true if the monster pops this frame.
    bool UpdateInflation(float dt) {
        if (m_state != MState::Inflating) return false;
        m_inflateTime += dt;
        if (m_inflateTime >= m_timeToPop) {
            m_state = MState::Dead;
            return true;
        }
        return false;
    }

    bool IsDead() const      { return m_state == MState::Dead; }
    bool IsNormal() const    { return m_state == MState::Normal; }
    bool IsInflating() const { return m_state == MState::Inflating; }

    // --- Movement / AI tick (no movement while inflating or dead) ---
    inline void Update(EarthGrid& grid, int targetX, int targetY, float dt) {
        if (m_state != MState::Normal) return;

        // Re-plan if needed
        m_repathTimer -= dt;
        if (m_repathTimer <= 0.0f ||
            m_path.empty() ||
            targetX != m_lastTargetX ||
            targetY != m_lastTargetY)
        {
            m_lastTargetX = targetX; m_lastTargetY = targetY;
            PlanPath(grid, targetX, targetY);
            m_repathTimer = 0.25f; // plan ~4x/s
        }

        if (m_path.size() < 2) return;

        m_moveCooldown -= dt;
        if (m_moveCooldown > 0.0f) return;

        // Step along the path
        auto next = m_path[1];
        if (IsTunnel(grid, next.first, next.second)) {
            m_x = next.first; m_y = next.second;
            m_path.erase(m_path.begin()); // drop current node
        } else {
            // Earth changed: re-plan soon
            m_path.clear();
            m_repathTimer = 0.0f;
        }
        m_moveCooldown = 1.0f / (m_speed <= 0 ? 2.0f : m_speed);
    }

    // Instant-kill by rocks
    void KillInstant() 
    { 
        m_state = MState::Dead; 
    }

protected:
    int   m_x, m_y;
    float m_speed;             // tiles/sec
    float m_moveCooldown = 0;  // time until next step
    float m_repathTimer  = 0;  // time until re-planning
    int   m_lastTargetX  = -9999, m_lastTargetY = -9999;

    // Inflation state
    MState m_state = MState::Normal;
    float  m_inflateTime = 0.0f;
    float  m_timeToPop   = 1.8f; // seconds of pumping to pop

    // Planned path tiles [current, ..., goal]
    std::vector<std::pair<int,int>> m_path;

    // Derived classes implement their own path planning (BFS, A*, etc.)
    virtual void PlanPath(EarthGrid& grid, int targetX, int targetY) = 0;

    static inline bool IsTunnel(const EarthGrid& grid, int x, int y) {
        return grid.InBounds(x, y) && grid.Get(x, y) == Cell::Tunnel;
    }
};

#endif /* MONSTER */
