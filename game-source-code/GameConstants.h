/**
 * @file GameConstants.h
 * @brief Declarations for global game constants (screen size, tile size, FPS).
 */

#ifndef GAMECONSTANTS
#define GAMECONSTANTS

/**
 * @namespace GameConstants
 * @brief Compile-time constants for grid and screen configuration.
 */

namespace GameConstants {
    /** @brief Tile size in pixels. */
    extern const int Tile;
    /** @brief Number of columns (tiles) in the grid. */
    extern const int Columns;
    /** @brief Number of rows (tiles) in the grid. */
    extern const int Rows;
    /** @brief Screen width in pixels (Columns * Tile). */
    extern const int ScreenW;
    /** @brief Screen height in pixels (Rows * Tile). */
    extern const int ScreenH;
    /** @brief Target frames per second. */
    extern const int FPS;
}

#endif /* GAMECONSTANTS */
