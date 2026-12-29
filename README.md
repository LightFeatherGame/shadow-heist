# Shadow Heist

Top-down **stealth roguelike** built in C++17 / DirectX 11 on top of the **[LightFeather Engine](https://github.com/LightFeatherGame/lightfeather-engine)** (the engine/library from [LightFeatherGame](https://github.com/LightFeatherGame)).

Sneak through eight procedurally generated floors across five biomes, steal gold, avoid guards, and reach an exit. Guards patrol, see, hear and smell; suspicion builds gradually before a chase starts, and the alarm brings reinforcements.

## Gameplay

- **Suspicion, not binary sight**: guards fill a suspicion meter when they notice you - yellow (noticed) -> orange (searching) -> red (chase). Break line of sight while they are still noticing you and they calm down; once they are chasing they run to your **last known position** and search it before giving up.
- **Noise and tools**: crouch-sneak (quiet), run (loud) or **throw a stone** (3 per floor) to lure guards to a clatter. Guards hear with a radius; dogs hear twice as far. Throw decoys never raise the alarm on their own.
- **Guard uniform (disguise)**: pick up a spare uniform from a locker (`E`), then wear it with `R` / `RB`. For 12 seconds guards and captains stop recognizing you at range - their vision cones visually shrink to a 1.5-tile close-range ring - but dogs, cameras and the Warden are never fooled. Only one uniform can be carried and it is single-use. Running, throwing a stone, taking damage or entering a Restricted room tears it off after a short 0.4 s grace window; the timer ticks audibly in its last 3 seconds. Being recognized up close while disguised blows the uniform: the alarm lasts 10 s instead of 18 s and adds 2 alarm strikes instead of 1.
- **Room zones**: every floor is split into Public, Patrol (blue tint) and Restricted (red tint) rooms; the spawn room and a full route to an exit are always Public. A guard uniform only works in Public and Patrol rooms - in Restricted rooms it fails, and guards notice you faster while you still wear it.
- **Cover and line-of-sight highlight**: visible tiles covered by a guard's sight are tinted red; shadow tiles (cover) are tinted green; seeing guards draw a line of sight to you; your current noise radius is shown while moving.
- **Exits, keys and alarms**: each floor has multiple exits (except the final vault). On some floors the exits are locked and a **Captain** (or the **Warden**) carries the key - sneak up behind them and pickpocket it. If any guard raises the alarm, a timer starts and reinforcements arrive when it expires; every 2 alarm strikes adds an extra guard to the next floor.
- **Objectives**: Escape, Steal Relic (grab the relic before leaving), Ghost Run (no alarm on that floor for the bonus), Rescue (free the prisoner, then escape).
- **Biomes (8 floors)**: The Manor (1-2), The Cellars (3-4, dark, locked exits), The Kennels (5-6, fast dogs that smell through walls), The Gallery (7, sweeping cameras, often Ghost Run) and The Vault (8, final floor with the Warden boss, the relic, a locked exit and a single way out).
- **Run mutators**: every run rolls 2 random mutators (Sharp Ears, Greed, Iron Nerves, Hunters, Crowded, Quiet) that change guards, loot or your HP.
- **Meta-progression**: gold banked at the end of a run (1/3 of your haul, win or lose) buys permanent gadgets in the **Armory** - Stone Pouch (+2 stones), Silent Boots (half sneak noise), Golden Touch (+25% loot gold) and Iron Vest (+1 max HP). Buy, equip and unequip with banked gold.
- **Roguelike structure**: procedural rooms/corridors, shadow patches tuned per biome, loot, medkits, permadeath, saved high score/best floor/meta progress.
- **Difficulty presets**: Easy / Normal / Hard (guard count, speed, vision, HP, how quickly suspicion builds).
- **Dynamic music**: the `Stealth` track loops during the heist; when guards get suspicious, search or raise the alarm, the `ALERT` track fades in smoothly and fades back out once they calm down. Music can be toggled and its volume adjusted in Settings.

## Controls

| Action | Keyboard / Mouse | Gamepad |
|---|---|---|
| Move | `W A S D` / Arrow keys | Left stick / D-pad |
| Sneak (slower, quieter, harder to spot) | `Shift` | `X` / `LB` |
| Interact (exit / pickpocket / rescue / take uniform) | `E` / `Enter` | `A` |
| Throw stone (noise lure) | `Q` / Right mouse button | `Y` |
| Wear / activate guard uniform | `R` | `RB` |
| Pause / Back | `Esc` | `B` / `Start` |

Bindings can be remapped in **Controls**. Settings (difficulty, minimap, vision cones, music, volume, vsync, low latency, vibration) are saved to `shadow_heist.cfg` along with profile stats and Armory progress.

## Built with LightFeather

This project uses the LightFeather libraries directly:

- `lightfeather-engine` - window, game loop, `IGame` interface, frame pacing.
- `lightfeather-renderer` - DirectX 11 2D rendering.
- `lightfeather-input` - keyboard/mouse/gamepad, action bindings, contexts.
- `lightfeather-ui` - immediate-mode UI (menus, settings, controls, armory).
- `lightfeather-data` - config/save store (`.cfg` / `.dat` / `.json`).
- `lightfeather-math` - vectors, clamp, RNG helpers.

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

- `include/game_config.h` - balance, biomes, mutators, gadgets, layout, colors, strings, config keys.
- `include/stealth_game.h` - game state and declarations.
- `include/audio.h`, `src/audio.cpp` - MCI audio playback and the Stealth/ALERT crossfade.
- `src/main.cpp` - WinMain entry point.
- `src/stealth_game.cpp` - lifecycle/frame orchestration.
- `src/game_config.cpp` - config load/save, meta-progression, bindings, settings.
- `src/game_simulation.cpp` - map/biome generation, player, noise, guard AI (suspicion, search, BFS pathing), alarm and objectives.
- `src/game_render.cpp` - world/map/entity rendering, cover/LOS highlights, fog of war, minimap, floor banner.
- `src/game_ui.cpp` - HUD, objective panel, menus, settings, controls, armory, pause and end screens.
- `assets/stealth.mp3`, `assets/alert.mp3` - music tracks; `assets/tick.wav` - disguise timer tick.
- `deps/lightfeather-engine` - LightFeather engine + library submodules.
