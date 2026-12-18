# Pixel Quest

A 2D pixel-art platformer built in C++ with [raylib](https://www.raylib.com/).

## Features

- **Responsive Platforming**: Double jump, coyote time, jump buffering, and squash-and-stretch animations.
- **Level Elements**: Static and moving platforms, bobbing coins, patrolling enemies (stompable from above), ground spikes, and a goal flag.
- **Visuals & Effects**: Parallax hills and drifting clouds, particle bursts, floating combat/score text, screen shake, and pixel-art sprites generated in code.
- **Game States**: Title screen, HUD (pixel hearts, coins, stomps, timer), Win screen, Game Over screen, and instant restart.

## Controls

| Action | Keys |
| :--- | :--- |
| Move Left / Right | `A` / `D` or `Left` / `Right` Arrow |
| Jump / Double Jump | `Space`, `W`, or `Up` Arrow |
| Start Game | `Space` or `Enter` |
| Restart (Win / Game Over) | `R` or `Enter` |
| Quit | `Esc` |

## Build & Run (Windows / MSYS2)

Compile with `g++`:

```powershell
g++ main.cpp -o pixelQuest.exe -Wall -Wextra -lraylib -lopengl32 -lgdi32 -lwinmm
```

Run the game:

```powershell
.\pixelQuest.exe
```

Or double-click `pixelQuest.exe` in File Explorer.
