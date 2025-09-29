#ifndef EARTHGRID
#define EARTHGRID

#include <vector>
#include <cstddef>

enum class Cell { Earth, Tunnel };


class EarthGrid {
public:

    EarthGrid(int columns, int rows);

    /// @return The number of columns in the grid.
    int Columns() const;

    /// @return The number of rows in the grid.
    int Rows() const;

    /// @return The total number of cells in the grid.
    std::size_t Count() const;

    /// @return true if (x,y) is inside the grid.
    bool InBounds(int x, int y) const;

    Cell Get(int x, int y) const;

    void Dig(int x, int y);

    /// @return true if (x,y) is a dug tunnel (and in-bounds).
    bool IsDug(int x, int y) const;


    bool IsTunnel(int x, int y) const { return IsDug(x, y); }

private:
    int m_cols, m_rows;
    std::vector<Cell> m_cells;

    std::size_t Index(int x, int y) const;
};

#endif /* EARTHGRID */
