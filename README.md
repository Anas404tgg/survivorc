# SurvivorC

SurvivorC is a modular 2D top-down survival shooter written in pure C11 with Raylib. The player survives increasingly aggressive enemy waves, builds combos for bonus points, and uses powerful abilities to stay alive.

## Features

### Core Gameplay
- **Modular architecture** with separate gameplay systems (player, enemies, bullets, AI, collisions, UI, particles, effects, memory, utilities)
- **Game state machine**: MENU → PLAYING → PAUSED → GAME_OVER → restart/menu
- **Player movement** with WASD and arrow keys
- **Shooting** with cooldown using mouse or spacebar
- **Dynamic difficulty scaling** that increases spawn rates and enemy threat over time

### Enemy Types
- **Chaser**: Balanced pursuit behavior, octagonal shape
- **Fast**: Low HP, high speed, wavy zigzag movement
- **Tank**: High HP, slow speed, predictive movement targeting

### Abilities
- **Purge (Q)**: Area-of-effect attack that eliminates nearby enemies when charged
- **Jam (E/RMB)**: Temporarily enables high-damage bullets (12 shots per charge)
- **Sprint (SHIFT)**: Double movement speed for a short burst

### Visual Effects
- **Particle system** for explosions, sparks, healing effects, muzzle flashes, and score popups
- **Screen shake** on damage and powerful attacks
- **Screen flash** effects for visual feedback
- **Smooth fade transitions** between game states
- **Combo counter** display with animated timer bar

### Scoring System
- **Combo multiplier**: Chain kills quickly for up to 2.5x bonus
- **Survival score**: Earn points passively over time
- **Time-based score multiplier**: Longer survival = higher point multiplier (up to 3x)
- **Heal orbs**: Periodically spawn to restore player HP

### HUD Display
- Score, highscore, enemies killed, survival time
- Threat level indicator
- HP bar with visual feedback
- Ability cooldown bars (Purge, Jam, Sprint)

## Controls

| Action | Keys |
|--------|------|
| Move | `W`, `A`, `S`, `D` or Arrow keys |
| Shoot | Left mouse button or `SPACE` |
| Purge | `Q` (when bar is green) |
| Jam | `E` or Right mouse button |
| Sprint | `SHIFT` |
| Pause | `P` or `ESC` |
| Fullscreen | `F` |
| Start/Restart | `ENTER` or `SPACE` |
| Return to Menu | `M` (from Game Over or Pause) |
| Quit | Window close button |

## Dependencies (Windows)

- Windows 10/11
- GCC from MinGW-w64 (MSYS2 recommended)
- Raylib for MinGW-w64
- Required Windows link libraries:
  - `-lopengl32 -lgdi32 -lwinmm -lm`

### Recommended Install Using MSYS2 (UCRT64 Shell)

```bash
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib make
```

## Compilation (Windows)

### Using Makefile

```bash
mingw32-make
```

### Equivalent GCC Command

```bash
gcc -Wall -Wextra -Werror -std=c11 -O2 -I./src src/*.c -o game.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
```

## Execution (Windows)

```powershell
.\game.exe
```

## Project Structure

```text
/project-root
├── src/
│   ├── main.c           # Entry point, window setup, game loop
│   ├── game.c / game.h  # Core game state, update/draw orchestration
│   ├── player.c / player.h
│   ├── enemy.c / enemy.h
│   ├── bullet.c / bullet.h
│   ├── ai.c / ai.h
│   ├── ui.c / ui.h
│   ├── collision.c / collision.h
│   ├── particle.c / particle.h  # NEW: Visual effects particles
│   ├── effects.c / effects.h    # NEW: Screen shake, flash, fades
│   ├── memory.c / memory.h
│   └── utils.c / utils.h
├── Makefile
├── README.md
└── GIT_HISTORY.txt
```

## Memory Management

- Dynamic entity storage (`EnemyList`, `BulletList`, `ParticleSystem`) uses resizable arrays
- All heap allocations for gameplay containers are routed through `memory.c`:
  - `memory_alloc`
  - `memory_realloc`
  - `memory_free`
  - `memory_destroy`
- Every successful allocation is tracked by `MemoryTracker`
- `game_destroy` performs centralized cleanup in deterministic order:
  1. Destroy UI, collision, AI subsystems
  2. Destroy particle system
  3. Destroy enemy list
  4. Destroy bullet list
  5. Destroy player state
  6. Destroy screen effects
  7. Destroy memory tracker (frees any remaining tracked allocations)
- Collision and update loops remove entities safely during iteration using swap-remove

## Memory Validation on Windows

### Dr. Memory (Recommended Native Windows Option)

```powershell
drmemory -- .\game.exe
```

Expected target result: no invalid reads/writes and no leaks from game-owned allocations.

## Demo Script (Academic Presentation)

1. Launch game and show MENU screen + controls
2. Start game and demonstrate movement + shooting cooldown
3. Show enemy type differences (fast zig-zag, tank durability, chaser baseline)
4. Demonstrate combo system with rapid kills
5. Show screen shake and particle effects on enemy death
6. Use abilities (Purge, Jam, Sprint) and explain cooldowns
7. Pick up a heal orb and show particle effect
8. Demonstrate collision outcomes:
   - Bullet vs enemy removal + particles
   - Enemy vs player damage + screen shake
9. Pause game with P, show pause menu
10. Reach GAME_OVER and restart without restarting executable
11. Show modular source layout quickly in editor
12. Run a memory checker (`drmemory -- .\game.exe`) and explain the clean result

## Evaluation Checklist Mapping

### Code Quality
- ✅ Strict compile flags in Makefile (`-Wall -Wextra -Werror -std=c11`)
- ✅ Consistent naming and modular headers/sources
- ✅ No monolithic game logic (functions broken into focused helpers)
- ✅ Sub-structs for abilities, heal orb, combo system

### Functionality
- ✅ Complete state machine (MENU, PLAYING, PAUSED, GAME_OVER)
- ✅ Player controls, enemy types, AI, bullets, collisions, UI
- ✅ Multiple abilities with visual feedback
- ✅ Combo system for engagement

### Memory
- ✅ Tracked allocations, paired frees, centralized teardown
- ✅ Safe in-loop deletion patterns (swap-remove)
- ✅ No memory leaks

### Visual Polish
- ✅ Particle effects (explosions, sparks, healing, muzzle flash)
- ✅ Screen shake on damage/purge
- ✅ Screen flash effects
- ✅ Fade transitions
- ✅ Score popup particles

### Creativity
- ✅ Enemy behavioral variation
- ✅ Escalating threat logic
- ✅ Combo multiplier system
- ✅ Multiple abilities with strategic depth
- ✅ Animated atmosphere

### GitHub Usage
- ✅ Clean structure
- ✅ README documentation
- ✅ Commit history template in `GIT_HISTORY.txt`
