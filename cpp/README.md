# Veggie Quest — Native C++ Edition

This folder contains a native C++17 implementation of the core game. It is kept alongside the original Python/Pygame edition, so the existing Python game and its assets remain unchanged.

## Implemented in C++

- Object-oriented `Player`, `Enemy`, `Level`, and `SaveSystem` classes
- 20-level campaign split into Snackland Meadows (1–10) and Greenwild Frontier (11–20)
- Procedural platform, enemy, and coin placement with level-based difficulty scaling
- Player movement, gravity, jumping, platform collision, attack hitboxes, health, and respawning
- Enemy patrol and defeat logic
- Coin collection, checkpoint activation, finish-line progression, and 1–3 star scoring
- Persistent unlocks and best star ratings in `save_data_cpp/progress.dat`
- SFML graphical frontend reusing the existing fighter/gangster spritesheets and world backgrounds
- CMake build and headless core tests

The C++ edition is a native reimplementation of the central platformer loop. It does not yet port every Python menu/system (for example, account registration, achievements, dialogue, sound settings, and the original specialized boss encounters).

## Requirements

- CMake 3.16 or newer
- A C++17 compiler
- SFML 2.x (2.5 or newer; SFML 3 uses a different API) for the graphical game

### Windows

Install **SFML 2.x** (the code targets the SFML 2 API; SFML 3 is not API-compatible). The official SFML 2.6.2 packages are available at [sfml-dev.org](https://www.sfml-dev.org/download/sfml/2.6.2/). Choose the package that matches your compiler and architecture, then configure CMake with the SFML package location if it is not already on `CMAKE_PREFIX_PATH`:

```powershell
cmake -S cpp -B cpp/build -DCMAKE_PREFIX_PATH="C:/path/to/SFML-2.6.2"
cmake --build cpp/build --config Release
```

Run the built `veggiequest_cpp.exe` from the repository root so the existing `assets/` folder can be found. CMake also embeds the asset directory into the executable as a fallback.

### Linux (Ubuntu/Debian)

```bash
sudo apt install build-essential cmake libsfml-dev
cmake -S cpp -B cpp/build
cmake --build cpp/build -j
./cpp/build/veggiequest_cpp
```

### Build and run the core tests without SFML

The gameplay library and tests have no graphics dependency:

```bash
cmake -S cpp -B cpp/build -DVEGGIEQUEST_BUILD_GRAPHICS=OFF
cmake --build cpp/build -j
ctest --test-dir cpp/build --output-on-failure
```

## Controls

| Action | Key |
|---|---|
| Move | A/D or Left/Right |
| Jump | Space, W, or Up |
| Attack | J/K or left/right mouse button |
| Pause / resume | Esc / Enter |
| Fullscreen | F11 |
| Retry after failure | R or Enter |
| Return to level select | Esc or Q |

C++ progress is stored separately from Python progress in `save_data_cpp/`, so neither edition overwrites the other's save files.
