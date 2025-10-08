#include "Renderer.h"
#include "Game.h"          
#include "EarthGrid.h"
#include "Monster.h"
#include "raylib-cpp.hpp"  
#include <algorithm>

void Renderer::Draw(const Game& game) const {
    BeginDrawing();
    ClearBackground(BLACK);

    if (game.m_state == ScreenState::Splash)
        DrawSplash(game);
    else {
        DrawWorld(game);
        if (game.m_state == ScreenState::GameOver)
            DrawGameOver(game);
    }

    EndDrawing();
}

void Renderer::DrawSplash(const Game& game) const {
    DrawText("DIG DUG - Final Submission", 40, 60, 38, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);
    DrawText("Move: Arrows   Fire: F   Restart: R", 60, 270, 20, RAYWHITE);
    DrawText("Press and hold F to inflate monsters", 60, 300, 20, RAYWHITE);
    DrawText("Rocks can crush both Dig Dug and monsters", 60, 330, 20, RAYWHITE);
}

void Renderer::DrawWorld(const Game& game) const {
    DrawGrid(game);
    DrawPlayer(game);
    DrawMonsters(game);
    DrawBullet(game);
    DrawFruit(game);
    DrawLives(game);
    DrawScore(game);
    DrawRocks(game);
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

void Renderer::DrawBullet(const Game& game) const {
    const int t = GameConstants::Tile;
    const bool inflating =
        game.m_isInflating && game.m_inflatingIdx >= 0 &&
        game.m_inflatingIdx < (int)game.m_monsters.size();

    const bool hasTip = (game.m_bullet.lastX >= 0 && game.m_bullet.lastY >= 0);
    if (!inflating && !game.m_bullet.active && !(hasTip && game.m_bullet.ropeHold > 0.0f)) return;

    const Vector2 a{ game.m_player.X()*t + t*0.5f, game.m_player.Y()*t + t*0.5f };
    Vector2 b{};

    if (inflating) {
        const auto& mon = game.m_monsters[game.m_inflatingIdx];
        b = { mon->X()*t + t*0.5f, mon->Y()*t + t*0.5f };
    } else if (game.m_bullet.active && hasTip) {
        b = { game.m_bullet.lastX*t + t*0.5f, game.m_bullet.lastY*t + t*0.5f };
    } else if (hasTip && game.m_bullet.ropeHold > 0.0f) {
        const float k = 1.0f - (game.m_bullet.ropeHold / game.m_bullet.ropeHoldMax);
        const Vector2 tip{ game.m_bullet.lastX*t + t*0.5f, game.m_bullet.lastY*t + t*0.5f };
        b = { a.x + (tip.x - a.x) * (1.0f - k), a.y + (tip.y - a.y) * (1.0f - k) };
    } else return;

    const float ropeThickness = inflating ? (t * 0.28f) : (t * 0.18f);
    DrawLineEx(a, b, ropeThickness, YELLOW);
    DrawCircleV(b, t * 0.15f, GOLD);
}

void Renderer::DrawLives(const Game& game) const {
    if (game.m_lives <= 0) return;
    const int t = GameConstants::Tile;
    const int pad = 10, gap = 6;
    const int icon = (int)(t * 0.8f), y = pad;

    for (int i = 0; i < game.m_lives; ++i) {
        int x = GameConstants::ScreenW - pad - (i+1)*icon - i*gap;
        if (game.m_hasPlayerTexture) {
            Rectangle src{0, 0, (float)game.m_playerTexture.width, (float)game.m_playerTexture.height};
            Rectangle dst{(float)x, (float)y, (float)icon, (float)icon};
            DrawTexturePro(game.m_playerTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            DrawCircle(x + icon/2, y + icon/2, icon * 0.4f, SKYBLUE);
        }
    }
}

void Renderer::DrawScore(const Game& game) const {
    const int pad = 10, fs = 22;
    DrawText(TextFormat("SCORE: %d", game.m_score), pad, pad, fs, RAYWHITE);
    DrawText(TextFormat("HI: %d", game.m_highScore), pad, pad + fs + 4, 20, GOLD);
}

void Renderer::DrawFruit(const Game& game) const {
    if (!game.m_fruitActive) return;
    const int t = GameConstants::Tile;
    const int px = game.m_fruitX * t;
    const int py = game.m_fruitY * t;

    if (game.m_hasFruitTexture) {
        Rectangle src{0, 0, (float)game.m_fruitTexture.width, (float)game.m_fruitTexture.height};
        Rectangle dst{(float)px, (float)py, (float)t, (float)t};
        DrawTexturePro(game.m_fruitTexture, src, dst, {0,0}, 0.0f, WHITE);
    } else {
        DrawCircle(px + t/2, py + t/2, (float)t * 0.35f, ORANGE);
    }
}

void Renderer::DrawRocks(const Game& game) const {
    const int t = GameConstants::Tile;

    for (const auto& r : game.m_rocks) {
        const int px = r.x * t;
        const int py = r.y * t;

        float offset = (r.state == RockState::Shaking && std::sin(GetTime() * 40.0) > 0.0) ? 1.0f : -1.0f;

        if (game.m_hasRockTexture) {
            Rectangle src{0, 0, (float)game.m_rockTexture.width, (float)game.m_rockTexture.height};
            Rectangle dst{(float)px + offset, (float)py, (float)t, (float)t};
            DrawTexturePro(game.m_rockTexture, src, dst, {0,0}, 0.0f, WHITE);
        } else {
            Color c = (r.state == RockState::Smashed) ? Color{120,120,120,255} : Color{180,180,180,255};
            DrawRectangle(px + (int)offset, py, t, t, c);
        }
    }
}

void Renderer::DrawGameOver(const Game& game) const {
    const char* msg = (game.m_result == GameResult::Won) ? "YOU WIN!" : "GAME OVER!";
    int fontSize = 32;
    int w = MeasureText(msg, fontSize);
    int x = (GameConstants::ScreenW - w) / 2;
    DrawRectangle(0, 0, GameConstants::ScreenW, 60, Fade(BLACK, 0.5f));
    DrawText(msg, x, 20, fontSize, RAYWHITE);
    DrawText("Press R to restart", 20, GameConstants::ScreenH - 30, 20, RAYWHITE);
}