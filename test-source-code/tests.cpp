#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "EarthGrid.h"
#include "DigDug.h"
#include "Direction.h"
#include "raylib.h"
#include "GameConstants.h"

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




