# Shadow Heist

Top-down **stealth roguelike** built in C++17 / DirectX 11 on top of the **[LightFeather Engine](https://github.com/LightFeatherGame/lightfeather-engine)** (the engine/library from [LightFeatherGame](https://github.com/LightFeatherGame)).

Sneak through procedurally generated vault floors, steal gold, avoid guards, and reach the exit. Guards patrol, have vision cones, and react to what they see — hide in shadows, move carefully, and don't get caught.

## Gameplay

- **Procedural floors**: each run generates a new layout (rooms + corridors, shadow patches, loot, exit).
- **Stealth**: guards have vision cones and three states (patrol / suspicious / alert). Shadow tiles and sneaking reduce visibility.
- **Risk/reward**: grab gold and medkits, then reach the exit to descend. Clear all floors to escape with the loot.
- **Permadeath**: lose all HP and the run is over. High score is saved.
- **Difficulty presets**: Easy / Normal / Hard (guard count, speed, vision, HP).

## Controls

| Action | Keyboard / Mouse | Gamepad |
|---|---|---|
| Move | `W A S D` / Arrow keys | Left stick / D-pad |
| Sneak (slower, harder to spot) | `Shift` | `X` / `LB` |
| Interact / Descend | `E` / `Enter` | `A` |
| Pause / Back | `Esc` | `B` / `Start` |

Bindings can be remapped in **Controls**. Settings (difficulty, minimap, vision cones, vsync, low latency, vibration) are saved to `shadow_heist.cfg`.

## Built with LightFeather

This project uses the LightFeather libraries directly:

- `lightfeather-engine` — window, game loop, `IGame` interface, frame pacing.
- `lightfeather-renderer` — DirectX 11 2D rendering.
- `lightfeather-input` — keyboard/mouse/gamepad, action bindings, contexts.
- `lightfeather-ui` — immediate-mode UI (menus, settings, controls).
- `lightfeather-data` — config/save store (`.cfg` / `.dat` / `.json`).
- `lightfeather-math` — vectors, clamp, RNG helpers.

## Build (Windows)

Requirements: `clang++` (LLVM) on PATH, Windows SDK / D3D11 libraries (the script also picks up MSYS2 MinGW if present).

```bat
run.bat
```

Or with CMake:

```bat
cmake -S . -B build-cmake -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build-cmake
```

## Project structure

- `include/game_config.h` — balance, layout, colors, strings, config keys.
- `include/stealth_game.h` — game state and declarations.
- `src/main.cpp` — WinMain entry point.
- `src/stealth_game.cpp` — lifecycle/frame orchestration.
- `src/game_config.cpp` — config load/save, bindings, settings.
- `src/game_simulation.cpp` — map generation, player, guards, stealth logic.
- `src/game_render.cpp` — world/map/entity rendering, fog of war, minimap.
- `src/game_ui.cpp` — HUD and screens.
- `deps/lightfeather-engine` — LightFeather engine + library submodules.
