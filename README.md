# 2D Platformer

A 2D side-scrolling action platformer written in modern **C++20**, structured around a strict architectural boundary that completely decouples game logic from the **SDL3** platform, rendering, and audio APIs.

---

## Main Objectives

1. **Complete Backend Decoupling (Enforced at Build Time)**
   - Core gameplay, physics, collision detection, animation state, and map loading have **zero** dependencies on SDL3, `SDL3_image`, or `SDL3_mixer`.
   - Isolation is enforced by CMake: `game_core` builds as a standalone static library linking only `glm`, without SDL include paths or asset directory macros.
2. **Clean Modern C++20 Design**
   - Uses policy-based entities (`Entity<Physics, Behaviour>`, constrained by C++20 concepts) stored in per-type containers, with compile-time double dispatch for collisions through `CollisionPolicy<A, B>` specialisations.
   - Uses strict RAII wrappers (`std::unique_ptr` with custom deleters and init/quit guards) for exception-safe initialization and deterministic shutdown order.
3. **Swappable & Testable Subsystems**
   - Game logic communicates exclusively through abstract interfaces (`IPlatform`, `IRenderer`, `IAudio`), making it straightforward to add another backend or plug in a headless mock for automated tests.
4. **Solid 2D Platformer Foundation**
   - Multi-layer tilemaps (background, collision, characters, foreground), multi-layer parallax scrolling, sprite-sheet animations, object-pooled projectiles, enemy AI with hit-flash/death states, audio playback, and a live debug overlay.

---

## Architecture

### Dependency Flow

```mermaid
flowchart TD
    Main["src/main.cpp (Composition Root)"]
    subgraph Core["game_core (Static Library — No SDL)"]
        Game["Game::Game"]
        Map["Game::Map"]
        State["GameState / Entities (policies) / AnimationLibrary"]
        Ifaces["Interfaces: IPlatform, IRenderer, IAudio"]
        Math["Pure Math & Types: RectF, Color, Event, Asset IDs"]
    end
    subgraph SDLBackend["Backend::SDL (Executable Target)"]
        SDLPlat["SDLPlatform"]
        SDLRend["SDLRenderer"]
        SDLAud["SDLAudio"]
        SDLLibs["SDL3 / SDL3_image / SDL3_mixer"]
    end

    Main --> Game
    Main --> SDLPlat
    Game --> Map
    Game --> State
    Game --> Ifaces
    Game --> Math
    SDLPlat -. implements .-> Ifaces
    SDLRend -. implements .-> Ifaces
    SDLAud -. implements .-> Ifaces
    SDLPlat --> SDLRend
    SDLPlat --> SDLAud
    SDLPlat --> SDLLibs
    SDLRend --> SDLLibs
    SDLAud --> SDLLibs
```

### Key Architectural Decisions

- **Dependency Inversion & Composition Root:** [src/main.cpp](src/main.cpp) is the only file that knows about both `Game::Game` and `Backend::SDL::SDLPlatform`. It constructs the SDL platform and injects it as `Game::IPlatform&` into `Game`.
- **Subsystem Facade (`IPlatform`, `IRenderer`, `IAudio`):** Defined in [include/core/platform.h](include/core/platform.h). Assets are referenced exclusively via strongly-typed enum IDs (`TextureId`, `SoundId`, `MusicId`) rather than raw `SDL_Texture*` or `MIX_Audio*` pointers.
- **Stateless Renderer & One-Way Data Flow:** The renderer knows nothing about entities or `GameState`. It accepts plain draw descriptors (`SpriteDrawParams` with `src`/`dst` rects, horizontal flip, and optional `ColorMod` tint). All simulation state—including animation stepping, hit-flash timers, and parallax scrolling—is updated inside `Game::iterate()` (through `Entity::update()` and its behaviour/physics policies).
- **Pure Core Utilities:**
  - **Collision:** Pure floating-point AABB intersection via `RectF::intersect()` in [include/core/math.h](include/core/math.h).
  - **Timing:** `std::chrono::steady_clock` in `Game::start()`, clamped to a `0.05s` maximum step to prevent physics tunneling during stalls or window drags.
  - **Randomness:** `std::mt19937` for bullet spread variation.
