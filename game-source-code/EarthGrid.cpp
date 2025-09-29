#include "EarthGrid.h"

EarthGrid::EarthGrid(int columns, int rows)
    : m_cols(columns),
      m_rows(rows),
      m_cells(static_cast<std::size_t>(columns * rows), Cell::Earth) {}

int EarthGrid::Columns() const { return m_cols; }
int EarthGrid::Rows()   const { return m_rows; }
std::size_t EarthGrid::Count() const { return m_cells.size(); }

bool EarthGrid::InBounds(int x, int y) const {
    return x >= 0 && x < m_cols && y >= 0 && y < m_rows;
}

Cell EarthGrid::Get(int x, int y) const {
    return m_cells[Index(x, y)];
}

void EarthGrid::Dig(int x, int y) {
    m_cells[Index(x, y)] = Cell::Tunnel;
}

bool EarthGrid::IsDug(int x, int y) const {
    if (!InBounds(x, y)) return false;
    return m_cells[Index(x, y)] == Cell::Tunnel;
}

std::size_t EarthGrid::Index(int x, int y) const {
    return static_cast<std::size_t>(y * m_cols + x);
}
