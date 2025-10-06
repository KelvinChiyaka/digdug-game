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