- **Policy-Based Entities & Compile-Time Double Dispatch:** Each entity kind is a distinct type, `Entity<Physics, Behaviour>` ([include/core/entity.h](include/core/entity.h)), built from shared components (`Body`, `Sprite`, an `AnimationSet`) and policies checked by the `PhysicsPolicy` / `BehaviourPolicy` concepts ([include/core/policies.h](include/core/policies.h)): `Tile`, `Player`, `Enemy`, and `Bullet`. `GameState` keeps one container per kind (the player is a singleton), and `Game::updateAll<E>()` / `Game::collide<E>()` iterate them generically. Collisions are dispatched at compile time: `collide<E>()` walks `CollidableTypes` (`Tile, Player, Enemy`) and calls only the enabled `CollisionPolicy<A, B>` specialisations ([include/core/collision.h](include/core/collision.h)) — `(Player, Tile)`, `(Player, Enemy)`, `(Bullet, Tile)`, `(Bullet, Enemy)`, `(Enemy, Tile)`, `(Enemy, Player)`, and `(Enemy, Enemy)`.
- **Deterministic RAII Lifecycle:** `SDLPlatform`, `SDLRenderer`, and `SDLAudio` declare RAII init guards and `std::unique_ptr` handles in strict member order so teardown always runs in reverse:
  1. `SDL_Texture` / `MIX_Track` / `MIX_Audio`
  2. `SDL_Renderer` / `MIX_Mixer`
  3. `SDL_Window`
  4. `MIX_Quit()` / `SDL_Quit()`

---

## Program Structure

```text
simple_game/
├── CMakeLists.txt                     # Defines game_core (no SDL) + simple_game targets
├── CMakePresets.json                  # Local debug configure/build preset
├── data/                              # Sprites, tile sheets, parallax BGs, audio, and maps
│   ├── audio/                         # Sound effects (.wav) and background music (.mp3)
│   ├── bg/                            # 4 parallax background layers
│   ├── maps/                          # Tiled map/tileset assets (.tmx, .tsx)
│   └── tiles/                         # Environment tile sprites
├── include/
│   ├── core/                          # Platform-agnostic headers (game_core)
│   │   ├── animation.h                # Animation timer & AnimationLibrary definitions
│   │   ├── assetIds.h                 # TextureId, SoundId, MusicId enums
│   │   ├── collision.h                # CollisionPolicy<A,B> table, overlap resolution, CollisionContext
│   │   ├── components.h               # Body, Sprite, AnimationIndex, per-entity data & state enums
│   │   ├── entity.h                   # Entity<Physics, Behaviour> template & Tile/Player/Enemy/Bullet
│   │   ├── game.h                     # Game loop, simulation, physics, render orchestration
│   │   ├── gameState.h                # Player, enemies, bullet pool, tile lists, getEntities<T>(), viewport
│   │   ├── input.h                    # KeyInput, EventType, variant-backed Event
│   │   ├── map.h                      # Tilemap grid & level population (Map::loadInto)
│   │   ├── math.h                     # RectF (+ intersect), SizeF, Color, ColorMod
│   │   ├── platform.h                 # IRenderer, IAudio, IPlatform abstract interfaces
│   │   ├── policies.h                 # Physics/behaviour policy concepts & implementations
│   │   ├── timer.h                    # Reusable countdown/interval timer
│   │   └── typeList.h                 # TypeList, forEachType, CollidableTypes, RenderableTypes
│   └── backend/sdl/                   # SDL3 backend headers (simple_game only)
│       ├── sdl_common.h               # SDL3 includes, RAII deleters, scancode/rect helpers
│       ├── sdl_audio.h                # SDLAudio : IAudio (SDL3_mixer)
│       ├── sdl_platform.h             # SDLPlatform : IPlatform (window, events, keyboard)
│       └── sdl_renderer.h             # SDLRenderer : IRenderer (SDL3 + SDL3_image)
├── src/
│   ├── main.cpp                       # Entry point & dependency injection
│   ├── core/
│   │   ├── game.cpp                   # Input, movement, shooting, AI, collision, rendering
│   │   └── map.cpp                    # Hardcoded map layout & entity instantiation
│   └── backend/sdl/
│       ├── sdl_audio.cpp              # Mixer setup, asset loading, sound/music playback
│       ├── sdl_platform.cpp           # SDL init guard, window, event loop, keyboard state
│       └── sdl_renderer.cpp           # VSync, logical 640x320 letterbox, texture cache
└── tests/                             # game_core_tests (doctest): links game_core only, no SDL
    ├── mockPlatform.h                 # Headless MockPlatform / MockRenderer / MockAudio
    ├── inputScript.h                  # Scripted 900-frame input session
    ├── test_main.cpp                  # doctest entry point
    ├── test_allocations.cpp           # Zero-allocation test for Game::tick()
    ├── test_simulation.cpp            # Golden-master simulation test
    └── golden/
        └── simulation_baseline.txt    # Committed reference snapshots
```

