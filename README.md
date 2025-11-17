# Dig Dug - Software Development II Course Project

A modern C++ recreation of the classic arcade game Dig Dug, built with Raylib and featuring intelligent enemy AI, physics-based rock mechanics, and bonus scoring systems.

## 📋 Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Building the Project](#building-the-project)
- [How to Play](#how-to-play)
- [Game Mechanics](#game-mechanics)
- [Project Structure](#project-structure)
- [Technical Details](#technical-details)
- [Testing](#testing)
- [Requirements](#requirements)

## 🎮 Overview

This project is a complete implementation of Dig Dug gameplay featuring:
- Grid-based underground tunneling mechanics
- Intelligent enemy pathfinding using BFS algorithms
- Physics-based falling rocks that crush entities
- Bonus fruit spawning system
- Lives, scoring, and persistent high scores

## ✨ Features

### Core Gameplay
- **Tile-by-tile movement** - Smooth, grid-aligned player movement with configurable repeat rates
- **Tunnel digging** - Carve paths through earth to navigate the underground
- **Enemy AI** - Monsters use breadth-first search to chase the player through tunnels
- **Harpoon weapon** - Fire projectiles to inflate and pop enemies
- **Falling rocks** - Physics-based rock system that warns before falling and crushes entities below

### Scoring System
- **Digging points** (+1) - Awarded for each new tile excavated
- **Monster elimination** (+100) - Points for inflating and popping enemies
- **Bonus fruit** (+250) - Collect periodically spawning fruit for extra points
- **High score persistence** - Best score saved to disk between sessions

### Visual Features
- Custom sprite textures for player, monsters, earth, rocks, and fruit
- Smooth inflation animation for monsters
- Rock shake warning before falling
- Lives indicator with player icon
- Score and high score display

## 🔨 Building the Project

### Prerequisites

- **CMake** 4.0.3 or higher
- **C++20** compatible compiler
  - Windows: MinGW 15.1.0+ or MSVC
  - Linux: GCC/Clang with C++20 support
  - macOS: Xcode with C++20 support
- **Git** (for dependency fetching)

### Build Instructions

```bash
# Clone the repository
git clone <repository-url>
cd elen3009-project

# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
cmake --build .

# Run the game (from build/release/bin/)
cd release/bin
./game

# Run tests
./tests
```

### Build Output

All executables and resources are placed in `build/release/`:
- `release/bin/game` - Main game executable
- `release/bin/tests` - Test suite executable
- `release/resources/` - Game assets (textures)
- `release/doxygen/` - Generated documentation

## 🎯 How to Play

### Controls

| Key | Action |
|-----|--------|
| **Arrow Keys** | Move Dig Dug (Up/Down/Left/Right) |
| **F** | Fire harpoon (hold to inflate enemies) |
| **Enter/Space** | Start game from splash screen |
| **R** | Restart after game over |

### Game Flow

1. **Start Screen** - Press Enter or Space to begin
2. **Gameplay** - Dig tunnels, avoid monsters, collect fruit
3. **Inflate Enemies** - Fire harpoon (F) at monsters, then hold F to inflate until they pop
4. **Avoid Rocks** - Don't dig under rocks or stand beneath falling ones
5. **Win Condition** - Eliminate all monsters on the level
6. **Lose Condition** - Lose all 3 lives (collide with monsters or get crushed by rocks)

## 🎲 Game Mechanics

### Digging System
- Player automatically digs tiles they move into
- Only previously dug tiles award digging points
- Monsters can only move through existing tunnels

### Enemy AI (ChaserMonster)
- Uses **Breadth-First Search (BFS)** pathfinding
- Replans path ~4 times per second or when player moves
- Follows shortest tunnel route to player position
- Cannot move through earth (only tunnels)
- Stops moving while being inflated

### Inflation System
- Fire harpoon at monster to begin inflation
- Hold **F** key to continue pumping
- Takes ~1.8 seconds to fully inflate and pop
- Releasing F key cancels inflation (monster returns to normal)
- Visual scale increase during inflation
- Rope connects player to inflating monster

### Rock Physics
Three states for rocks:

1. **Resting** - Supported by earth below, inactive
2. **Shaking** - Lost support, warns player for 0.5 seconds with visual shake
3. **Falling** - Drops through tunnel space at 12 tiles/second
4. **Smashed** - Hit earth or bottom, removed from game

Rocks crush:
- **Player** - Lose one life
- **Monsters** - Instant kill, awards +100 points

### Fruit System
- Spawns at center tile on random intervals (10-18 seconds)
- Visible for 6 seconds before despawning
- Awards +250 points when collected
- Next spawn scheduled automatically

## 📁 Project Structure

```
elen3009-project/
├── game-source-code/          # Game implementation
│   ├── main.cpp               # Entry point
│   ├── Game.{h,cpp}          # Main game controller
│   ├── DigDug.{h,cpp}        # Player character
│   ├── Monster.{h,cpp}       # Base monster class
│   ├── ChaserMonster.{h,cpp} # BFS pathfinding monster
│   ├── EarthGrid.{h,cpp}     # Tile map system
│   ├── Projectile.{h,cpp}    # Harpoon mechanics
│   ├── InputHandler.{h,cpp}  # Keyboard input
│   ├── Renderer.{h,cpp}      # Drawing/presentation layer
│   ├── Direction.{h,cpp}     # Movement directions
│   └── GameConstants.{h,cpp} # Configuration values
├── test-source-code/          # Test suite
│   └── tests.cpp             # Doctest unit tests
├── resources/                 # Game assets
│   ├── digdug.png            # Player sprite
│   ├── red-monster.png       # Enemy sprite
│   ├── earth.png             # Terrain texture
│   ├── rock.png              # Rock sprite
│   └── fruit.png             # Bonus fruit sprite
├── CMakeLists.txt            # Build configuration
├── .gitignore                # Git ignore rules
└── README.md                 # This file
```

## 🔧 Technical Details

### Architecture

**Separation of Concerns:**
- `Game` - Central controller, owns all game state
- `Renderer` - Pure presentation layer, no game logic
- `InputHandler` - Keyboard polling and movement logic
- `EarthGrid` - Tile map data structure
- `Monster` - Abstract base with shared AI tick logic
- `ChaserMonster` - Concrete implementation with BFS pathfinding

### Key Design Patterns

- **Template Method** - `Monster::Update()` calls virtual `PlanPath()`
- **Strategy Pattern** - Different monster types implement custom pathfinding
- **Read-only Interface** - Renderer accesses Game through const getters
- **RAII** - Texture loading/unloading in Game constructor/destructor

### Grid System
- Fixed 25×18 tile grid (800×576 pixels at 32px/tile)
- Row-major storage: `index = y * columns + x`
- Two cell types: `Earth` (solid) and `Tunnel` (walkable)

### Pathfinding Algorithm
```
BFS (Breadth-First Search)
├── Start from monster position
├── Explore tunnel tiles in all 4 directions
├── Track parent pointers
├── Stop when player tile reached
└── Reconstruct path by backtracking parents
```

### Dependencies (Auto-fetched)

- **Raylib 5.5** - Graphics/window/input library
- **Raylib-cpp 5.5.0** - C++ wrapper for Raylib
- **Doctest** - Unit testing framework (modified for Raylib compatibility)

## 🧪 Testing

The project includes comprehensive unit tests covering:

- Grid initialization and bounds checking
- Player movement and digging mechanics
- Monster AI pathfinding and inflation
- Projectile physics and collision
- Rock state transitions and crush detection
- Scoring system and high score persistence
- Input handling and direction changes

Run tests:
```bash
cd build/release/bin
./tests
```

Generate test reports with CTest:
```bash
cd build
ctest --output-on-failure
```

## 📦 Requirements

### Minimum System Requirements
- **OS:** Windows 10+, Linux (Ubuntu 20.04+), macOS 10.15+
- **RAM:** 256 MB
- **Disk Space:** 50 MB
- **Graphics:** OpenGL 3.3+ compatible GPU

### Development Requirements
- CMake 4.0.3+
- C++20 compiler
- Git (for dependency fetching)
- Doxygen (optional, for documentation generation)

## 📄 License

MIT License - See individual source files for details.

## 🎓 Academic Context

This project was developed as part of the Software Development II course (ELEN3009) and demonstrates:
- Object-oriented design principles
- Modern C++ features (C++20)
- Algorithm implementation (BFS pathfinding)
- Game loop architecture
- Testing practices with doctest
- Build automation with CMake
- API documentation with Doxygen

---

**Note:** This is an educational project and is not affiliated with the original Dig Dug arcade game.
