#ifndef CHASER_MONSTER_H
#define CHASER_MONSTER_H

#include "Monster.h"
#include <queue>

class ChaserMonster : public Monster {
public:
    using Monster::Monster; // inherit constructors
protected:
    inline void PlanPath(EarthGrid& grid, int targetX, int targetY) override {
        m_path.clear();
        if (!IsTunnel(grid, m_x, m_y) || !IsTunnel(grid, targetX, targetY)) return;

        const int cols = grid.Columns();
        auto idx = [cols](int x, int y) { return y*cols + x; };

        std::queue<std::pair<int,int>> q;
        std::vector<bool> visited((size_t)(cols*grid.Rows()), false);
        std::vector<std::pair<int,int>> parent((size_t)(cols*grid.Rows()), {-1,-1});

        q.push({m_x, m_y});
        visited[idx(m_x, m_y)] = true;

        const int dx[4] = {1,-1,0,0};
        const int dy[4] = {0,0,1,-1};
        bool found = false;

        while (!q.empty()) {
            auto [cx, cy] = q.front(); q.pop();
            if (cx == targetX && cy == targetY) { found = true; break; }
            for (int k = 0; k < 4; ++k) {
                int nx = cx + dx[k], ny = cy + dy[k];
                if (!grid.InBounds(nx, ny) || grid.Get(nx, ny) != Cell::Tunnel) continue;
                int idn = idx(nx, ny);
                if (visited[idn]) continue;
                visited[idn] = true;
                parent[idn] = {cx, cy};
                q.push({nx, ny});
            }
        }
        if (!found) return;

        std::vector<std::pair<int,int>> rev;
        int x = targetX, y = targetY;
        rev.push_back({x, y});
        while (!(x == m_x && y == m_y)) {
            auto p = parent[idx(x, y)];
            if (p.first == -1 && p.second == -1) break;
            rev.push_back(p);
            x = p.first; y = p.second;
        }
        m_path.assign(rev.rbegin(), rev.rend());
    }
};

#endif // CHASER_MONSTER_H
