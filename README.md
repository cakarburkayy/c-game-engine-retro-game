# Vis Soldat

**SENG479 Final Project** - A fast-paced first-person roguelike dungeon crawler developed with Raylib and C++.

## Game Overview

Vis Soldat is a fast-paced first-person dungeon crawler where a betrayed man fights through hell to escape. The game combines aggressive FPS combat with hack & slash mechanics and full roguelike permadeath.

### Key Features

- First-person, high-speed combat inspired by classic FPS design
- Combination of melee hack & slash and ranged gunplay
- Three playable classes with distinct playstyles (Berserker, Hunter, Tank)
- Procedurally generated dungeon rooms
- Locked room combat requiring full enemy clearance
- Three stages with unique boss encounters
- Full roguelike permadeath system
- Speedrun-oriented end of run statistics

## Requirements

- **C++ Compiler**: g++ (MinGW) 6.3.0 or compatible
- **CMake**: Version 3.15 or higher
- **Raylib**: Version 5.5
- **Operating System**: Windows (tested on Windows 10)

## Building the Project

### Prerequisites

1. Download and extract Raylib 5.5 to the project root directory:
   ```
   project-root/
   ├── raylib/          (Raylib source code)
   ├── src/
   ├── include/
   └── CMakeLists.txt
   ```

2. Ensure CMake and a C++ compiler are installed and in your PATH.

### Build Instructions

#### Quick Build (Windows)

**Option 1: With CMake (Recommended)**
- Double-click `build.bat` or run it from command prompt.
- Requires CMake 3.15+ to be installed and in PATH.

**Option 2: Without CMake (Direct g++ build)**
- Double-click `build_no_cmake.bat` or run it from command prompt.
- Only requires g++ (MinGW) compiler, no CMake needed.
- Automatically finds and compiles all Raylib source files.

#### Quick Build (Linux/Mac)
Run `chmod +x build.sh && ./build.sh`

#### Manual Build

1. **Prerequisites:**
   - Download Raylib 5.5 from https://github.com/raysan5/raylib/releases
   - Extract it to the project root as `raylib/` folder
   - Ensure CMake 3.15+ is installed

2. Create a build directory:
   ```bash
   mkdir build
   cd build
   ```

3. Generate build files with CMake:
   ```bash
   cmake .. -DCMAKE_BUILD_TYPE=Release
   ```
   Or for Debug:
   ```bash
   cmake .. -DCMAKE_BUILD_TYPE=Debug
   ```

4. Build the project:
   ```bash
   cmake --build . --config Release
   ```

5. The executable will be in `build/bin/VisSoldat.exe` (Windows) or `build/bin/VisSoldat` (Linux/Mac).

#### Important Notes
- **Raylib 5.5 must be in the project root as `raylib/` folder**
- If CMake is not found, add it to your PATH or use full path to cmake.exe
- For MinGW, ensure g++ compiler is in PATH

## Project Structure

```
Burkay-CAKAR-ROGUELIKE-DUNGEON-CRAWLER/
├── src/                    # Source files (.cpp)
├── include/                # Header files (.h)
├── assets/                 # Game assets
│   ├── models/            # 3D models (OBJ format)
│   ├── textures/          # Textures (PNG format)
│   ├── sounds/            # Sound effects
│   └── music/             # Background music
├── CMakeLists.txt         # CMake build configuration
├── GDD.md                 # Game Design Document
└── README.md              # This file
```

## Controls

### Movement
- **W/A/S/D** - Move forward/left/backward/right
- **Space** - Jump
- **Shift** - Dash/Dodge (cooldown-based)

### Combat
- **Left Mouse Button** - Primary attack (melee or ranged)
- **Right Mouse Button** - Secondary attack/aimed attack
- **R** - Reload (for ranged weapons)

### Weapon Management
- **1/2/3** - Switch between weapons (Close/Mid/Long range)

### Abilities
- **Q** - Class-specific ability (cooldown: 8s)
- **E** - Class-specific ability (cooldown: 15s)
- **TAB** - Open skill menu

### Other
- **ESC** - Pause game / Open menu

### Debug Controls (Debug mode only)
- **F1** - Toggle God Mode
- **F2** - Toggle Noclip
- **F3** - Give all weapons
- **F5** - Reload assets

## Gameplay

1. Choose a class at the start of a run
2. Enter a procedurally generated dungeon stage
3. Clear combat rooms to unlock progression
4. Defeat enemies and collect items and ammo
5. Fight the stage boss and obtain a key fragment
6. Upgrade skills and abilities
7. Advance to the next stage or die and restart

## Classes

### Berserker (Balanced)
- Balanced health and damage
- Effective in both melee and ranged combat
- Designed for aggressive and flexible playstyles
- **Q Ability**: Blood Rage - 5s damage boost (+50% damage, +20% damage taken)
- **E Ability**: Ground Slam - Area damage and knockback

### Hunter (Ranged Specialist)
- High effectiveness at long range combat
- Faster movement and dodge abilities
- Lower health but high damage output from distance
- **Q Ability**: Deadly Focus - Next shot deals 300% critical damage with piercing
- **E Ability**: Frost Trap - Freezes enemies for 3 seconds

### Tank (Defensive)
- Very high health and armor
- Slower movement speed
- Strong close range combat and damage resistance
- **Q Ability**: Iron Will - 4s damage reduction (75%)
- **E Ability**: War Cry - Stuns and taunts nearby enemies

## Development Status

**Version**: 0.1.0 (Alpha Build)

This is an active development project. Core systems are being implemented:
- ✅ Project structure and build system
- ✅ Player system (movement, classes, abilities)
- ✅ Combat system (melee, ranged, weapons)
- ✅ Enemy system (AI, pathfinding, spawn)
- 🚧 Dungeon generation (procedural rooms, corridors)
- 🚧 Boss system and boss battles
- 🚧 Skill system and upgrade mechanics
- 🚧 UI system (HUD, menus, minimap)
- 🚧 Audio system and effects
- 🚧 Save/Load system and settings
- 🚧 Particle system and visual effects

## License

This project is developed for academic purposes as part of SENG479 course requirements.

## Credits

**Developers:**
- Burkay ÇAKAR

**Tools & Technologies:**
- Raylib 5.5 (Graphics & Game Library)
- CMake (Build System)
- C++17 (Programming Language)
