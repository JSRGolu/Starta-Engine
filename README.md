# Starta Engine

Starta is a C++20 engine for small 3D games. `StartaCore` runs scenes, scripts, physics and procedural terrain without a window. `StartaEngineLib` adds SFML input, an OpenGL 3.3 Core renderer and a screen-space HUD. Game modules own their rules and assets. The launcher registers scene factories and selects them with number keys.

## Play

On Apple Silicon, run `./bin/macos-arm64/StartaEngine`. To build locally, install a C++20 compiler, CMake 3.24+ and the platform OpenGL development files. CMake finds SFML 2.6 or fetches 2.6.2. Configure, build and test from this directory.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/StartaEngine
```

| Game | Objective and controls |
| --- | --- |
| **1 · Relic Explorer** | Find five gold relics in the streamed world. Click to capture the mouse. WASD/arrows move, Shift sprints, Space jumps, and Escape releases the mouse. Walk into a relic or aim at it and press E. Crates respond to contact. T advances the epoch. R starts a new seeded world. |
| **2 · Orbit Arena** | Collect the four gold orbs before the red drones deplete your three shields. WASD/arrows, Shift and Space control the runner. Point and click on a visible drone to fire. V switches between overhead and third-person follow. R restarts. |
| **3 · Bhai ka Farmhouse** | Find three women in a graph-grammar town, avoid patrols, and return to the farmhouse. WASD/arrows move, Shift sprints, and R retries. Also available as the standalone `BhaiKaFarmhouse` executable. [Game guide](games/Farmhouse/README.md) |
| **Original world sandbox** | Run `StartaWorldDemo` for the seed inspector, free-flight debugger, physics spawning and streaming options described below. |

## How to Make Your Own 3D Game in Starta Engine

Create a project beside the engine folder. Its `CMakeLists.txt` can consume the engine as a subdirectory. The sample games and tests default to off when embedded.

```cmake
cmake_minimum_required(VERSION 3.24)
project(MyGame LANGUAGES CXX)
add_subdirectory("../Starta Engine" starta)
add_executable(MyGame main.cpp)
target_link_libraries(MyGame PRIVATE StartaEngineLib)
```

Put this complete example in `main.cpp`. It creates an arena floor and a rotating cube that falls onto it. The camera follows the cube; the HUD names the scene.

```cpp
#include "game/GameHost.hpp"
#include "mesh/PrimitiveFactory.hpp"

class Spin final : public starta::Behavior {
    void onUpdate(double dt) override { entity().transform.rotation.y += dt; }
};

class Gallery final : public starta::Scene {
    void build() override {
        using namespace starta;
        auto& floor = spawn("FLOOR", {0, -0.5, 0});
        floor.transform.scale = {7, 0.5, 7};
        floor.mesh = MeshComponent{PrimitiveFactory::createCube(), {0.20, 0.35, 0.40}};
        floor.collider = ColliderComponent{Shape::Box, floor.transform.scale};

        auto& cube = spawn("CUBE", {0, 3, 0});
        cube.mesh = MeshComponent{PrimitiveFactory::createCube(), {0.92, 0.65, 0.20}};
        cube.collider = ColliderComponent{Shape::Box, {1, 1, 1}};
        cube.body.emplace();
        cube.attach<Spin>();
        cameraTarget = cube.id;
        rig.mode = CameraMode::ThirdPerson;
        rig.follow(cube.transform.position, 0);
    }
    void drawHud(starta::HudCanvas& hud) const override {
        hud.text(24, 24, "GALLERY", 3);
    }
};

