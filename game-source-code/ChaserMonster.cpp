#include "ChaserMonster.h"
#include "EarthGrid.h"

#include <queue>
#include <vector>
#include <utility>

namespace {
    constexpr int DX[4] = { 1, -1, 0, 0 };
    constexpr int DY[4] = { 0, 0, 1, -1 };

    inline int idx(int x, int y, int cols) noexcept { return y * cols + x; }
}

void ChaserMonster::PlanPath(EarthGrid& grid, int targetX, int targetY) {
    m_path.clear();

    // Only plan if both start and goal are tunnels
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

    // Reconstruct from target then start, then reverse into m_path
    std::vector<std::pair<int,int>> rev;
    int cx = targetX, cy = targetY;
    rev.push_back({cx, cy});

    while (!(cx == m_x && cy == m_y)) {
        auto p = parent[idx(cx, cy)];
        if (p.first == -1 && p.second == -1) {
            // Shouldn't happen since we found a path, but just in case
            m_path.clear();
            return;
        }
        rev.push_back(p);
        cx = p.first; cy = p.second;
    }
    m_path.assign(rev.rbegin(), rev.rend());
}
