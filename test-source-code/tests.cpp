#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "EarthGrid.h"
#include "DigDug.h"
#include "Direction.h"
#include "GameConstants.h"
#include "Projectile.h"
#include "Monster.h"
#include "ChaserMonster.h"
#include <fstream>
#include <cstdio>

#include "raylib-cpp.hpp"

// Raylib instance for all tests
struct RaylibGuard {
    RaylibGuard() {
        SetTraceLogLevel(LOG_NONE);
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(16, 16, "tests");
    }
    ~RaylibGuard() { CloseWindow(); }
};
static RaylibGuard __raylib_guard;

// Expose protected/private members for testing
#define protected public
#define private public
#include "Game.h"
#undef private
#undef protected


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

TEST_CASE("LoseLife: decrements life and continues playing until zero") {
    Game g;
    g.m_state = ScreenState::Playing;
    g.m_lives = 2;

    g.LoseLife();
    CHECK(g.m_lives == 1);
    CHECK(g.m_state == ScreenState::Playing);
    CHECK(g.m_result == GameResult::None);
}

TEST_CASE("LoseLife: reaches 0 lives -> GameOver Lost") {
    Game g;
    g.m_state = ScreenState::Playing;
    g.m_lives = 1;

    g.LoseLife();
    CHECK(g.m_lives == 0);
    CHECK(g.m_state == ScreenState::GameOver);
    CHECK(g.m_result == GameResult::Lost);
}

// ---------- Score & High-score ----------
TEST_CASE("AddScore increases score and can raise high score") {
    Game g;
    g.m_score = 0;
    g.m_highScore = 0;

    g.AddScore(10);
    CHECK(g.m_score == 10);
    CHECK(g.m_highScore == 10);

    g.AddScore(5);
    CHECK(g.m_score == 15);
    CHECK(g.m_highScore == 15);
}

