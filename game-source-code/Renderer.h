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
    void Draw(const Game& game) const;

private:
    void DrawSplash(const Game& game) const;
    void DrawWorld(const Game& game) const;
    void DrawGrid(const Game& game) const;
    void DrawPlayer(const Game& game) const;
    void DrawMonsters(const Game& game) const;
    void DrawBullet(const Game& game) const;
    void DrawLives(const Game& game) const;
    void DrawScore(const Game& game) const;
    void DrawFruit(const Game& game) const;
    void DrawGameOver(const Game& game) const;
    void DrawRocks(const Game& game) const;
};

#endif /* RENDERER */
