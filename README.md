# Starta Engine

Starta Engine lets you build first-person and top-down 3D games in C++20. Create a scene, give its entities meshes and colliders, and attach behaviors to define how they move and interact. The engine handles input, fixed-step physics, cameras, rendering, and scene switching. Games can use an endless procedural world or supply their own level generator.

## Run the engine

**On Apple Silicon**, open a terminal in this folder and launch the bundled executable.

```sh
./bin/macos-arm64/StartaEngine
```

**To build from source on macOS or Linux**, install the prerequisites below, then run these commands from the directory containing the engine’s CMakeLists.txt. [Build prerequisites](#build-and-verify)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/StartaEngine
```

## Explore the sample games

Press **1**, **2**, or **3** in the launcher to switch games. Press **R** to restart the current scene.

| Key and game | What to try | Engine features in use |
| --- | --- | --- |
| **1 · Relic Explorer** | Collect five gold relics. Click to capture the mouse, walk with WASD or arrows, sprint with Shift, and jump with Space. Walk into a relic or aim and press E. T advances the epoch. Esc releases the mouse. | First-person movement, streamed terrain, triggers, raycasts and pushable crates. |
| **2 · Orbit Arena** | Collect four orbs before the drones deplete your three shields. Move with WASD or arrows, sprint with Shift, jump with Space, and point and click to fire. V switches camera view. | Authored arena, mouse picking, top-down and third-person cameras. |
| **3 · Bhai ka Farmhouse** | Meet three guests in a compact Indian-inspired street maze and return to the farmhouse. Move with WASD or arrows, sprint with Shift, and press Space to clear striped speed breakers while avoiding patrols. | A game-specific maze generator, animated characters, a following overhead camera and a minimap. [Farmhouse game guide](games/Farmhouse/README.md) |

## Create your first scene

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

From your game’s directory, configure with `cmake -S . -B build`, then run `cmake --build build --target MyGame`. With a single-configuration generator, launch `./build/MyGame`. For a Visual Studio Release build, add `--config Release` to the build command and launch `build\Release\MyGame.exe`.

To adapt the example, change the floor’s scale and collider together to resize the room. Change `Spin::onUpdate` to alter the cube’s motion. The rigid body supplies gravity independently of that behavior. Assign another entity’s ID to `cameraTarget` to follow it, or add a second scene factory to make the number keys switch scenes.

## How the engine fits together

| Part | Responsibility |
| --- | --- |
| `StartaCore` | Runs scenes, entity behaviors, physics, raycasts and procedural generation. A simulation or test can link this target and advance a scene without opening a window. |
| `StartaEngineLib` | Adds the SFML window and input, OpenGL 3.3 Core renderer, and HUD drawing. Link this target for a playable game. |
| `games/` | Contains the game rules, scene factories and assets. The launcher registers the three playable scenes. Farmhouse owns its city generator and audio. |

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

### Lighting a scene

Every scene starts with a directional sun, ambient skylight and cast shadows. Set these in your scene’s `build()`. The sun direction points **toward** the sun in world space and also sets the position of the disc in the sky.

```cpp
lighting.sunDirection = {-1, 1, .3};
lighting.sunColor = {1, .85, .65};
lighting.sunIntensity = .9f;
lighting.ambient = {.26, .30, .36};

auto& lamp = spawn("Courtyard lamp", {2, 3, 1});
lamp.pointLight = starta::PointLightComponent{{1, .55, .22}, 2.f, 8.f};
```

A point light follows its entity. Its fields are RGB color, intensity and range in world units. The renderer uses the eight closest enabled point lights to the camera and computes shadows for the sun. Set the light intensity to zero to switch it off. Mesh emission brightens the mesh itself.

The 1024 × 1024 sun depth map follows the camera. `lighting.shadowRange` controls its half-width (48 world units by default). Set `lighting.shadows = false` to skip the depth pass, or `entity.mesh->castsShadow = false` to omit an individual visible mesh from it. Direct renderer clients without a scene can configure `Renderer::defaultLighting`.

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

## Build and verify

Use a C++20 compiler, CMake 3.24 or newer, and a desktop OpenGL 3.3 Core driver. The default build also requires OpenAL development files for the bundled games and tests. CMake looks for SFML 2.6 graphics, window and system components and fetches SFML 2.6.2 when needed. For an offline build, pass `-DFETCHCONTENT_SOURCE_DIR_SFML=/absolute/path/to/SFML-2.6.2` when configuring.

- **macOS** — Install Command Line Tools with `xcode-select --install` and put `cmake` and `ctest` on your PATH. The macOS SDK supplies OpenGL and OpenAL.
- **Ubuntu/Debian** — For an X11 build, install `build-essential cmake libgl1-mesa-dev libopenal-dev libx11-dev libxrandr-dev libxcursor-dev libudev-dev libfreetype-dev`. Check the installed CMake version with `cmake --version`.
- **Windows** — Install Visual Studio 2022 with **Desktop development with C++**, the Windows SDK, CMake and an OpenAL development package for your target architecture. Make its headers and import library discoverable by CMake and its runtime DLL available to the executable. A separately installed shared SFML also needs its matching DLLs on PATH.

For a Windows x64 Release build, run:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\StartaEngine.exe
```

### CLion and VS Code

1. Open the directory containing the top-level `CMakeLists.txt` in your IDE.
2. In **CLion**, select the platform toolchain and a Debug or Release CMake profile, then reload the project. In **VS Code**, install **C/C++** and **CMake Tools**, select a compiler kit or preset appropriate to your environment, and run **CMake: Configure**.
3. Build the default target. Select **StartaEngine** to run the launcher, **BhaiKaFarmhouse** for the standalone maze game, or **StartaWorldDemo** for the procedural sandbox.
4. Run CTest from the IDE or use the command below. With Visual Studio multi-configuration builds, specify the configuration as shown above.

### Test suites

After building, run `ctest --test-dir build --output-on-failure`. These four suites run without a graphical desktop.

| CTest name | Executable | Coverage |
| --- | --- | --- |
| StartaDeterminism | `StartaTests` | Seed isolation, chunk seams, biome coverage, physics grounding and engine pattern contracts |
| StartaSimulation | `StartaSimulationTests` | Movement, streaming and repeated gameplay stress runs |
| StartaScenes | `StartaSceneTests` | Scene lifecycle, camera and raycast behavior, Relic Explorer and Orbit Arena gameplay |
| BhaiKaFarmhouseRun | `FarmhouseTests` | Maze reachability, patrols, movement, speed breakers and a replayed trip to all three guests and home |

For an AddressSanitizer and UndefinedBehaviorSanitizer build using Apple Clang, Clang or GCC:

```sh
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
cmake --build build-san --target StartaTests StartaSimulationTests StartaSceneTests FarmhouseTests --parallel
ctest --test-dir build-san --output-on-failure
```

From a graphical desktop, run `./build/StartaEngine --smoke-test` to check scene switching and rendering. Build and run `StartaGpuTests` for GPU resource lifetime checks. On macOS, the optional `StartaMouseTests` and `StartaWindowKeysTests` targets exercise native input. The audit records the memory checks and how to reproduce them. [Movement and memory audit](AUDIT.md)

## Procedural world sandbox

Run `./build/StartaWorldDemo --distance 3 --budget 2` to explore the terrain generator. The distance is a chunk radius (1–16), and the budget limits chunk job starts per frame (1–8). For the graphical regression check, run `./build/StartaWorldDemo --distance 1 --budget 2 --smoke-test`. It exercises regeneration, safe respawn, streaming and rendering.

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

### Frame and chunk lifecycle

1. **Input.** The input adapter handles focus and capture, then executes commands. The controller uses the horizontal camera basis for walking and the full forward vector in free flight.
2. **World changes.** The engine processes up to eight pending seed/epoch operations. Regeneration invalidates outstanding work and clears the world. The player respawns only after the new origin tile is resident.
3. **Streaming.** The default distance of 3 requests a 7 × 7 square. One retention tile on each side limits boundary churn, with at most 81 resident tiles at that distance. Focus, epoch and explicit invalidations trigger request planning. Two CPU jobs may be in flight by default. Each owns its terrain snapshot. The context thread polls ready futures without waiting for unfinished jobs.
4. **Publication.** A completed chunk is accepted only for the matching world generation, epoch, revision and current region. Observers consume its derived products on the owning thread. Eviction removes its collision data and detaches its GPU buffers immediately. Actual GL deletion has a separate budget of twice the configured generation budget. Retiring the old buffer by ownership keeps rapid reloads of the same coordinate safe.
5. **Physics.** Each fixed tick steers the player, integrates gravity, and executes four collision solver passes before synchronizing the camera. The eye is 1.57 m above the capsule’s feet.
6. **Rendering.** The renderer converts double-precision world positions to camera-relative floats. Core-profile shaders draw lit terrain, caves, scenery, fog and sky; a built-in bitmap font draws the HUD. [SFML OpenGL integration](https://www.sfml-dev.org/tutorials/2.6/window/opengl/)

Budgets bound item counts. Actual frame time still depends on driver upload cost, mesh complexity and CPU scheduling.

### Generation defaults

- Tiles cover 32 × 32 m. Each contains 16 × 44 × 16 cells at 2 m spacing, with vertical samples from −24 to +64 m. Signed 64-bit tile keys have no configured map edge. At extreme distances, double-precision coordinate resolution is the practical limit.
- The router mixes the world seed, algorithm seed, algorithm and layer identifiers, coordinates and epoch. Global fields use a common lattice across tiles. Local placement uses independent tile streams. Generation order does not enter the seed.
- Temperature and moisture blend grassland, desert, alpine and volcanic profiles. Warped four-octave noise, ridges and talus transport shape the surface. A one-sample halo makes erosion agree across borders.
- **T0** contains terrain, initial tunnels, roads, masonry and vegetation. **T1** expands tunnels. **T2** also changes settlement and flora streams. Epoch-dependent cave changes taper at tile edges, so an old tile and its updated neighbour still meet. **T** cycles back to T0.
- Cubic road segments write occupancy. Foundations preserve solid columns in the carved field. Flora uses biome-weighted species selection, slope and altitude constraints, occupancy rejection and minimum spacing.
- Each cube uses the same six-tetrahedron subdivision. Collision queries select that same tetrahedron and interpolate its four density samples. This aligns the collision zero surface with cave ceilings and overhangs in the mesh.
- Simulation bodies stay in resident terrain. Spawned objects are transient and leave simulation when their tile unloads. Up to 128 spawned objects are retained. The controller uses a 0.38 m capsule radius and a 0.52 m half-segment. Physics models translation, upright capsules and fixed-orientation boxes with discrete contacts.
- The vertical field of view is approximately 65°. Fog approaches the sky colour at the configured streaming distance. The default window is 1180 × 740.
