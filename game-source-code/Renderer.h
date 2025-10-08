#ifndef RENDERER
#define RENDERER

#include "GameConstants.h"
#include "raylib-cpp.hpp"

class Game;
class EarthGrid;
class Monster;
class DigDug;

class Renderer {
public:
    Renderer() = default;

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