### Runtime Loop Overview

1. **Initialize:** `main()` creates `SDLPlatform` (opens a 640×320 logical letterboxed window with VSync, loads textures and audio) and passes it to `Game`, which loads the map into `GameState`, caches sprite/background sizes, and starts looping background music.
2. **Tick:** `Game::start()` computes `deltaTime` via `std::chrono::steady_clock` (clamped to `0.05s`) and calls `Game::tick(deltaTime)`, which drains `IPlatform::pollEvent()` (`Quit`, `WindowResized`, `KeyDown`, `KeyUp`) and then runs one update + render. Tests call `tick()` directly with a fixed step.
3. **Update (`Game::iterate`):**
   - Polls held keys into `InputState`, then updates entities in a fixed order: the player → bullets it fired this frame are spawned → each enemy → each active bullet. Every entity runs its behaviour (player state machine, enemy shambling/damaged/dead, bullet lifetime), its physics (gravity, acceleration, speed clamp, integration), its AABB collisions, and (for grounded entities) its ground sensor before the next entity moves. Static tiles are never updated and inactive bullets are skipped. Queued sounds are played afterwards.
   - Updates the camera viewport (`mapViewPort.x`) centered on the player and wraps parallax background layers bi-directionally.
4. **Render (`Game::render`):** Clears the framebuffer and submits draw calls through `IRenderer` in back-to-front order: sky (`Bg1`) → parallax layers (`Bg4`–`Bg2`) → background tiles → solid tiles → player → enemies → active bullets (the `RenderableTypes` order) → foreground tiles → optional debug hitboxes & status text → `present()`.

---

## Controls

| Action                                       | Key(s)               |
| :------------------------------------------- | :------------------- |
| Move Left                                    | `A` or `Left Arrow`  |
| Move Right                                   | `D` or `Right Arrow` |
| Jump                                         | `Space`              |
| Shoot                                        | `J`                  |
| Toggle Fullscreen                            | `F`                  |
| Toggle Debug Overlay (hitboxes & state info) | `Esc`                |
| Quit                                         | Close Window         |

---

## Building & Running

### Prerequisites

- **C++20 compiler** (GCC, Clang, or MSVC)
- **CMake >= 4.3**
- **Git** (dependencies are automatically fetched via CMake `FetchContent` on first configure)
- **Linux system libraries:** Wayland client/EGL/cursor libraries and PipeWire or ALSA audio libraries (X11 is disabled by default; see below to enable it)

