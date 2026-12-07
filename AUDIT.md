# Starta Engine movement and memory audit

## Movement diagnosis

With the original macOS input object, a Cocoa key event delivered Space successfully. The first held W then failed. SFML emitted “We got a keyboard without any keys.” The original continuous movement path polled global keyboard state every frame despite receiving local key events. Replaying the same focused-window sequence against the rebuilt executable’s input handler produced every expected press, held frame and release. This establishes the failure mode without assuming a particular keyboard model or a permission setting on the player’s Mac.

## Findings and fixes

| File | Finding and change |
|---|---|
| input/InputHandler, input/MovementKeys | MoveCommand received a zero movement vector when the global keyboard query missed keys. Track physical scancodes from captured window events, preserve simultaneous aliases and clear on capture changes. Shift now follows the same path as WASD. |
| core/Engine.cpp | The spawn point lies on a four-chunk corner. Enabling movement with only one collider present could stop the first step toward a missing neighbor. Wait for all four colliders before spawning. |
| core/EventQueue, core/Engine.cpp, render/Renderer.cpp | Frame budgets limited consumption but provided no absolute memory limit under floods. Queues now cap at 1,225 entries. The two unbounded producers drain one oldest entry at saturation before posting. Stream plans contain at most 1,089 requests. |
| core/EventQueue.cpp | Clearing callbacks while holding the queue mutex could deadlock if the last captured owner posted during destruction. Swap out the pending work under lock and destroy it after unlocking. The simulation exercises re-entry. |
| core/WorldState | Unchecked lattice indices could cross rows or leave the allocation. Validate all three axes and actual storage bounds, public height queries and published grid dimensions. |
| core/WorldState.cpp, pcg/Noise.cpp, physics/CollisionWorld.cpp | Invalid floating-point coordinates could reach integer conversion, interpolation or signed coordinate arithmetic. Reject unrepresentable coordinates before conversion and skip invalid vertical field probes. World focus accepts finite horizontal coordinates below 2^51 in magnitude, with room for a streaming halo. |
| core/WorldState.cpp | A load observer could recycle the chunk another observer was reading. Guard structural changes during synchronous load notification while allowing ordinary dirty-flag invalidations. Slot acquisition or growth failure could also leave an orphaned index or a partially replaced tile. Roll back insertion and prepare variable-size storage before assignment. |
| render/ShaderProgram.cpp | An allocation failure while collecting driver diagnostics could skip deletion of a failed shader or program. Read the diagnostic into bounded stack storage and release the handle before constructing the exception. |
| physics/BodyPartition.cpp | A lone player paid for a spatial hash four times per fixed step although no dynamic pair existed. Skip partition construction for fewer than two bodies. |

## Simulation and ownership

Three initial world seeds exercise real commands, grounded, airborne and flight states, variable render intervals, the fixed clock, capsule contacts and asynchronous generation. Each run measures all eight directional bindings at both pitch clamps in both modes, compares sprint distance to walking (must exceed 1.4 times the distance), jumps, sweeps the camera, flies from spawn to chunk +12 then −12, and checks common height, climate and density samples. Each run issues 560 box spawns, repeatedly changes epochs and regenerates during pending work. Native tests independently exercise the SFML input adapter. These are automated local window events, not physical keyboard input.

The simulation checks the 25-tile retention ceiling at radius one. At maximum radius the pool has 1,225 chunk slots; the body pool has one player and 128 dynamic slots. Up to eight generation tasks own independent buffers and futures. The body broadphase is frame-local. Observer subscriptions disconnect on destruction through weak ownership. Renderer retirement owns extracted map nodes, including across same-key reload. Render and HUD resources are destroyed before their window/context. The GPU test queries every recorded driver handle after shutdown, including a failed shader compilation and queued tile deletions.

## Verification

Apple Silicon macOS, SFML 2.6.2, Apple Clang, OpenGL 4.1 Core. Both headless executables completed with AddressSanitizer and UndefinedBehaviorSanitizer. Apple's runtime rejected detect_leaks=1, so a separate Apple leaks scan ran on each release executable. The two headless scans found zero unreachable allocations. The GUI scan reported AppIntents/LinkServices NSXPCConnection cycles. An independent SFML window with no Starta code reproduced that root stack. The complete graphical process therefore does not meet a zero-leak claim on this host. GPU object queries measure engine-owned names rather than driver heap memory. Other operating systems and physical keyboards were not tested.

