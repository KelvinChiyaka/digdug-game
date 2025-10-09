/**
 * @file Renderer.h
 * @brief Declares the Renderer (presentation layer) for drawing all game elements.
 */

#ifndef RENDERER
#define RENDERER

#include "GameConstants.h"
#include "raylib-cpp.hpp"

class Game;
class EarthGrid;
class Monster;
class DigDug;

/**
 * @class Renderer
 * @brief Pure drawing: reads state from Game getters and issues Raylib calls.
 *
 * @details
 * No game logic lives here; the Renderer only renders the current state.
 */

/**
 * @class Renderer
 * @brief Responsible for rendering all game elements using Raylib.
 *
 * This class handles drawing the splash screen, world, player, monsters, bullets, lives, score, fruit, rocks, and game over overlay.
 * It reads the game state via getters and issues Raylib calls to present the current state.
 */
class Renderer {
public:
    Renderer() = default;

    /**
     * @brief Frame entry: draws the current screen (splash/world/game-over).
     * @param game Read-only access to game state via getters.
     */

    void Draw(const Game& game) const noexcept;

private:
    void DrawSplash(const Game& game)   const noexcept;
    void DrawWorld(const Game& game)    const noexcept;
    void DrawGrid(const Game& game)     const noexcept;
    void DrawPlayer(const Game& game)   const noexcept;
    void DrawMonsters(const Game& game) const noexcept;
    void DrawBullet(const Game& game)   const noexcept;
    void DrawLives(const Game& game)    const noexcept;
    void DrawScore(const Game& game)    const noexcept;
    void DrawFruit(const Game& game)    const noexcept; 
    void DrawRocks(const Game& game) const noexcept;
    void DrawGameOver(const Game& game) const noexcept; 
};

#endif /* RENDERER */
