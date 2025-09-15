#ifndef INPUTHANDLER
#define INPUTHANDLER

#include "DigDug.h"
#include "EarthGrid.h"
#include "Direction.h"

// Reads keyboard and applies 1-tile moves to the player.
class InputHandler {
public:
    // Start screen: true if we should leave the splash.
    bool HandleSplashInput();

    // Configure how many tile-moves per second when holding a key.
    void SetRepeatRate(float movesPerSecond);

    // Clears any held-direction state (optional helper).
    void ResetHold();

    // Call each frame during gameplay.
    void UpdateAndMove(DigDug& player, EarthGrid& grid);

private:
    float  m_intervalSeconds = 0.125f; // 8 moves / second by default
    double m_nextMoveTime    = 0.0;

    bool      m_hasHold = false;
    Direction m_holdDir = Direction::Right;

    // Picks a direction currently held down (if any).
    bool GetHeldDirection(Direction& outDir) const;
};



#endif /* INPUTHANDLER */
