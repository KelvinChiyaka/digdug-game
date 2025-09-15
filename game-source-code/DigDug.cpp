#include "DigDug.h"
#include "Direction.h"

DigDug::DigDug(int startX, int startY)
    : m_x(startX), m_y(startY), m_facing(Direction::Right) {}

int DigDug::X() const { return m_x; }
int DigDug::Y() const { return m_y; }

void DigDug::PlaceOn(EarthGrid& grid) {
    if (grid.InBounds(m_x, m_y)) {
        grid.Dig(m_x, m_y);
    }
}

bool DigDug::TryMove(Direction dir, EarthGrid& grid) 
    
{
    m_facing = dir;

    int dx, dy;
    directionToDelta(dir, dx, dy);

    int nx = m_x + dx;
    int ny = m_y + dy;

    if (!grid.InBounds(nx, ny)) return false;

    m_x = nx;
    m_y = ny;
    grid.Dig(m_x, m_y);
    return true;
}
