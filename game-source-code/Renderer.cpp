/**
 * @file Renderer.cpp
 * @brief Implements drawing of the world, entities, HUD, and screen overlays.
 */

#include "Renderer.h"
#include "Game.h"
#include "EarthGrid.h"
#include "Monster.h"
#include "raylib-cpp.hpp"
#include <algorithm>
#include <cmath>

void Renderer::Draw(const Game& game) const noexcept {
    BeginDrawing();
    ClearBackground(BLACK);

    if (game.State() == ScreenState::Splash) {
        DrawSplash(game);
    } else {
        DrawWorld(game);
        if (game.State() == ScreenState::GameOver)
            DrawGameOver(game);
    }

    EndDrawing();
}

void Renderer::DrawSplash(const Game& game) const noexcept {
    DrawText("DIG DUG - Final Submission", 40, 60, 38, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);
    DrawText("Move: Arrows   Fire: F   Restart: R", 60, 270, 20, RAYWHITE);
    DrawText("Press and hold F to inflate monsters", 60, 300, 20, RAYWHITE);
    DrawText("Rocks can crush both Dig Dug and monsters", 60, 330, 20, RAYWHITE);
}

void Renderer::DrawWorld(const Game& game) const noexcept {
    DrawGrid(game);
    DrawPlayer(game);
    DrawMonsters(game);
    DrawBullet(game);
    DrawFruit(game);
    DrawLives(game);
    DrawScore(game);
    DrawRocks(game);
}

void Renderer::DrawGrid(const Game& game) const noexcept {
    const auto& grid = game.Grid();
    const int cols = grid.Columns();
    const int rows = grid.Rows();
    const int t    = GameConstants::Tile;

    const float gridW = cols * (float)t;
    const float gridH = rows * (float)t;

    const bool hasEarth = game.HasEarthTexture();
    const float sxPerPx = hasEarth ? (game.EarthTexture().width  / gridW) : 1.0f;
    const float syPerPx = hasEarth ? (game.EarthTexture().height / gridH) : 1.0f;

    for (std::size_t i = 0; i < grid.Count(); ++i) {
        int x  = (int)(i % cols);
        int y  = (int)(i / cols);
        int px = x * t;
        int py = y * t;

        if (grid.Get(x, y) == Cell::Earth) {
            if (hasEarth) {
                Rectangle src{ px * sxPerPx, py * syPerPx, t * sxPerPx, t * syPerPx };
                Rectangle dst{ (float)px, (float)py, (float)t, (float)t };
                DrawTexturePro(game.EarthTexture(), src, dst, {0,0}, 0.0f, WHITE);
            } else {
                DrawRectangle(px, py, t, t, Color{139,69,19,255});
            }
        } else {
            DrawRectangle(px, py, t, t, BLACK);
        }
    }
}

