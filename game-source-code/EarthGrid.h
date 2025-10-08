/**
 * @file EarthGrid.h
 * @brief Declares the EarthGrid tile map used for digging and movement.
 */

#ifndef EARTHGRID
#define EARTHGRID

#include <vector>
#include <cstddef>

/**
 * @enum Cell
 * @brief Cell types stored in the EarthGrid.
 *
 * @var Cell::Earth
 * Undug terrain.
 * @var Cell::Tunnel
 * Dug tunnel that can be traversed.
 */

enum class Cell { Earth, Tunnel };

/**
 * @class EarthGrid
 * @brief 2D grid of earth/tunnel tiles with basic digging and queries.
 *
 * @details
 * The grid is stored as a flat vector (row-major). Coordinates are
 * tile indices: (0..Columns()-1, 0..Rows()-1). Use @ref InBounds to
 * guard access; @ref Get reads a cell; @ref Dig marks a tile as tunnel.
 */

class EarthGrid {
public:

    /**
     * @brief Constructs a grid filled with earth.
     * @param columns Number of columns.
     * @param rows    Number of rows.
     */

    EarthGrid(int columns, int rows);

    /**
     * @brief Gets the number of columns.
     * @return Column count.
     */

    int Columns() const;

    /**
     * @brief Gets the number of rows.
     * @return Row count.
     */

    int Rows() const;

    /**
     * @brief Gets the total number of cells.
     * @return Size of the underlying storage.
     */
    std::size_t Count() const;

    /**
     * @brief Checks if (x,y) lies inside the grid bounds.
     * @param x X coordinate (tile).
     * @param y Y coordinate (tile).
     * @return true if inside bounds.
     */
    bool InBounds(int x, int y) const;

    /**
     * @brief Reads the cell value at (x,y).
     * @param x X coordinate (tile).
     * @param y Y coordinate (tile).
     * @pre (x,y) must be in bounds.
     */
    Cell Get(int x, int y) const;

    /**
     * @brief Digs a tile, converting it to a tunnel.
     * @param x X coordinate (tile).
     * @param y Y coordinate (tile).
     * @pre (x,y) must be in bounds.
     */
    void Dig(int x, int y);

    /**
     * @brief Checks if (x,y) is a dug tunnel.
     * @param x X coordinate (tile).
     * @param y Y coordinate (tile).
     * @return true if (x,y) is in-bounds and a tunnel.
     */
    bool IsDug(int x, int y) const;

    /**
     * @brief Alias for @ref IsDug for readability in pathing code.
     * @param x X coordinate (tile).
     * @param y Y coordinate (tile).
     * @return true if (x,y) is an in-bounds tunnel.
     */
    bool IsTunnel(int x, int y) const { return IsDug(x, y); }

private:
    int m_cols;                      ///< Number of columns.
    int m_rows;                      ///< Number of rows. 
    std::vector<Cell> m_cells;       ///< Row-major storage of cells.

    /**
     * @brief Flattens (x,y) to an index in @ref m_cells.
     * @param x X coordinate (tile).
     * @param y Y coordinate (tile).
     * @return Row-major index into @ref m_cells.
     * @pre (x,y) must be in bounds.
     */
    std::size_t Index(int x, int y) const;
};

#endif /* EARTHGRID */
