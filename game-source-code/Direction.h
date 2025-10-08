/**
 * @file Direction.h
 * @brief Declares the Direction enum and helper functions for movement and display.
 */

#ifndef DIRECTION
#define DIRECTION

/**
 * @enum Direction
 * @brief Cardinal directions used for player/monster movement.
 *
 * @var Direction::Up
 * Move one tile upward (negative Y).
 * @var Direction::Down
 * Move one tile downward (positive Y).
 * @var Direction::Left
 * Move one tile left (negative X).
 * @var Direction::Right
 * Move one tile right (positive X).
 */ 

enum class Direction { Up, Down, Left, Right };

/**
 * @brief Converts a direction into a 1-tile step.
 * @param dir The direction to convert.
 * @param[out] dx Receives the delta along X (−1, 0, or +1).
 * @param[out] dy Receives the delta along Y (−1, 0, or +1).
 *
 * @details
 * The pair (dx, dy) will be one of: (−1,0), (1,0), (0,−1), (0,1), or (0,0) if no direction.
 */

void directionToDelta(Direction dir, int& dx, int& dy);

/**
 * @brief Returns a human-readable name for a direction.
 * @param dir The direction to name.
 * @return A null-terminated string such as "Up", "Down", "Left", or "Right".
 */

const char* directionName(Direction dir);


#endif /* DIRECTION */
