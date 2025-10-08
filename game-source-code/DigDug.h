/**
 * @file DigDug.h
 * @brief Declares the DigDug class representing the player character.
 *
 * The DigDug class encapsulates the player’s position, facing
 * direction, and tile-by-tile movement on the EarthGrid. It has
 * no rendering or input code—those are handled by other modules.
 */

#ifndef DIGDUG
#define DIGDUG

#include "EarthGrid.h"
#include "Direction.h"

/**
 * @class DigDug
 * @brief Player character: position, facing, and 1-tile moves on the grid.
 *
 * @details
 * A DigDug instance stores its current tile coordinates and facing direction.
 * The game logic (via InputHandler) moves the player using @ref TryMove,
 * which checks bounds and digs the tile on success. Call @ref PlaceOn once
 * after constructing to dig the initial tile where the player starts.
 */

class DigDug {
public:

    /**
     * @brief Constructs a player at the given starting tile.
     * @param startX Starting x-coordinate (tile units).
     * @param startY Starting y-coordinate (tile units).
     */

    DigDug(int startX, int startY);

    /**
     * @brief Gets the current x-coordinate (tile units).
     * @return Tile index along the x-axis.
     */
    int X() const;

    /**
     * @brief Gets the current y-coordinate (tile units).
     * @return Tile index along the y-axis.
     */
    int Y() const;

    /**
     * @brief Returns the direction the player is currently facing.
     * @return A value from the @link Direction Direction@endlink enumeration.
     */
    Direction Facing() const;      
    
    /**
     * @brief Digs the starting tile after constructing the player.
     * @param grid Reference to the EarthGrid.
     *
     * @details
     * Safe to call at the beginning of a round; it digs the tile at (X(), Y())
     * if that tile is within bounds.
     */

    void PlaceOn(EarthGrid& grid);

        /**
     * @brief Attempts to move one tile in the specified direction.
     * @param dir The direction to move.
     * @param grid Reference to the EarthGrid.
     * @return @c true if the move succeeded (in-bounds), @c false otherwise.
     *
     * @details
     * On success, updates (x, y) by one tile, sets the facing direction,
     * and digs the tile the player moved into.
     */

    bool TryMove(Direction dir, EarthGrid& grid);

private:
    int m_x;                ///< Current tile x-position.
    int m_y;                ///< Current tile y-position.
    Direction m_facing;     ///< Player’s facing direction.
};

#endif /* DIGDUG */
