/**
 * @file ChaserMonster.h
 * @brief Defines the ChaserMonster class which implements pathfinding behaviour for enemy monsters.
 *
 * The ChaserMonster moves intelligently through tunnels by using
 * a breadth-first search (BFS) algorithm to plan its path toward
 * the player (DigDug). It inherits from the Monster base class.
 */

#ifndef CHASER_MONSTER_H
#define CHASER_MONSTER_H

#include "Monster.h"

/**
 * @class ChaserMonster
 * @brief Represents a monster that chases the player using BFS pathfinding.
 *
 * @details
 * The ChaserMonster overrides the pure virtual function PlanPath() from
 * the Monster base class. This function performs a breadth-first search
 * to determine an optimal path to reach the player's position through
 * tunnels in the EarthGrid.
 */

class ChaserMonster : public Monster {
public:

/**
* @brief Constructs a ChaserMonster at a specified grid position.
* @param x The x-coordinate (in tiles).
* @param y The y-coordinate (in tiles).
* @param tilesPerSecond The movement speed in tiles per second (default = 2.0f).
*/

    using Monster::Monster; // inherit constructors

protected:

 /**
* @brief Plans a path to the player's position.
* @param grid Reference to the EarthGrid used for collision and tunnel information.
* @param targetX The target x-coordinate of the player.
* @param targetY The target y-coordinate of the player.
*
* @details
* This function performs a breadth-first search (BFS) to find
* a valid route from the monster's current position to the
* target coordinates. The path is restricted to tunnel tiles.
*/

    void PlanPath(EarthGrid& grid, int targetX, int targetY) override;
};

#endif // CHASER_MONSTER_H