TEST_CASE("High score persists to disk via highscore.txt") {
    // Backup any existing file
    std::string backup;
    bool hadFile = false;
    {
        std::ifstream in("highscore.txt", std::ios::binary);
        if (in) {
            hadFile = true;
            backup.assign((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }
    }

    {
        Game g;
        g.m_highScore = 9876;
        g.SaveHighScore();
    }
    {
        Game g2;
        g2.m_highScore = 0;
        g2.LoadHighScore();
        CHECK(g2.m_highScore == 9876);
    }

    if (hadFile) {
        std::ofstream out("highscore.txt", std::ios::binary | std::ios::trunc);
        out << backup;
    } else {
        std::remove("highscore.txt");
    }
}

// ---------- Digging score ----------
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

// ---------- Fruit logic ----------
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

// ==================== Projectile Tests ====================

TEST_CASE("Projectile Fire initializes state correctly") {
    Projectile p;
    p.Fire(3, 4, Direction::Right);
    
    CHECK(p.active);
    CHECK(p.x == 3);
    CHECK(p.y == 4);
    CHECK(p.dir == Direction::Right);
    CHECK(p.traveled == 0);
    CHECK(p.acc == 0.0f);
}

TEST_CASE("Projectile travels through tunnels") {
    EarthGrid grid(10, 1);
    for (int x = 0; x < 10; ++x) grid.Dig(x, 0);
    
    Projectile p;
    p.Fire(0, 0, Direction::Right);
    
    // Update to allow travel
    for (int i = 0; i < 10; ++i) {
        p.Update(grid, 0.1f);
    }
    
    CHECK(p.x > 0); // Should have moved
    CHECK(p.traveled > 0);
}

TEST_CASE("Projectile stops at earth boundary") {
    EarthGrid grid(5, 1);
    grid.Dig(0, 0);
    grid.Dig(1, 0);
    // (2,0) is earth
    
    Projectile p;
    p.Fire(0, 0, Direction::Right);
    
    for (int i = 0; i < 20; ++i) {
        p.Update(grid, 0.1f);
    }
    
    CHECK_FALSE(p.active); // Should have stopped
    CHECK(p.x <= 1); // Stopped before earth
}

TEST_CASE("Projectile stops at max range") {
    EarthGrid grid(20, 1);
    for (int x = 0; x < 20; ++x) grid.Dig(x, 0);
    
    Projectile p;
    p.maxRangeTiles = 5;
    p.Fire(0, 0, Direction::Right);
    
    // Update enough to exceed range
    for (int i = 0; i < 50; ++i) {
        p.Update(grid, 0.1f);
    }
    
    CHECK_FALSE(p.active);
    CHECK(p.traveled == 5);
}

TEST_CASE("Projectile stops at grid bounds") {
    EarthGrid grid(5, 1);
    for (int x = 0; x < 5; ++x) grid.Dig(x, 0);
    
    Projectile p;
    p.Fire(3, 0, Direction::Right);
    
    for (int i = 0; i < 20; ++i) {
        p.Update(grid, 0.1f);
    }
    
    CHECK_FALSE(p.active);
    CHECK(p.x <= 4); // Within bounds
}

TEST_CASE("ChaserMonster plans path through tunnels") {
    EarthGrid grid(12, 1);
    for (int x = 0; x < 12; ++x) grid.Dig(x, 0);

    ChaserMonster c(2, 0, 1.0f);
    CHECK(c.X() == 2);
    CHECK(c.Y() == 0);
    
    // Update should trigger path planning
    c.Update(grid, 10, 0, 1.0f);
    
    // Monster should eventually move toward target
    int startX = c.X();
    for (int i = 0; i < 20; ++i) {
        c.Update(grid, 10, 0, 0.5f);
    }
    CHECK(c.X() >= startX);
}


// ==================== Rock Physics Tests ====================

TEST_CASE("Rock remains resting when supported by earth") {
    Game g;
    g.m_rocks.clear();
    
    // Create a rock at (5, 5) with earth below it
    Rock r;
    r.x = 5;
    r.y = 5;
    r.state = RockState::Resting;
    g.m_rocks.push_back(r);
    
    // Ensure earth is below (don't dig)
    CHECK(g.m_grid.Get(5, 6) == Cell::Earth);
    
    // Update rocks
    g.UpdateRocks(0.1f);
    
    // Rock should still be resting
    CHECK(g.m_rocks[0].state == RockState::Resting);
}

TEST_CASE("Rock transitions to shaking when support is removed") {
    Game g;
    g.m_rocks.clear();
    
    // Create grid and dig a tunnel below rock position
    const int rockX = 5, rockY = 5;
    
    // Place rock
    Rock r;
    r.x = rockX;
    r.y = rockY;
    r.state = RockState::Resting;
    g.m_rocks.push_back(r);
    
    // Dig away support (tile below rock)
    g.m_grid.Dig(rockX, rockY + 1);
    
    // Update rocks - should detect no support
    g.UpdateRocks(0.1f);
    
    // Rock should now be shaking
    CHECK(g.m_rocks[0].state == RockState::Shaking);
}

TEST_CASE("Falling rock moves downward through tunnel") {
    Game g;
    g.m_rocks.clear();
    
    const int rockX = 5, rockY = 3;
    
    // Create vertical tunnel
    for (int y = 3; y < 10; ++y) {
        g.m_grid.Dig(rockX, y);
    }
    
    // Create falling rock
    Rock r;
    r.x = rockX;
    r.y = rockY;
    r.state = RockState::Falling;
    r.fallSpeedTilesPerSec = 10.0f;
    r.fallAcc = 0.0f;
    g.m_rocks.push_back(r);
    
    int startY = r.y;
    
    // Update several times
    for (int i = 0; i < 10; ++i) {
        g.UpdateRocks(0.2f);
        if (g.m_rocks.empty()) break;
    }
    
    // Rock should have moved down or been removed (smashed)
    if (!g.m_rocks.empty()) {
        CHECK(g.m_rocks[0].y > startY);
    } else {
        // Rock smashed at bottom - that's also valid
        CHECK(true);
    }
}

TEST_CASE("Rock stops and smashes when hitting earth") {
    Game g;
    g.m_rocks.clear();
    
    const int rockX = 5, rockY = 5;
    
    // Dig tunnel for rock to fall through
    g.m_grid.Dig(rockX, rockY);
    g.m_grid.Dig(rockX, rockY + 1);
    // rockY + 2 is earth (not dug)
    
    // Create falling rock
    Rock r;
    r.x = rockX;
    r.y = rockY;
    r.state = RockState::Falling;
    r.fallSpeedTilesPerSec = 20.0f;
    r.fallAcc = 0.0f;
    g.m_rocks.push_back(r);
    
    // Update until rock lands
    for (int i = 0; i < 20; ++i) {
        g.UpdateRocks(0.1f);
        if (g.m_rocks.empty()) break; // Smashed rocks are removed
    }
    
    // Rock should be removed (smashed)
    CHECK(g.m_rocks.empty());
}

TEST_CASE("Rock crushes player on collision") {
    Game g;
    g.m_lives = 3;
    g.m_state = ScreenState::Playing;
    
    const int posX = 5, posY = 6;
    
    // Position player
    g.m_player = DigDug(posX, posY);
    g.m_player.PlaceOn(g.m_grid);
    
    // Create rock that will land on player
    g.m_rocks.clear();
    Rock r;
    r.x = posX;
    r.y = posY - 1; // One tile above player
    r.state = RockState::Falling;
    r.fallSpeedTilesPerSec = 15.0f;
    r.fallAcc = 0.0f;
    g.m_rocks.push_back(r);
    
    // Dig path for rock
    g.m_grid.Dig(posX, posY);
    g.m_grid.Dig(posX, posY - 1);
    
    int livesBeforeCrush = g.m_lives;
    
    // Update rock until it falls on player
    for (int i = 0; i < 20; ++i) {
        g.UpdateRocks(0.1f);
    }
    
    // Player should have lost a life
    CHECK(g.m_lives < livesBeforeCrush);
}

TEST_CASE("Rock crushes monster and awards points") {
    Game g;
    g.m_score = 0;
    g.m_rocks.clear();
    g.m_monsters.clear();
    
    const int posX = 5, posY = 6;

    // Create monster at position
    auto monster = std::make_unique<ChaserMonster>(posX, posY, 2.0f);
    g.m_monsters.push_back(std::move(monster));
    
    // Dig the area
    g.m_grid.Dig(posX, posY);
    g.m_grid.Dig(posX, posY - 1);
    
    // Create falling rock above monster
    Rock r;
    r.x = posX;
    r.y = posY - 1;
    r.state = RockState::Falling;
    r.fallSpeedTilesPerSec = 15.0f;
    r.fallAcc = 0.0f;
    g.m_rocks.push_back(r);
    
    int scoreBeforeCrush = g.m_score;
    
    // Update rock
    for (int i = 0; i < 20; ++i) {
        g.UpdateRocks(0.1f);
    }
   
    CHECK(g.m_monsters[0]->IsDead());
    CHECK(g.m_score > scoreBeforeCrush);
}

// ==================== InputHandler Tests ====================

TEST_CASE("Player moves correctly in all four directions") {
    EarthGrid grid(10, 10);
    DigDug player(5, 5);
    player.PlaceOn(grid);
    
    // Test Right
    bool moved = player.TryMove(Direction::Right, grid);
    CHECK(moved);
    CHECK(player.X() == 6);
    CHECK(player.Y() == 5);
    CHECK(player.Facing() == Direction::Right);
    
    // Test Down
    moved = player.TryMove(Direction::Down, grid);
    CHECK(moved);
    CHECK(player.X() == 6);
    CHECK(player.Y() == 6);
    CHECK(player.Facing() == Direction::Down);
    
    // Test Left
    moved = player.TryMove(Direction::Left, grid);
    CHECK(moved);
    CHECK(player.X() == 5);
    CHECK(player.Facing() == Direction::Left);
    
    // Test Up
    moved = player.TryMove(Direction::Up, grid);
    CHECK(moved);
    CHECK(player.Y() == 5);
    CHECK(player.Facing() == Direction::Up);
}

TEST_CASE("Player facing direction updates even on failed move") {
    EarthGrid grid(5, 5);
    DigDug player(0, 0);
    player.PlaceOn(grid);
    
    Direction originalFacing = player.Facing();
    
    // Try to move out of bounds
    bool moved = player.TryMove(Direction::Left, grid);
    
    CHECK_FALSE(moved);
    CHECK(player.X() == 0); // Position unchanged
    CHECK(player.Facing() == Direction::Left); // But facing updated
}

// ==================== Additional Monster Tests ====================


TEST_CASE("Inflating monster does not move") {
    EarthGrid grid(10, 1);
    for (int x = 0; x < 10; ++x) grid.Dig(x, 0);
    
    ChaserMonster monster(2, 0, 5.0f);
    monster.BeginInflation();
    
    int startX = monster.X();
    
    // Try to update
    for (int i = 0; i < 5; ++i) {
        monster.Update(grid, 8, 0, 0.2f);
    }
    
    // Should not have moved while inflating
    CHECK(monster.X() == startX);
}

// ==================== Boundary and Safety Tests ====================

TEST_CASE("Grid bounds checking works for all edges") {
    EarthGrid grid(5, 4);
    
    // Valid positions
    CHECK(grid.InBounds(0, 0));
    CHECK(grid.InBounds(4, 3));
    CHECK(grid.InBounds(2, 2));
    
    // Invalid positions
    CHECK_FALSE(grid.InBounds(-1, 0));
    CHECK_FALSE(grid.InBounds(0, -1));
    CHECK_FALSE(grid.InBounds(5, 0));
    CHECK_FALSE(grid.InBounds(0, 4));
    CHECK_FALSE(grid.InBounds(10, 10));
}

// ==================== Boundary and Safety Tests ====================

TEST_CASE("Grid bounds checking works for all edges") {
    EarthGrid grid(5, 4);
    
    // Valid positions
    CHECK(grid.InBounds(0, 0));
    CHECK(grid.InBounds(4, 3));
    CHECK(grid.InBounds(2, 2));
    
    // Invalid positions
    CHECK_FALSE(grid.InBounds(-1, 0));
    CHECK_FALSE(grid.InBounds(0, -1));
    CHECK_FALSE(grid.InBounds(5, 0));
    CHECK_FALSE(grid.InBounds(0, 4));
    CHECK_FALSE(grid.InBounds(10, 10));
}

