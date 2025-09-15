#include "GameConstants.h"
#include "raylib.h"

int main()
{
  InitWindow(GameConstants::ScreenW, GameConstants::ScreenH, "Dig Dug");
    SetTargetFPS(GameConstants::FPS);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Welcome to Dig Dug!", 190, 200, 20, LIGHTGRAY);
        EndDrawing();
    }


    CloseWindow();
    return 0;
}
