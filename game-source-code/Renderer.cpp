#include "Renderer.h"
#include "Game.h"          
#include "EarthGrid.h"
#include "Monster.h"
#include "raylib-cpp.hpp"  
#include <algorithm>

void Renderer::DrawSplash(const Game& game) const {
    DrawText("DIG DUG - Final Submission", 40, 60, 38, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);
    DrawText("Move: Arrows   Fire: F   Restart: R", 60, 270, 20, RAYWHITE);
    DrawText("Press and hold F to inflate monsters", 60, 300, 20, RAYWHITE);
    DrawText("Rocks can crush both Dig Dug and monsters", 60, 330, 20, RAYWHITE);
}

void Renderer::DrawGrid(const Game& game) const {
    const auto& grid = game.m_grid;
    const int cols = grid.Columns();
    const int rows = grid.Rows();
    const int t    = GameConstants::Tile;

    const float gridW = cols * (float)t;
    const float gridH = rows * (float)t;

    const float sxPerPx = game.m_hasEarthTexture ? (game.m_earthTexture.width / gridW) : 1.0f;
    const float syPerPx = game.m_hasEarthTexture ? (game.m_earthTexture.height / gridH) : 1.0f;

    for (std::size_t i = 0; i < grid.Count(); ++i) {
        int x  = (int)(i % cols);
        int y  = (int)(i / cols);
        int px = x * t;
        int py = y * t;

        if (grid.Get(x, y) == Cell::Earth) {
            if (game.m_hasEarthTexture) {
                Rectangle src{ px * sxPerPx, py * syPerPx, t * sxPerPx, t * syPerPx };
                Rectangle dst{ (float)px, (float)py, (float)t, (float)t };
                DrawTexturePro(game.m_earthTexture, src, dst, {0,0}, 0.0f, WHITE);
            } else {
                DrawRectangle(px, py, t, t, Color{139,69,19,255});
            }
        } else {
            DrawRectangle(px, py, t, t, BLACK);
        }
    }
}

void Renderer::DrawPlayer(const Game& game) const {
    const int t  = GameConstants::Tile;
    const int px = game.m_player.X() * t;
    const int py = game.m_player.Y() * t;

    if (game.m_hasPlayerTexture) {
        Rectangle src{0, 0, (float)game.m_playerTexture.width, (float)game.m_playerTexture.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        DrawTexturePro(game.m_playerTexture, src, dst, {0,0}, 0.0f, WHITE);
    } else {
        DrawCircle(px + t/2, py + t/2, (float)t * 0.4f, SKYBLUE);
    }
}

void Renderer::DrawMonsters(const Game& game) const {
    const int t = GameConstants::Tile;
    for (std::size_t i = 0; i < game.m_monsters.size(); ++i) {
        const auto& mon = game.m_monsters[i];
        if (mon->IsDead()) continue;

        const int px = mon->X() * t;
        const int py = mon->Y() * t;

        float scale = 1.0f;
        if (game.m_isInflating && (int)i == game.m_inflatingIdx) {
            double elapsed = GetTime() - game.m_inflateStartTime;
            float p = (float)(elapsed / game.m_timeToPopVis);
            p = std::clamp(p, 0.0f, 1.0f);
            float eased = p * p * (3.0f - 2.0f * p);
            scale = 2.0f + 0.6f * eased + 0.05f * std::sin(GetTime() * 12.0);
        }

        if (game.m_hasRedTexture) {
            Rectangle src{0, 0, (float)game.m_redMonsterTexture.width, (float)game.m_redMonsterTexture.height};
            float w = t * scale;
            float h = t * scale;
            Rectangle dst{ px + (t - w)*0.5f, py + (t - h)*0.5f, w, h };
            DrawTexturePro(game.m_redMonsterTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            float w = t * scale;
            float h = t * scale;
            DrawRectangle((int)(px + (t - w)*0.5f), (int)(py + (t - h)*0.5f), (int)w, (int)h, RED);
        }
    }
}