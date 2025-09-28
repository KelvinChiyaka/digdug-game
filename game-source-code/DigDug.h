#ifndef DIGDUG
#define DIGDUG

#include "EarthGrid.h"
#include "Direction.h"

/// The player character: position, facing, and 1-tile movement.
class DigDug {
public:
    DigDug(int startX, int startY);

    int X() const;
    int Y() const;

    /// Read the direction the player last moved/aims in.
    Direction Facing() const;            // <-- NEW

    /// Call once after constructing to dig the starting tile.
    void PlaceOn(EarthGrid& grid);

    /// Move 1 tile if in-bounds; digs where he stands.
    /// @return true if the move was applied.
    bool TryMove(Direction dir, EarthGrid& grid);

private:
    int m_x, m_y;
    Direction m_facing;
};

#endif /* DIGDUG */
