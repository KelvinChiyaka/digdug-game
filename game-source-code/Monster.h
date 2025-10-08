#ifndef MONSTER
#define MONSTER

#include <vector>
#include <utility>

class EarthGrid;

enum class MState { Normal, Inflating, Dead };

class Monster {
public:
    virtual ~Monster() = default;
    Monster(int x, int y, float tilesPerSecond = 2.0f);

    // Position
    int X() const noexcept { return m_x; }
    int Y() const noexcept { return m_y; }

    // --- Inflation API ---
    void BeginInflation();     // start pumping (if normal)
    void CancelInflation();    // stop pumping (if inflating)
    bool UpdateInflation(float dt); // advance pump; true if popped this frame

    bool IsDead() const noexcept      { return m_state == MState::Dead; }
    bool IsNormal() const noexcept    { return m_state == MState::Normal; }
    bool IsInflating() const noexcept { return m_state == MState::Inflating; }

    // --- Per-frame AI update (no movement while inflating or dead) ---
    void Update(EarthGrid& grid, int targetX, int targetY, float dt);

protected:
    // Derived classes implement their own path planning (BFS, A*, etc.)
    virtual void PlanPath(EarthGrid& grid, int targetX, int targetY) = 0;

    // Planned path tiles [current, ..., goal]
    std::vector<std::pair<int,int>> m_path;

    // Speed/timing
    float m_speed;             // tiles/sec
    float m_moveCooldown = 0.0f;
    float m_repathTimer  = 0.0f;

    // Last target (for replan decisions)
    int m_lastTargetX = -9999, m_lastTargetY = -9999;

    // Location
    int m_x, m_y;

    // Inflation state
    MState m_state      = MState::Normal;
    float  m_inflateTime = 0.0f;
    float  m_timeToPop   = 1.8f; // seconds of pumping to pop

private:
    // --- small helpers to keep Update() short & readable ---
    bool needsReplan(float dt, int targetX, int targetY) noexcept;
    void rebuildPath(EarthGrid& grid, int targetX, int targetY) noexcept;
    bool canStepToTunnel(const EarthGrid& grid, int nx, int ny) const noexcept;
    void advanceOneStep(); // consume the next path tile
    void KillInstant() noexcept { m_state = MState::Dead; }
    friend class Game; // allow Game to rock-crush monsters
};

#endif /* MONSTER */
