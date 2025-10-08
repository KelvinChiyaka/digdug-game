/**
 * @file InputHandler.cpp
 * @brief Implements keyboard polling and repeated movement.
 */
#include "InputHandler.h"
#include "raylib-cpp.hpp"

bool InputHandler::HandleSplashInput() {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
}

void InputHandler::SetRepeatRate(float movesPerSecond) {
    if (movesPerSecond <= 0.0f) movesPerSecond = 8.0f;
    m_intervalSeconds = 1.0f / movesPerSecond;
    m_nextMoveTime = 0.0;
}

void InputHandler::ResetHold() {
    m_hasHold = false;
}

bool InputHandler::GetHeldDirection(Direction& outDir) const {
    // Priority order if multiple keys are held.
    if (IsKeyDown(KEY_RIGHT)) { outDir = Direction::Right; return true; }
    if (IsKeyDown(KEY_LEFT))  { outDir = Direction::Left;  return true; }
    if (IsKeyDown(KEY_UP))    { outDir = Direction::Up;    return true; }
    if (IsKeyDown(KEY_DOWN))  { outDir = Direction::Down;  return true; }
    return false;
}

void InputHandler::UpdateAndMove(DigDug& player, EarthGrid& grid) {
    const double now = GetTime();

    // 1) Immediate move on fresh key press.
    if (IsKeyPressed(KEY_RIGHT)) { player.TryMove(Direction::Right, grid); m_hasHold = true; m_holdDir = Direction::Right; m_nextMoveTime = now + m_intervalSeconds; return; }
    if (IsKeyPressed(KEY_LEFT))  { player.TryMove(Direction::Left,  grid); m_hasHold = true; m_holdDir = Direction::Left;  m_nextMoveTime = now + m_intervalSeconds; return; }
    if (IsKeyPressed(KEY_UP))    { player.TryMove(Direction::Up,    grid); m_hasHold = true; m_holdDir = Direction::Up;    m_nextMoveTime = now + m_intervalSeconds; return; }
    if (IsKeyPressed(KEY_DOWN))  { player.TryMove(Direction::Down,  grid); m_hasHold = true; m_holdDir = Direction::Down;  m_nextMoveTime = now + m_intervalSeconds; return; }

    // 2) Held key: repeat at fixed intervals.
    Direction heldDir;
    const bool anyHeld = GetHeldDirection(heldDir);

    if (!anyHeld) {
        m_hasHold = false;
        return;
    }

    // If the held direction changed, reset the repeat timer so it feels snappy.
    if (!m_hasHold || heldDir != m_holdDir) {
        m_hasHold = true;
        m_holdDir = heldDir;
        m_nextMoveTime = now; // allow immediate move on direction change
    }

    if (now >= m_nextMoveTime) {
        player.TryMove(m_holdDir, grid);
        m_nextMoveTime = now + m_intervalSeconds;
    }
}