void Renderer::DrawPlayer(const Game& game) const noexcept {
    const int t  = GameConstants::Tile;
    const int px = game.PlayerX() * t;
    const int py = game.PlayerY() * t;

    if (game.HasPlayerTexture()) {
        const Texture2D& tex = game.PlayerTexture();
        Rectangle src{0, 0, (float)tex.width, (float)tex.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        DrawTexturePro(tex, src, dst, {0,0}, 0.0f, WHITE);
    } else {
        DrawCircle(px + t/2, py + t/2, (float)t * 0.4f, SKYBLUE);
    }
}

void Renderer::DrawMonsters(const Game& game) const noexcept {
    const int t = GameConstants::Tile;
    const auto& monsters = game.Monsters();
    const bool inflating = game.IsInflating();
    const int  inflIdx   = game.InflatingIndex();

    for (std::size_t i = 0; i < monsters.size(); ++i) {
        const auto& mon = monsters[i];
        if (mon->IsDead()) continue;

        const int px = mon->X() * t;
        const int py = mon->Y() * t;

        float scale = 1.0f;
        if (inflating && (int)i == inflIdx) {
            double elapsed = GetTime() - game.InflateStartTime();
            float p = (float)(elapsed / game.TimeToPopVis());
            p = std::clamp(p, 0.0f, 1.0f);
            float eased = p * p * (3.0f - 2.0f * p);
            scale = 2.0f + 0.6f * eased + 0.05f * std::sin(GetTime() * 12.0);
        }

        if (game.HasRedTexture()) {
            const Texture2D& tex = game.RedMonsterTexture();
            Rectangle src{0, 0, (float)tex.width, (float)tex.height};
            float w = t * scale;
            float h = t * scale;
            Rectangle dst{ px + (t - w)*0.5f, py + (t - h)*0.5f, w, h };
            DrawTexturePro(tex, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            float w = t * scale;
            float h = t * scale;
            DrawRectangle((int)(px + (t - w)*0.5f), (int)(py + (t - h)*0.5f), (int)w, (int)h, RED);
        }
    }
}

void Renderer::DrawBullet(const Game& game) const noexcept {
    const int t = GameConstants::Tile;

    const bool inflating = game.IsInflating();
    const int  inflIdx   = game.InflatingIndex();
    const auto& monsters = game.Monsters();
    const auto& bullet   = game.Bullet();

    const bool hasTip = (bullet.lastX >= 0 && bullet.lastY >= 0);
    if (!inflating && !bullet.active && !(hasTip && bullet.ropeHold > 0.0f)) return;

    const Vector2 a{ game.PlayerX()*t + t*0.5f, game.PlayerY()*t + t*0.5f };
    Vector2 b{};

    if (inflating && inflIdx >= 0 && inflIdx < (int)monsters.size()) {
        const auto& mon = *monsters[inflIdx];
        b = { mon.X()*t + t*0.5f, mon.Y()*t + t*0.5f };
    } else if (bullet.active && hasTip) {
        b = { bullet.lastX*t + t*0.5f, bullet.lastY*t + t*0.5f };
    } else if (hasTip && bullet.ropeHold > 0.0f) {
        const float k = 1.0f - (bullet.ropeHold / bullet.ropeHoldMax); // 0→1
        const Vector2 tip{ bullet.lastX*t + t*0.5f, bullet.lastY*t + t*0.5f };
        b = { a.x + (tip.x - a.x) * (1.0f - k), a.y + (tip.y - a.y) * (1.0f - k) };
    } else {
        return;
    }

    const float ropeThickness = inflating ? (t * 0.28f) : (t * 0.18f);
    DrawLineEx(a, b, ropeThickness, YELLOW);
    DrawCircleV(b, t * 0.15f, GOLD);
}

void Renderer::DrawLives(const Game& game) const noexcept {
    const int lives = game.Lives();
    if (lives <= 0) return;

    const int t = GameConstants::Tile;
    const int pad = 10, gap = 6;
    const int icon = (int)(t * 0.8f), y = pad;

    for (int i = 0; i < lives; ++i) {
        int x = GameConstants::ScreenW - pad - (i+1)*icon - i*gap;
        if (game.HasPlayerTexture()) {
            const Texture2D& tex = game.PlayerTexture();
            Rectangle src{0, 0, (float)tex.width, (float)tex.height};
            Rectangle dst{(float)x, (float)y, (float)icon, (float)icon};
            DrawTexturePro(tex, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            DrawCircle(x + icon/2, y + icon/2, icon * 0.4f, SKYBLUE);
        }
    }
}

void Renderer::DrawScore(const Game& game) const noexcept{
    const int pad = 10, fs = 22;
    DrawText(TextFormat("SCORE: %d", game.Score()), pad, pad, fs, RAYWHITE);
    DrawText(TextFormat("HI: %d", game.HighScore()), pad, pad + fs + 4, 20, GOLD);
}

void Renderer::DrawFruit(const Game& game) const noexcept {
    if (!game.FruitActive()) return;
    const int t = GameConstants::Tile;
    const int px = game.FruitX() * t;
    const int py = game.FruitY() * t;

    if (game.HasFruitTexture()) {
        const Texture2D& tex = game.FruitTexture();
        Rectangle src{0, 0, (float)tex.width, (float)tex.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        DrawTexturePro(tex, src, dst, {0,0}, 0.0f, WHITE);
    } else {
        DrawCircle(px + t/2, py + t/2, (float)t * 0.35f, ORANGE);
    }
}

void Renderer::DrawRocks(const Game& game) const noexcept{
    const int t = GameConstants::Tile;
    const auto& rocks = game.Rocks();

    for (const auto& r : rocks) {
        const int px = r.x * t;
        const int py = r.y * t;

        float offset = (r.state == RockState::Shaking && std::sin(GetTime() * 40.0) > 0.0) ? 1.0f : -1.0f;

        if (game.HasRockTexture()) {
            const Texture2D& tex = game.RockTexture();
            Rectangle src{0, 0, (float)tex.width, (float)tex.height};
            Rectangle dst{(float)px + offset, (float)py, (float)t, (float)t};
            DrawTexturePro(tex, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            Color c = (r.state == RockState::Smashed) ? Color{120,120,120,255} : Color{180,180,180,255};
            DrawRectangle(px + (int)offset, py, t, t, c);
        }
    }
}

void Renderer::DrawGameOver(const Game& game) const noexcept {
    const char* msg = (game.Result() == GameResult::Won) ? "YOU WIN!" : "GAME OVER!";
    int fontSize = 32;
    int w = MeasureText(msg, fontSize);
    int x = (GameConstants::ScreenW - w) / 2;
    DrawRectangle(0, 0, GameConstants::ScreenW, 60, Fade(BLACK, 0.5f));
    DrawText(msg, x, 20, fontSize, RAYWHITE);
    DrawText("Press R to restart", 20, GameConstants::ScreenH - 30, 20, RAYWHITE);
}
