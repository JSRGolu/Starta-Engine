# Bhai ka Farmhouse

Start at the farmhouse gate, meet the three women marked in gold, and bring Bhai back to the mint marker. Walking onto a guest's tile records her invitation. Returning early keeps the round in progress. A successful homecoming opens a new neighbourhood after a short celebration.

| Control | Action |
| --- | --- |
| WASD or arrows | Walk continuously, including diagonally |
| Shift + movement | Sprint |
| Space | Jump over a yellow-and-black speed breaker while moving |
| R | Retry the current neighbourhood with three lives |
| 3 in the Starta launcher | Open Bhai ka Farmhouse |

The white dot is Bhai. Road pursuers patrol and chase on streets. The first town has four road beggars. Each new neighbourhood adds one more, and from level six Bishnoi joins them as a separate cross-country pursuer. All towns use the original 30–37 by 25–32 tile footprint. After 20 road beggars are on duty, extra beggars enter as off-screen relief patrols. Speed breakers span street crossings. Jump from either side or take a different lane. The camera stays level while Bhai is airborne. The farmhouse and guest tiles have protected areas. Getting caught costs one life and sends Bhai home with his invitations intact.

## Build and play

From the Starta Engine project root, run:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target BhaiKaFarmhouse FarmhouseTests --parallel
./build/BhaiKaFarmhouse
./build/FarmhouseTests
```

## Attraction campaign

The opening neighbourhood features **1 Bhuj stepwell**, **2 Imphal women's market**, and **3 Kerala boat landing**. Match the numbered HUD entries to the map. The guest waits at the publicly accessible side of each landmark. From level two, a seeded shuffle deals three places per neighbourhood and all 24 places appear once per eight-level rotation. Consecutive trios and recent road layouts are checked for repetition. Each launch starts a new campaign; R repeats the current level.

A seeded depth-first maze carves streets between town blocks. Some dead ends reconnect to create escape loops. After the landmark squares are placed, all six objective pairs must require at least two turns, and their shortest routes can add at most 32 tiles beyond Manhattan distance. Waterfronts reserve a bank and basin; markets, fields and stations have wider forecourts. Buildings and shopfronts are placed alongside accepted roads. The catalogue covers all 24 regional inspirations; venues share low-poly architectural families. These are fictional neighbourhoods.

Generation verifies physical routes after reserving the landmark footprints. Each guest must have two independent approaches to the farmhouse, sufficient travel distance and separation from the other guests. A headless copy then actually sprints, meets all three women and returns home with patrols active. It tries alternative visit orders, repairs unfair patrol placement, and regenerates rejected towns with the same selected trio. The next town is generated on a cancellable background task during play.

Bhai and the beggars share the PlayerCharacter world-space movement and collision implementation. Patrol waypoints guide their decisions, and physical proximity determines catches. The farmhouse, forest boundary, stable overhead camera, three lives and retained invitations carry over from the earlier edition.

Original Graph Grammar project copyright © 2026 Lokesh Vashisht. Its MIT license is included alongside this file.


## Character motion and sound

Bhai and both pursuer types turn into their direction of travel and swing opposite arms and legs. Stride follows actual distance travelled. Waiting characters breathe and look around, and guests occasionally wave. The overhead camera follows the gameplay position independently of the animated head and torso.

The soundtrack, guest laugh, beggar and Bishnoi catch effects, game-over cue and homecoming cue come from the Graph Grammar game's Audio directory. The bundled copies are 32 kHz PCM. A new quiet footstep alternates pitch at Bhai's foot contacts. CMake places the FarmhouseAudio folder beside both game executables. In the macOS app it lives inside Contents/Resources. The audio backend uses OpenAL (included with macOS, OpenAL development package required for Linux/Windows source builds).
