#ifndef EARTHGRID
#define EARTHGRID

#include <vector>
#include <cstddef>

/// Type of a cell in the underground grid.
enum class Cell { Earth, Tunnel };

/// Stores the underground cells and lets Dig-Dug dig tunnels.
class EarthGrid {
public:
    /// Create a grid with given size (in tiles).
    EarthGrid(int columns, int rows);

    /// @return The number of columns in the grid.
    int Columns() const;

    /// @return The number of rows in the grid.
    int Rows() const;
    
    /// @return The total number of cells in the grid.
    std::size_t Count() const;

    /// @return true if (x,y) is inside the grid.
    bool InBounds(int x, int y) const;

    /// Get the cell at (x,y). Assumes (x,y) is in-bounds.
    Cell Get(int x, int y) const;

    /// Set the cell at (x,y) to Tunnel. Assumes (x,y) is in-bounds.
    void Dig(int x, int y);

private:
    int m_cols, m_rows;
    std::vector<Cell> m_cells;

    std::size_t Index(int x, int y) const;
};

#endif /* EARTHGRID */
