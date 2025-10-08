/**
 * @file ChaserMonster.cpp
 * @brief Implements the BFS pathfinding logic for ChaserMonster.
 */

#include "ChaserMonster.h"
#include "EarthGrid.h"

#include <queue>
#include <vector>
#include <utility>

namespace {
     /** @brief Horizontal direction deltas for BFS. */
    constexpr int DX[4] = { 1, -1, 0, 0 };
    /** @brief Vertical direction deltas for BFS. */
    constexpr int DY[4] = { 0, 0, 1, -1 };

    /**
     * @brief Converts 2D grid coordinates to a 1D index.
     * @param x X-coordinate (tile).
     * @param y Y-coordinate (tile).
     * @param cols Number of columns in the grid.
     * @return A flattened index value.
     */

    inline int idx(int x, int y, int cols) noexcept { return y * cols + x; }
}

void ChaserMonster::PlanPath(EarthGrid& grid, int targetX, int targetY) {
    m_path.clear();
     // If current or target tile isn't a tunnel, stop pathfinding
    if (!grid.IsTunnel(m_x, m_y) || !grid.IsTunnel(targetX, targetY))
        return;

    const int cols = grid.Columns();
    const int rows = grid.Rows();

    auto idx = [cols](int x, int y) { return y * cols + x; };

    std::vector<bool> visited(static_cast<std::size_t>(cols * rows), false);
    std::vector<std::pair<int,int>> parent(static_cast<std::size_t>(cols * rows), {-1, -1});
    std::queue<std::pair<int,int>> q;
    q.push({m_x, m_y});
    visited[idx(m_x, m_y)] = true;
    bool found = false;

    // Breadth-first search (BFS) loop
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();

        if (x == targetX && y == targetY) {
            found = true;
            break;
        }

        for (int k = 0; k < 4; ++k) {
            const int nx = x + DX[k];
            const int ny = y + DY[k];

            if (!grid.InBounds(nx, ny)) continue;
            if (!grid.IsTunnel(nx, ny)) continue;

            const auto nidx = idx(nx, ny);
            if (visited[nidx]) continue;

            visited[nidx] = true;
            parent[nidx]  = {x, y};
            q.push({nx, ny});
        }
    }

    if (!found) return;

    // Reconstruct path from target to start
    std::vector<std::pair<int,int>> rev;
    int cx = targetX, cy = targetY;
    rev.push_back({cx, cy});

    while (!(cx == m_x && cy == m_y)) {
        auto p = parent[idx(cx, cy)];
        if (p.first == -1 && p.second == -1) {
            m_path.clear();
            return;
        }
        rev.push_back(p);
        cx = p.first; cy = p.second;
    }
    m_path.assign(rev.rbegin(), rev.rend());
}