int main() {
    starta::SceneManager scenes;
    scenes.add("GALLERY", [] { return std::make_unique<Gallery>(); });
    return starta::GameHost{}.run(scenes);
}
```

Open your own project's CMakeLists.txt in CLion, configure a Release or Debug profile, select **MyGame**, and run. In VS Code, install CMake Tools and the C++ extension, choose a compiler kit, configure, build, then select **MyGame** as the launch target. A second game only needs another scene class and another factory in the launcher.

### Public gameplay API

| Type | Contract |
| --- | --- |
| `SceneManager` | Register a name and factory with `add`. `load(index)` builds a fresh scene; `reset()` calls the current factory again. A failed build leaves the previous scene alive. The host owns GPU resources for the selected scene and releases them when switching. |
| `Scene`, `Entity`, `Behavior` | `build()` establishes the scene. `spawn()` returns a stable entity reference until destruction. Each entity has a transform and optional mesh, body, collider and behavior. `attach<T>(args...)` constructs one behavior. `onStart` runs once, `onUpdate` gets the render-frame interval, and `onFixedUpdate` runs at 60 Hz. `destroy()` deactivates immediately and releases storage at frame end. Keep IDs and call `find(id)` for later use; IDs are scoped to one scene. |
| `TransformComponent`, `MeshComponent` | Angles are radians; forward points toward −Z at zero rotation. Mesh assets can be shared by multiple entities, individually tinted, emissive or hidden. Use `createCube`, `createPlane`, `createSphere`, `createCylinder`, or `fromChunk`. Positive scale values are half dimensions for the built-in cube. |
| `RigidBodyComponent`, `ColliderComponent` | Colliders support axis-aligned boxes, spheres and upright capsules. Specify collider dimensions in world units independently of render rotation and scale. A collider alone is static. A positive inverse mass enables dynamics. Set `isTrigger` for overlap-only contacts. Both participants can receive entry callbacks; generated terrain contacts pass a null entity. |
| `PhysicsEngine::raycast` | `scene.physics.raycast(scene, ray, maxDistance, ignore, includeTriggers)` returns the closest hit with world-space point, normal, distance and entity. A terrain hit has a null entity. Queries include resident cave surfaces, ruins and vegetation. Terrain triangle meshes are cached on first query and invalidated by updates and eviction. |
| `CameraRig`, `CharacterMotor` | Assign `cameraTarget`, select FirstPerson, ThirdPerson or TopDown, and configure eye height or offsets. Use `screenToWorldRay(x, y, width, height)` with top-left pixel coordinates. `CharacterMotor` implements view-relative acceleration, sprint and buffered jumps. See Explorer and Runner for input bindings. |
| `ProceduralWorld` | Call `enableWorld(seeds, radius, budget)` in `build()`. The scene owns the streamer, colliders and epochs. Call `procedural->nextEpoch()` to evolve it. Omit this service for authored levels. |
| `HudCanvas` | Implement `drawHud` and submit pixel-space `text`, `rect`, `bar`, and `crosshair` commands. The bitmap font supports uppercase A–Z, digits and minus. HUD drawing stays out of headless simulation. |

### Scene tests

`StartaSceneTests` drives both games for 300 movement frames per run, exercises the win conditions, hitscan, damage and loss, and restarts with stream jobs pending. For a sanitizer build with Apple Clang or Clang/GCC on Linux, run:

```sh
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
cmake --build build-san --target StartaSceneTests StartaTests StartaSimulationTests --parallel
ctest --test-dir build-san -V
```

On macOS, use `leaks --atExit -- ./build/StartaSceneTests` for a separate heap check. In a graphical session, run `./build/StartaEngine --smoke-test` and build and run the `StartaGpuTests` target for driver-level resource lifetime checks.

## Original world sandbox reference

### Pattern-by-pattern architecture map

The engine applies Robert Nystrom’s patterns at the boundaries between device input, simulation, generated data and the graphics context. Paths below are relative to this project. [Game Programming Patterns](https://gameprogrammingpatterns.com/contents.html)

| Pattern | Implementation | Runtime contract |
| --- | --- | --- |
| Game Loop | `games/WorldDemo/Engine.hpp`, `games/WorldDemo/Engine.cpp`, `include/core/FixedClock.hpp` | Measure elapsed wall time once per frame. Accumulate fixed 1/60 s ticks and render once after the available ticks. Catch-up is capped at 0.2 s per frame. [Chapter](https://gameprogrammingpatterns.com/game-loop.html) |
| Update Method | `src/player/FirstPersonController.cpp`, `src/world/ChunkStreamer.cpp`, `src/physics/PhysicsEngine.cpp` | Frame updates move the fly camera, service the streaming queue and retire bodies. Fixed updates steer and solve bodies. A post-physics update synchronizes eye position and ground state. [Chapter](https://gameprogrammingpatterns.com/update-method.html) |
| Command | `include/input/Command.hpp`, `include/input/InputHandler.hpp`, `src/input/InputHandler.cpp` | SFML key presses create discrete commands. Keyboard axes create a movement command per frame. Each command executes against a receiver that can also be driven by a headless test. [Chapter](https://gameprogrammingpatterns.com/command.html) |
| Flyweight | `include/pcg/BiomeType.hpp`, `src/pcg/BiomeType.cpp` | Four immutable descriptors own the biome properties. Individual climate samples store four blend weights. [Chapter](https://gameprogrammingpatterns.com/flyweight.html) |
| Type Object | `src/pcg/TerrainGenerator.cpp`, `src/pcg/FloraScatter.cpp`, `src/mesh/MarchingCubes.cpp` | The shared biome descriptors supply elevation coefficients, surface materials, snow coverage and flora recruitment rules to each consumer. [Chapter](https://gameprogrammingpatterns.com/type-object.html) |
| Observer | `include/core/Observer.hpp`, `src/core/WorldState.cpp`, `src/pcg/TemporalEngine.cpp` | Typed seed, epoch, load and unload notifications drive the renderer, collision cache, streamer and HUD. RAII subscriptions disconnect automatically. Chunk and mesh references in notifications are borrowed for synchronous dispatch. [Chapter](https://gameprogrammingpatterns.com/observer.html) |
| State | `include/player/PlayerState.hpp`, `src/player/PlayerState.cpp` | GroundedState applies traction, step-up and buffered jumps. AirborneState supplies limited steering. FlyState moves the camera independently and checks collision residency before landing. [Chapter](https://gameprogrammingpatterns.com/state.html) |
| Event Queue | `include/core/EventQueue.hpp`, `src/core/EventQueue.cpp`, `src/world/ChunkStreamer.cpp`, `src/render/Renderer.cpp` | Independent thread-safe FIFOs handle distance-ordered job starts, deferred epoch/seed commands, and retired GPU resources. Each lane has a per-frame item budget. Callbacks execute outside the mutex. [Chapter](https://gameprogrammingpatterns.com/event-queue.html) |
| Service Locator | `include/core/ServiceLocator.hpp`, `games/WorldDemo/Engine.cpp` | Each engine session registers its SeedRouter, PhysicsEngine and Renderer. Command dispatch and rendering use the session registry. Services are borrowed and test sessions can register independent instances. [Chapter](https://gameprogrammingpatterns.com/service-locator.html) |
| Component | `include/physics/RigidBody.hpp`, `include/player/FirstPersonController.hpp`, `include/render/Camera.hpp` | The player combines a physics body, controller state and camera. The body contains simulation data. Device events and graphics API handles live in their respective adapters. [Chapter](https://gameprogrammingpatterns.com/component.html) |
| Dirty Flag | `include/core/WorldState.hpp`, `src/world/ChunkStreamer.cpp`, `src/physics/CollisionWorld.cpp` | ChunkData has independent dirtyMesh and dirtyPhysics flags. Invalidating physics alone rebuilds static collider data without extracting or uploading a mesh. Revisions reject superseded worker results. [Chapter](https://gameprogrammingpatterns.com/dirty-flag.html) |
| Object Pool | `include/core/ObjectPool.hpp`, `src/core/WorldState.cpp`, `src/physics/PhysicsEngine.cpp` | Resident chunk buffers and 129 body slots are reused. Live slots form a dense prefix. Swap removal repairs the chunk lookup index. Worker staging buffers and vertex allocations are recycled between jobs. [Chapter](https://gameprogrammingpatterns.com/object-pool.html) |
| Spatial Partition | `src/core/WorldState.cpp`, `src/physics/BodyPartition.cpp`, `src/physics/CollisionWorld.cpp` | Signed chunk keys give average O(1) terrain lookup. Static collider lists are indexed by tile. Dynamic AABBs enter every overlapped tile, and pairs are emitted once in their first shared cell. [Chapter](https://gameprogrammingpatterns.com/spatial-partition.html) |
| Data Locality | `include/core/WorldState.hpp`, `include/core/ObjectPool.hpp`, `include/mesh/MarchingCubes.hpp` | Heights, climate samples, density, triangle vertices and live bodies use contiguous vector storage. Physics and rendering iterate spans of the active body array. [Chapter](https://gameprogrammingpatterns.com/data-locality.html) |

## Frame and chunk lifecycle

1. **Input.** The input adapter handles focus and capture, then executes commands. The controller uses the horizontal camera basis for walking and the full forward vector in free flight.
2. **World changes.** The engine processes up to eight pending seed/epoch operations. Regeneration invalidates outstanding work and clears the world. The player respawns only after the new origin tile is resident.
3. **Streaming.** The default distance of 3 requests a 7 × 7 square. One retention tile on each side limits boundary churn, with at most 81 resident tiles at that distance. Focus, epoch and explicit invalidations trigger request planning. Two CPU jobs may be in flight by default. Each owns its terrain snapshot. The context thread polls ready futures without waiting for unfinished jobs.
4. **Publication.** A completed chunk is accepted only for the matching world generation, epoch, revision and current region. Observers consume its derived products on the owning thread. Eviction removes its collision data and detaches its GPU buffers immediately. Actual GL deletion has a separate budget of twice the configured generation budget. Retiring the old buffer by ownership keeps rapid reloads of the same coordinate safe.
5. **Physics.** Each fixed tick steers the player, integrates gravity, and executes four collision solver passes before synchronizing the camera. The eye is 1.57 m above the capsule’s feet.
6. **Rendering.** The renderer converts double-precision world positions to camera-relative floats. Core-profile shaders draw lit terrain, caves, scenery, fog and sky; a built-in bitmap font draws the HUD. [SFML OpenGL integration](https://www.sfml-dev.org/tutorials/2.6/window/opengl/)

Budgets bound item counts. Actual frame time still depends on driver upload cost, mesh complexity and CPU scheduling.

## Generation defaults

- Tiles cover 32 × 32 m. Each contains 16 × 44 × 16 cells at 2 m spacing, with vertical samples from −24 to +64 m. Signed 64-bit tile keys have no configured map edge. At extreme distances, double-precision coordinate resolution is the practical limit.
- The router mixes the world seed, algorithm seed, algorithm and layer identifiers, coordinates and epoch. Global fields use a common lattice across tiles. Local placement uses independent tile streams. Generation order does not enter the seed.
- Temperature and moisture blend grassland, desert, alpine and volcanic profiles. Warped four-octave noise, ridges and talus transport shape the surface. A one-sample halo makes erosion agree across borders.
- **T0** contains terrain, initial tunnels, roads, masonry and vegetation. **T1** expands tunnels. **T2** also changes settlement and flora streams. Epoch-dependent cave changes taper at tile edges, so an old tile and its updated neighbour still meet. **T** cycles back to T0.
- Cubic road segments write occupancy. Foundations preserve solid columns in the carved field. Flora uses biome-weighted species selection, slope and altitude constraints, occupancy rejection and minimum spacing.
- Each cube uses the same six-tetrahedron subdivision. Collision queries select that same tetrahedron and interpolate its four density samples. This aligns the collision zero surface with cave ceilings and overhangs in the mesh.
- Simulation bodies stay in resident terrain. Spawned objects are transient and leave simulation when their tile unloads. Up to 128 spawned objects are retained. The controller uses a 0.38 m capsule radius and a 0.52 m half-segment. Physics models translation, upright capsules and fixed-orientation boxes with discrete contacts.
- The vertical field of view is approximately 65°. Fog approaches the sky colour at the configured streaming distance. The default window is 1180 × 740.

## Verification

`StartaTests` runs fifteen test groups. Coverage includes reproducible generation at signed coordinates, isolation, biome coverage, mixed-epoch mesh seams, streaming and stale-job recovery, grounding, cave and structure contacts, randomized seeds, camera bounds and epoch replay. Pattern tests exercise receiver dispatch, movement transitions, fixed-clock cadence, subscription lifetimes, FIFO order and budgets, slot reuse, dirty-product independence, service scope and cross-cell dynamic pair deduplication. Bitwise determinism is checked within the same build.

The native smoke test exercises production command receivers for box spawning, flight, epoch change and full regeneration. It checks the safe origin respawn, waits for nine streamed GPU tiles after reseeding, and reads the depth buffer to confirm visible world geometry.


```sh
./build/StartaTests
ctest --test-dir build --output-on-failure
./build/StartaWorldDemo --distance 1 --budget 2 --smoke-test
```

On macOS, the window-local input regression test checks a movement event followed by 300 stationary frames and an unlock/recapture cycle. Run it from a graphical desktop:

```sh
cmake --build build --target StartaMouseTests
./build/StartaMouseTests
```

## IDE setup and local build

### 1. Install the prerequisites

Install a C++20 compiler, CMake 3.24 or newer, a build tool, and a graphics driver that supports desktop OpenGL 3.3 Core. A graphical desktop is required to run the engine and render smoke test. The CPU tests can run without a display.

- **macOS.** Install Apple Command Line Tools with `xcode-select --install`. Install CMake and make its `cmake` and `ctest` commands available on your PATH. With Homebrew, use `brew install cmake`.
- **Windows.** Install Visual Studio 2022 Build Tools with **Desktop development with C++**, the Windows SDK and CMake tools. Use an x64 MSVC toolchain for an x64 desktop. If using a separate shared SFML installation, put its matching DLL directory on PATH.
- **Ubuntu/Debian.** Install a C++20-capable GCC or Clang, CMake and the development headers for the enabled SFML modules. For a typical X11 build:

```sh
sudo apt install build-essential cmake libgl1-mesa-dev libx11-dev libxrandr-dev libxcursor-dev libudev-dev libfreetype-dev
cmake --version
```

CMake first searches for SFML 2.6 with the graphics, window and system components. If unavailable, it downloads the checksum-pinned SFML 2.6.2 source archive. The fallback disables audio and networking. The first download needs network access. For an offline build with that archive already extracted, add `-DFETCHCONTENT_SOURCE_DIR_SFML=/absolute/path/to/SFML-2.6.2` to the configure command. [SFML source-build prerequisites](https://www.sfml-dev.org/tutorials/2.6/getting-started/build-from-source/)

### CLion

1. Install the platform prerequisites above. Open **Starta Engine** using **File → Open**. Select the folder containing the top-level `CMakeLists.txt`.
2. In **Settings → Build, Execution, Deployment → Toolchains**, choose Apple Clang, GCC/Clang or MSVC and confirm CLion detects the compiler, debugger and a CMake version of at least 3.24.
3. Under **Build, Execution, Deployment → CMake**, create or select a **Release** profile for exploration, or **Debug** for breakpoints. Apply the profile and reload the CMake project. The first configure can download SFML.
4. Select the **StartaTests** CMake Application target and choose **Run**. Check that all fifteen groups pass.
5. Select **StartaWorldDemo** and run it. To change streaming limits, add `--distance 4 --budget 3` under **Run → Edit Configurations → Program arguments**. Add `--distance 1 --smoke-test` to run the automated native check. The controls table below applies to both IDEs. [CLion CMake guide](https://www.jetbrains.com/help/clion/quick-cmake-tutorial.html)

### 2. Open the project in VS Code

Install the Microsoft **C/C++** and **CMake Tools** extensions. Choose **File → Open Folder** and select **Starta Engine**, the directory containing `CMakeLists.txt`. [VS Code CMake Tools setup](https://code.visualstudio.com/docs/cpp/cmake-linux)

### 3. Configure

Use the Command Palette to run **CMake: Select a Kit** and choose Apple Clang, GCC/Clang or Visual Studio for your platform. Run **CMake: Select Variant** and choose **Release** for exploration or **Debug** for breakpoints. Run **CMake: Configure** and let the SFML lookup or download finish. For a custom CMake installation, set the extension’s `cmake.cmakePath` to the executable.

### 4. Build and test

Run **CMake: Build** with the default **all** target. This produces `StartaWorldDemo` and `StartaTests`. Run **CMake: Run Tests** or select `StartaTests` as the launch target and run it. The terminal equivalent on macOS/Linux is:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/StartaWorldDemo
```