> **Fetched Dependencies:** `SDL3` (`release-3.4.22`), `SDL3_image` (`release-3.4.10`), `SDL3_mixer` (`release-3.2.6`), and `glm` (`1.0.1`) are pulled automatically by `CMakeLists.txt`, plus the header-only [doctest](https://github.com/doctest/doctest) (`v2.5.3`) when tests are enabled. No manual library installation is required.

### Configure & Build (Linux)

```bash
# Configure (Wayland enabled by default, X11 disabled)
cmake -B build -DCMAKE_BUILD_TYPE=Debug

# Build the game executable (and game_core)
cmake --build build --target simple_game -j
```

#### Optional: Enable X11 Support on Linux

If you are running on an X11 session instead of Wayland, override the `SDL_X11` option at configure time:

```bash
cmake -B build -DSDL_X11=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target simple_game -j
```

#### Optional: Build Only `game_core`

To verify that core gameplay compiles completely independently of SDL:

```bash
cmake --build build --target game_core -j
```

### Run

```bash
./build/simple_game
```

> Note: `DATA_PATH` is configured in `CMakeLists.txt` to point to `${CMAKE_CURRENT_SOURCE_DIR}/data/`, so the executable can be launched from any working directory on the build machine.

### Tests

Unit tests live in `tests/` and build into `game_core_tests`, which links only `game_core` (no SDL, no window, no audio device). They drive the real `Game` through a headless mock platform. Tests are on by default; configure with `-DSIMPLE_GAME_TESTS=OFF` to skip fetching doctest and building them.

```bash
# Build and run all tests
cmake --build build --target game_core_tests -j
ctest --test-dir build --output-on-failure

# Run the test binary directly (doctest options: --help, -tc=<test case filter>, -s for verbose)
./build/game_core_tests
./build/game_core_tests -tc="simulation*"
```

#### Golden simulation test

`tests/test_simulation.cpp` plays a scripted 900-frame session (`tests/inputScript.h`) with a fixed RNG seed and a fixed 1/60 s step. It covers running, jumping, shooting, bullets hitting walls and enemies, and enemies being damaged and killed. Every 60 frames it records the player, every enemy, the live bullets and the sounds played, and compares the result **bit-exactly** with `tests/golden/simulation_baseline.txt`. Floats are written as hexadecimal, so any change in behaviour shows up.

- A refactor that should not change gameplay must keep this test passing unchanged.
- If a change is *meant* to alter gameplay, regenerate the baseline, review its diff, and explain it in the commit message:
  ```bash
  SIMPLE_GAME_UPDATE_GOLDEN=1 ./build/game_core_tests -tc="simulation*"
  git diff tests/golden/
  ```
- The comparison assumes the Debug x86-64 builds used locally and in CI. Builds using FMA (for example `-march=native`) may round differently.

#### Allocation test

`tests/test_allocations.cpp` checks that `Game::tick()` never allocates on the heap once the game is running. It replaces the global `operator new`/`delete` with counting versions, warms up for 120 frames, then requires zero allocations over the next 600 scripted frames, with the debug overlay closed and open. It covers `game_core` only, not SDL.

```bash
./build/game_core_tests -tc="allocations*"
```

### Formatting, Linting & CI

```bash
scripts/check_format.sh            # clang-format check of include/, src/ and tests/ (--fix to apply)
scripts/run_clang_tidy.sh build    # clang-tidy over src/ using build/compile_commands.json
```

CI (`.github/workflows/ci.yml`) runs the format check, a GCC and a Clang Debug build with `-DSIMPLE_GAME_WERROR=ON` followed by `ctest`, and clang-tidy on every push and pull request to `main`.

---

## Credits

- **Background Music:** _Retro Game Music Pack — Level 1_ by Juhani Junkala.
- **Libraries:** [SDL3](https://github.com/libsdl-org/SDL), [SDL3_image](https://github.com/libsdl-org/SDL_image), [SDL3_mixer](https://github.com/libsdl-org/SDL_mixer), [GLM](https://github.com/g-truc/glm), and [doctest](https://github.com/doctest/doctest) (tests).
- **Initial Setup and assets:** [constref youtube channel](https://www.youtube.com/watch?v=Wu2g-N5Z78Y)