### Exact sanitizer and simulation output


```text
Internal ctest changing into directory: /tmp/starta-audit-san
UpdateCTestConfiguration  from :/tmp/starta-audit-san/DartConfiguration.tcl
UpdateCTestConfiguration  from :/tmp/starta-audit-san/DartConfiguration.tcl
Test project /tmp/starta-audit-san
Constructing a list of tests
Done constructing a list of tests
Updating test list for fixtures
Added 0 tests to meet fixture requirements
Checking test dependency graph...
Checking test dependency graph end
test 1
    Start 1: StartaDeterminism

1: Test command: /tmp/starta-audit-san/StartaTests
1: Working Directory: /tmp/starta-audit-san
1: Test timeout computed to be: 10000000
1: PASS  bit-exact positive and negative generation
1: PASS  isolated seed edits
1: PASS  four-biome coverage
1: PASS  cross-epoch density and mesh seams
1: PASS  budgeted streaming, eviction and stale jobs
1: PASS  ground stability and dynamic impulses
1: PASS  cave ceilings and ruin contacts
1: PASS  camera basis and pitch limits
1: PASS  typed observer lifetime and frame-budgeted FIFO
1: PASS  chunk and body slot reuse
1: PASS  independent mesh and collider dirty flags
1: PASS  spatial partition boundary pairs
1: PASS  commands, movement states and fixed clock
1: PASS  temporal replay
1: PASS  all seeds randomized
1/2 Test #1: StartaDeterminism ................   Passed    0.48 sec
test 2
    Start 2: StartaSimulation

2: Test command: /tmp/starta-audit-san/StartaSimulationTests
2: Working Directory: /tmp/starta-audit-san
2: Test timeout computed to be: 10000000
2: PASS run 1: WASD/arrows, sprint, jump, pitch extremes, +12/-12 chunks, seams, R/T/F, 560 box spawns
2: PASS run 2: WASD/arrows, sprint, jump, pitch extremes, +12/-12 chunks, seams, R/T/F, 560 box spawns
2: PASS run 3: WASD/arrows, sprint, jump, pitch extremes, +12/-12 chunks, seams, R/T/F, 560 box spawns
2: PASS queue/pool bounds, borrowed chunks, lattice and coordinate guards
2/2 Test #2: StartaSimulation .................   Passed    1.01 sec

100% tests passed, 0 tests failed out of 2

Total Test time (real) =   1.50 sec
```

### Exact native checks and heap scan result lines

```text
PASS native window: Space, WASD, four arrows, held frames, Shift, release and Escape
PASS: 300 idle frames, 300 off-center samples; unlock and recapture passed
PASS driver queries: 0 live engine VAOs, VBOs, shaders or programs after 54 tile uploads, resets and shutdown
OpenGL 4.1 Metal - 91.7, 9 GPU tiles, box/flight/epoch/regeneration and framebuffer OK
Process 4937: 0 leaks for 0 total leaked bytes.
Process 4939: 0 leaks for 0 total leaked bytes.
Process 4940: 395 leaks for 25136 total leaked bytes.
Process 4678: 377 leaks for 23888 total leaked bytes.
```

The four heap result lines correspond to the unit tests, simulations, full graphical engine and minimal SFML window respectively. The archive contains the unabridged scans and the SFML control source.

## Reproduce from the project root

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
cmake --build build-san --target StartaTests StartaSimulationTests --parallel
ctest --test-dir build-san -V

# macOS graphical session and native heap checker
cmake --build build --target StartaWindowKeysTests StartaMouseTests StartaGpuTests --parallel
./build/StartaWindowKeysTests
./build/StartaMouseTests
./build/StartaGpuTests
./build/StartaEngine --distance 1 --smoke-test
leaks --atExit -- ./build/StartaTests
leaks --atExit -- ./build/StartaSimulationTests
leaks --atExit -- ./build/StartaEngine --distance 1 --smoke-test
```
