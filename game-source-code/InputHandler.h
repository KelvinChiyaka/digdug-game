/**
 * @file InputHandler.h
 * @brief Declares InputHandler which translates keyboard input into 1-tile moves.
.h 
*/
#ifndef INPUTHANDLER
#define INPUTHANDLER

#include "DigDug.h"
#include "EarthGrid.h"
#include "Direction.h"

/**
 * @class InputHandler
 * @brief Polls keyboard state and applies grid-aligned movement to the player.
 *
 * @details
 * Supports immediate step on key press and repeated steps while a key is held,
 * at a configurable rate (moves per second).
 */

class InputHandler
{
public:
    /**
     * @brief Splash screen action: start the game?
     * @return true if ENTER or SPACE was pressed this frame.
     */
    bool HandleSplashInput();

    /**
    * @brief Sets the repeat rate for held movement keys.
    * @param movesPerSecond Number of tile moves per second while a key is held.
    */
    void SetRepeatRate(float movesPerSecond);

    /**
     * @brief Clears any held-direction state.
    */
    void ResetHold();

    /**
     * @brief Poll keys and move the player by one tile when appropriate.
     * @param player Reference to the player to move.
     * @param grid Grid for bounds checking and digging.
     */
    void UpdateAndMove(DigDug &player, EarthGrid &grid);

private:
    float m_intervalSeconds = 0.125f; // 8 moves / second by default
    double m_nextMoveTime = 0.0;

    bool m_hasHold = false;
    Direction m_holdDir = Direction::Right;

    /**
     * @brief Reads the currently held direction, if any.
     * @param[out] outDir Receives the held direction.
     * @return true if any arrow key is held.
     */
    bool GetHeldDirection(Direction &outDir) const;
};

#endif /* INPUTHANDLER */
