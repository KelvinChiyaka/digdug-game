#ifndef RENDERER
#define RENDERER

#include "GameConstants.h"
#include <memory>

class Game;
struct Texture2D;

class Renderer {
public:
    Renderer() = default;
    void Draw(const Game& game) const;
    void DrawBullet(const Game& game) const;
    void DrawHUD(const Game& game) const;

private:
    void DrawBackground(const Game& game) const;
    void DrawTunnels(const Game& game) const;
    void DrawEntities(const Game& game) const;
    void DrawRocks(const Game& game) const;
};

#endif /* RENDERER */
