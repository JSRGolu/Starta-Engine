# Reusable scene engine verification

Apple Silicon macOS, SFML 2.6.2 and a core-profile OpenGL window. Release and Clang ASan/UBSan ran the same three headless suites. Each sample ran twice for 300 input frames plus interaction, restart and disposal checks. The pickup tests move the player to each remaining collectible to exercise the real trigger and victory paths. The original movement and streaming stress tests also ran.

The tutorial was compiled from a separate CMake project using add_subdirectory and linking only StartaEngineLib. Windows and Linux builds were not exercised.

## Sanitizer output

```text
Internal ctest changing into directory: /tmp/starta-sdk-san
UpdateCTestConfiguration  from :/tmp/starta-sdk-san/DartConfiguration.tcl
UpdateCTestConfiguration  from :/tmp/starta-sdk-san/DartConfiguration.tcl
Test project /tmp/starta-sdk-san
Constructing a list of tests
Done constructing a list of tests
Updating test list for fixtures
Added 0 tests to meet fixture requirements
Checking test dependency graph...
Checking test dependency graph end
test 1
    Start 1: StartaDeterminism

1: Test command: /tmp/starta-sdk-san/StartaTests
1: Working Directory: /tmp/starta-sdk-san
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
1/3 Test #1: StartaDeterminism ................   Passed    0.17 sec
test 2
    Start 2: StartaSimulation

2: Test command: /tmp/starta-sdk-san/StartaSimulationTests
2: Working Directory: /tmp/starta-sdk-san
2: Test timeout computed to be: 10000000
2: PASS run 1: WASD/arrows, sprint, jump, pitch extremes, +12/-12 chunks, seams, R/T/F, 560 box spawns
2: PASS run 2: WASD/arrows, sprint, jump, pitch extremes, +12/-12 chunks, seams, R/T/F, 560 box spawns
2: PASS run 3: WASD/arrows, sprint, jump, pitch extremes, +12/-12 chunks, seams, R/T/F, 560 box spawns
2: PASS queue/pool bounds, borrowed chunks, lattice and coordinate guards
2/3 Test #2: StartaSimulation .................   Passed    0.71 sec
test 3
    Start 3: StartaScenes

3: Test command: /tmp/starta-sdk-san/StartaSceneTests
3: Working Directory: /tmp/starta-sdk-san
3: Test timeout computed to be: 10000000
3: PASS lifecycle, collision and trigger re-entry, reset, three ray shapes and camera projection
3: PASS EXPLORER 300 movement frames, jump, picking and win
3: PASS ARENA 300 movement frames, jump, picking and win
3: PASS EXPLORER 300 movement frames, jump, picking and win
3: PASS ARENA 300 movement frames, jump, picking and win
3: PASS arena shield damage, loss and contact cooldown
3: PASS repeated scene disposal with outstanding stream jobs
3/3 Test #3: StartaScenes .....................   Passed    0.40 sec

100% tests passed, 0 tests failed out of 3

Total Test time (real) =   1.28 sec
```

## Native input, rendering and heap checks

```text
PASS native scene host: 90 rendered frames, two scene transitions, GL_NO_ERROR
PASS driver queries: 0 live engine VAOs, VBOs, shaders or programs after 54 tile uploads, four game scene loads and shutdown
PASS native window: Space, WASD, four arrows, held frames, Shift, release and Escape
PASS native game host: capture, held W, sprint, jump, Escape, arena D, selection and restart
PASS: 300 idle frames, 300 off-center samples; unlock and recapture passed
OpenGL 4.1 Metal - 91.7, 9 GPU tiles, box/flight/epoch/regeneration and framebuffer OK
Process 6437: 0 leaks for 0 total leaked bytes.
Process 6138: 0 leaks for 0 total leaked bytes.
Process 6139: 0 leaks for 0 total leaked bytes.
Process 6154: 379 leaks for 24016 total leaked bytes.
```

Heap scan order is scene tests, determinism tests, simulation tests and graphical launcher. Apple’s leaks tool reports AppIntents/LinkServices NSXPCConnection cycles in the GUI process. The previous minimal SFML window control reproduced that stack. The headless processes reached zero reported leaks; driver queries independently found zero live engine-owned GL handles. The graphical process as a whole did not reach zero reported leaks.

The source archive includes complete test logs. The README contains the build commands, public API contracts and game-making tutorial.