For the Visual Studio multi-configuration generator, run:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\StartaWorldDemo.exe
```

### 5. Launch and explore

Choose `StartaWorldDemo` as the VS Code CMake launch target and run **CMake: Run Without Debugging** or **CMake: Debug**. All shaders and HUD assets are embedded. From the terminal, use `./build/StartaWorldDemo --distance 4 --budget 3` to request a 9 × 9 active square with up to three jobs. Supported ranges are 1–16 for distance and 1–8 for budget.

| Control | Action |
| --- | --- |
| Left click / Esc | Capture and centre the mouse / release it |
| Mouse | Turn and look up or down |
| WASD or arrows | Move relative to the current view |
| Shift | Sprint |
| Space | Jump while grounded |
| F | Toggle first-person and free flight |
| Space / C in flight | Rise / descend |
| T | Cycle T0 → T1 → T2 |
| B | Launch a dynamic physics box in the look direction |
| G | Toggle the scene mesh wireframe |
| R | Randomize the world and all five algorithm seeds, clear spawned bodies, rebuild the streaming set and land at the origin |
| Tab | Open or close the seed inspector |
| Up / Down in the inspector | Select world, biome, terrain, caves, structures or flora |
| Hex digits / Backspace / Enter | Enter up to 16 hexadecimal digits, correct the draft, or apply the selected seed |
| Window close | Release resources and quit |

## Movement and memory regression suite

Click the window to capture input. Held movement uses focused-window scancodes. Escape, focus loss, and opening the seed editor clear held keys. Run both headless suites with `ctest --test-dir build --output-on-failure`. The bundled Apple Silicon simulation executable is `./bin/macos-arm64/StartaSimulationTests`. See [the movement and memory audit](AUDIT.md) for sanitizer flags, native checks, and leak results.
