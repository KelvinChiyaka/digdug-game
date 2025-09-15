#ifndef DIRECTION
#define DIRECTION


enum class Direction { Up, Down, Left, Right };

/// Convert a direction to a 1-tile step (dx, dy).
void directionToDelta(Direction dir, int& dx, int& dy);

const char* directionName(Direction dir);


#endif /* DIRECTION */
