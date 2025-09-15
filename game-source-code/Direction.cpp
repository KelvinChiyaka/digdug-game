#include "Direction.h"

void directionToDelta(Direction dir, int& dx, int& dy) {
    dx = 0; dy = 0;
    if (dir == Direction::Left)  dx = -1;
    if (dir == Direction::Right) dx =  1;
    if (dir == Direction::Up)    dy = -1;
    if (dir == Direction::Down)  dy =  1;
}

const char* directionName(Direction dir) {
    if (dir == Direction::Up)    return "Up";
    if (dir == Direction::Down)  return "Down";
    if (dir == Direction::Left)  return "Left";
    return "Right";
}
