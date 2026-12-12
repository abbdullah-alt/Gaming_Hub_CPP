# Gaming Hub (C++ & raylib)

A desktop arcade hub featuring **6 classic mini-games** built in C++ with [raylib](https://www.raylib.com/).

> This was my **first C++ project**, created to practice core programming fundamentals—loops, functions, arrays, structs, state management, and 2D game loops—by bringing multiple games together into one application.

## Features

- **6 playable games** accessible from a unified main menu
- **In-session Stats screen** tracking last score, high score, and play count for each game
- **Pause & Game Over overlays** (`ESC` or the top-right **Pause** / **Restart** / **Menu** buttons)
- **Sound effects** loaded from `resources/` (start, game over, score, win, wrong, click, pause, and per-game SFX) with a **Sound ON/OFF** toggle (`M` or bottom-left button on the Main Menu)

## Screenshots

### Main Menu

![Main Menu](screenshots/menu.png)

### Gameplay

| Snake | Tetris |
| :---: | :---: |
| ![Snake](screenshots/snake.png) | ![Tetris](screenshots/tetris.png) |

| Flappy | 2048 |
| :---: | :---: |
| ![Flappy](screenshots/flappy.png) | ![2048](screenshots/2048.png) |

## Games & Controls

| Game | Description | Controls |
| --- | --- | --- |
| **Snake** | Eat food to grow longer without hitting walls or yourself | `W A S D` or `Arrow Keys` |
| **Pong** | Two-player local paddle match; first to 10 points wins | Left: `W / S` \| Right: `Up / Down` |
| **Tetris** | Stack and clear lines with wall-kick rotation | Move: `A / D` or `Left / Right`, Rotate: `W / Up`, Soft Drop: `S / Down`, Hard Drop: `Space` |
| **Flappy** | Fly through gaps between pipes without hitting the ground or pipes | `Space`, `W`, or `Up` |
| **Hangman** | Guess the hidden word letter by letter (6 wrong guesses = Game Over) | `A–Z` keys |
| **2048** | Slide and merge matching tiles on a 4x4 grid | `W A S D` or `Arrow Keys` |

## Project Structure

```text
.
├── Makefile               # Build configuration for Windows (MinGW/w64devkit) & Linux/macOS
├── main.code-workspace    # VS Code workspace configuration
├── resources/             # Sound effects (MP3 & WAV)
├── screenshots/           # Program screenshots
└── src/
    └── main.cpp           # Application entry point, menu, stats, and all 6 games
```

## Build & Run

### Windows (raylib + w64devkit)

1. Install **raylib 5.0** to `C:\raylib` (includes `w64devkit` and `raylib` sources).
2. From the repository root, build with `mingw32-make`:
   ```powershell
   C:\raylib\w64devkit\bin\mingw32-make.exe
   ```
3. Run the generated executable from the repository root (so `resources/` is found):
   ```powershell
   .\gaming_hub.exe
   ```

### Linux / macOS

1. Ensure `raylib` and a C++14 compiler (`g++` or `clang++`) are installed.
2. Build and run from the repository root:
   ```bash
   make
   ./gaming_hub
   ```
