#include "Renderer.h"
#include "Game.h"          
#include "EarthGrid.h"
#include "Monster.h"
#include "raylib-cpp.hpp"  

void Renderer::DrawSplash(const Game& game) const {
    DrawText("DIG DUG - Final Submission", 40, 60, 38, RAYWHITE);
    DrawText("Press ENTER/SPACE to start", 60, 240, 20, RAYWHITE);
    DrawText("Move: Arrows   Fire: F   Restart: R", 60, 270, 20, RAYWHITE);
    DrawText("Press and hold F to inflate monsters", 60, 300, 20, RAYWHITE);
    DrawText("Rocks can crush both Dig Dug and monsters", 60, 330, 20, RAYWHITE);
}