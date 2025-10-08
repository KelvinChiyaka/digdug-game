/**
 * @file GameConstants.cpp
 * @brief Definitions for global game constants.
 */

#include "GameConstants.h"

namespace GameConstants {
    const int Tile    = 32;
    const int Columns = 25;                    // 25 * 32 = 800 px
    const int Rows    = 18;                    // 18 * 32 = 576 px
    const int ScreenW = Columns * Tile;
    const int ScreenH = Rows * Tile;
    const int FPS     = 60;
}
