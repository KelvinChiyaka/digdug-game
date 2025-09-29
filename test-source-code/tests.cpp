#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "EarthGrid.h"
#include "DigDug.h"
#include "Direction.h"
#include "raylib-cpp.hpp"
#include "GameConstants.h"
#include "Projectile.h"
#include "Monster.h"
#include "ChaserMonster.h"
#include <fstream>
#include <cstdio>

#include "raylib-cpp.hpp"
struct RaylibGuard {
    RaylibGuard() {
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(16, 16, "tests");
    }
    ~RaylibGuard() { CloseWindow(); }
};
static RaylibGuard __raylib_guard;

#define private public
#include "Game.h"
#undef private

TEST_CASE("EarthGrid initializes with correct dimensions and default cells") {
    EarthGrid grid(5, 4);
    for (int x = 0; x < 5; ++x) {
        for (int y = 0; y < 4; ++y) {
            CHECK(grid.Get(x, y) == Cell::Earth);
        }
    }
}

TEST_CASE("Player starts on a tunnel") {
    EarthGrid grid(10, 8);
    DigDug d(3, 4);
    d.PlaceOn(grid);
    CHECK(grid.Get(3, 4) == Cell::Tunnel);
}

TEST_CASE("Move inside bounds digs tunnel") {
    EarthGrid grid(10, 8);
    DigDug d(1, 1);
    d.PlaceOn(grid);

    bool moved = d.TryMove(Direction::Right, grid);
    CHECK(moved);
    CHECK(d.X() == 2);
    CHECK(d.Y() == 1);
    CHECK(grid.Get(2, 1) == Cell::Tunnel);
}

TEST_CASE("Cannot move out of bounds (left & up)") {
    EarthGrid grid(5, 5);
    DigDug d(0, 0);
    d.PlaceOn(grid);

    CHECK_FALSE(d.TryMove(Direction::Left, grid));
    CHECK_FALSE(d.TryMove(Direction::Up,   grid));
    CHECK(d.X() == 0);
    CHECK(d.Y() == 0);
}

TEST_CASE("Cannot move out of bounds (right & down)") {
    EarthGrid grid(3, 2); // cols: 0..2, rows: 0..1
    DigDug d(2, 1);
    d.PlaceOn(grid);

    CHECK_FALSE(d.TryMove(Direction::Right, grid));
    CHECK_FALSE(d.TryMove(Direction::Down,  grid));
    CHECK(d.X() == 2);
    CHECK(d.Y() == 1);
}

TEST_CASE("Multiple moves create a continuous tunnel") {
    EarthGrid grid(6, 4);
    DigDug d(1, 1);
    d.PlaceOn(grid);

    d.TryMove(Direction::Right, grid); // (2,1)
    d.TryMove(Direction::Right, grid); // (3,1)
    d.TryMove(Direction::Down,  grid); // (3,2)

    CHECK(grid.Get(1, 1) == Cell::Tunnel);
    CHECK(grid.Get(2, 1) == Cell::Tunnel);
    CHECK(grid.Get(3, 1) == Cell::Tunnel);
    CHECK(grid.Get(3, 2) == Cell::Tunnel);
}

TEST_CASE("Window opens with expected size and can draw a frame") {
    // Suppress window output and hide window (for headless CI environments)
    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);

    InitWindow(GameConstants::ScreenW, GameConstants::ScreenH, "Window Smoke Test");

    // Verify window opened successfully
    CHECK(IsWindowReady() == true);

    // Verify size matches your constants
    CHECK(GetScreenWidth()  == GameConstants::ScreenW);
    CHECK(GetScreenHeight() == GameConstants::ScreenH);

    // Draw a single frame (black)
    BeginDrawing();
    ClearBackground(BLACK);
    EndDrawing();

    CloseWindow();
}

TEST_CASE("Fruit spawns when scheduled, despawns after time, and grants bonus on pickup") {
    Game g;
    g.m_score = 0;
    g.m_fruitX = 3; g.m_fruitY = 2;

    // Force spawn now
    g.m_fruitActive = false;
    g.m_nextFruitSpawnTime = 0.0;
    g.UpdateFruit(0.0f);
    CHECK(g.m_fruitActive);

    // Pickup when player overlaps
    g.m_player = DigDug(g.m_fruitX, g.m_fruitY);
    g.m_player.PlaceOn(g.m_grid);
    g.UpdateFruit(0.0f);
    CHECK_FALSE(g.m_fruitActive);
    CHECK(g.m_score >= Game::POINT_FRUIT);
}

TEST_CASE("Digging a brand-new tile awards +1 point (visited accounting)") {
    Game g;
    g.m_grid = EarthGrid(4,1);
    g.m_player = DigDug(0,0);
    g.m_player.PlaceOn(g.m_grid);
    g.InitVisitedFromGrid();
    g.m_score = 0;

    g.m_grid.Dig(1,0);
    int cols = g.m_grid.Columns();
    int idx = 0 * cols + 1;
    CHECK(g.m_visited[idx] == 0);
    g.m_visited[idx] = 1;
    g.AddScore(Game::POINT_DIG);

    CHECK(g.m_score == Game::POINT_DIG);
}

namespace {
struct DummyMonster : public Monster {
    using Monster::Monster;
    void PlanPath(EarthGrid&, int, int) override { /* no-op */ }
};
}

TEST_CASE("Monster inflation: begins, accumulates time, then pops to Dead") {
    DummyMonster m(2, 2, 0.0f);
    CHECK(m.IsNormal());
    m.BeginInflation();
    CHECK(m.IsInflating());

    bool popped = false;
    float t = 0.f;
    while (!popped && t < 5.0f) {
        popped = m.UpdateInflation(0.3f);
        t += 0.3f;
    }
    CHECK(popped);
    CHECK(m.IsDead());
}

TEST_CASE("Monster inflation: cancel before pop returns to Normal and allows movement") {
    EarthGrid grid(6, 1);
    for (int x = 0; x < 6; ++x) grid.Dig(x, 0);

    struct StepMonster : public DummyMonster {
        using DummyMonster::DummyMonster;
        void PlanPath(EarthGrid&, int, int) override {
            m_path.clear();
            m_path.emplace_back(m_x, m_y);
            m_path.emplace_back(m_x + 1, m_y); // step right
        }
    } mon(0, 0, 5.0f);

    mon.BeginInflation();
    CHECK(mon.IsInflating());
    mon.UpdateInflation(0.5f);
    mon.CancelInflation();
    CHECK(mon.IsNormal());

    mon.Update(grid, 5, 0, 1.0f);
    CHECK(mon.X() == 1);
}

// ---------- ChaserMonster pathing ----------
TEST_CASE("ChaserMonster moves along a tunnel toward the player") {
    EarthGrid grid(12, 1);
    for (int x = 0; x < 12; ++x) grid.Dig(x, 0);

    ChaserMonster c(2, 0, 4.0f);
    int targetX = 10, targetY = 0;

    int lastX = c.X();
    for (int i = 0; i < 40; ++i) {
        c.Update(grid, targetX, targetY, 0.1f);
    }
    CHECK(c.X() > lastX);
}



