#include "Game.h"
#include "GameConstants.h"
#include "raylib-cpp.hpp"

int main() {
    InitWindow(GameConstants::ScreenW, GameConstants::ScreenH, "Dig Dug");
    SetTargetFPS(GameConstants::FPS);

    Game game;

    while (!WindowShouldClose()) {
    game.Update();
    game.Draw();

    }

    CloseWindow();
    return 0;
}
