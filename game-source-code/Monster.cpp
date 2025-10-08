/**
 * @file Monster.cpp
 * @brief Implements Monster base class behaviour (inflation and AI stepping).
 */

#include "Monster.h"
#include "EarthGrid.h"
#include <algorithm>

Monster::Monster(int x, int y, float tilesPerSecond)
    : m_speed(tilesPerSecond), m_x(x), m_y(y) {}

// ------------------ Inflation ------------------
void Monster::BeginInflation() {
    if (m_state == MState::Normal) {
        m_state = MState::Inflating;
        m_inflateTime = 0.0f;
    }
}
void Monster::CancelInflation() {
    if (m_state == MState::Inflating) {
        m_state = MState::Normal;
        m_inflateTime = 0.0f;
    }
}
bool Monster::UpdateInflation(float dt) {
    if (m_state != MState::Inflating) return false;
    m_inflateTime += dt;
    if (m_inflateTime >= m_timeToPop) {
        m_state = MState::Dead;
        return true;
    }
    return false;
}

// ------------------ Small helpers ------------------
bool Monster::needsReplan(float dt, int targetX, int targetY) noexcept {
    m_repathTimer -= dt;
    const bool targetChanged = (targetX != m_lastTargetX) || (targetY != m_lastTargetY);
    const bool pathMissing   = m_path.size() < 2;
    return (m_repathTimer <= 0.0f) || pathMissing || targetChanged;
}

void Monster::rebuildPath(EarthGrid& grid, int targetX, int targetY) noexcept {
    m_lastTargetX = targetX;
    m_lastTargetY = targetY;
    m_path.clear();
    PlanPath(grid, targetX, targetY);     // delegate to child
    m_repathTimer = 0.25f;                // ~4x/s
}

bool Monster::canStepToTunnel(const EarthGrid& grid, int nx, int ny) const noexcept {
    return grid.InBounds(nx, ny) && grid.Get(nx, ny) == Cell::Tunnel;
}

void Monster::advanceOneStep() {
    if (m_path.size() >= 2) {
        auto next = m_path[1];
        m_x = next.first; 
        m_y = next.second;
        m_path.erase(m_path.begin()); // drop current node
    }
}

// ------------------ Main AI tick ------------------
void Monster::Update(EarthGrid& grid, int targetX, int targetY, float dt) {
    if (m_state != MState::Normal) return;

    if (needsReplan(dt, targetX, targetY)) {
        rebuildPath(grid, targetX, targetY);
        if (m_path.size() < 2) return; // nowhere to go (no tunnel path)
    }

    // move cadence
    m_moveCooldown -= dt;
    if (m_moveCooldown > 0.0f) return;

    // Take one step if the next tile is still a tunnel; otherwise force a fast replan
    auto next = m_path.size() >= 2 ? m_path[1] : std::pair<int,int>{m_x, m_y};
    if (canStepToTunnel(grid, next.first, next.second)) {
        advanceOneStep();
    } else {
        m_path.clear();
        m_repathTimer = 0.0f; // replan immediately next frame
    }

    const float speed = (m_speed > 0.0f) ? m_speed : 2.0f;
    m_moveCooldown = 1.0f / speed;
}
