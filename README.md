# Starta Engine Test

Starta Engine Test is a collection of three playable 3D games built on **Starta Engine Core** to exercise the engine across different gameplay and camera styles.

- **Relic Explorer** — Explore a procedurally generated triplanar-textured world in first person (two shadow cascades, PBR relics, bloom) and collect hidden relics.
- **Orbit Arena** — Collect glowing metallic orbs in a top-down PBR arena (bloom, SSAO, raycast aiming) while dodging red patrol drones.
- **Bhai ka Farmhouse** — Navigate a procedurally generated Indian-inspired town maze (SSAO, bloom beacon, animated characters, Graph Grammar audio), invite three guests, and return home.

## Run the packaged macOS Apple Silicon (arm64) builds

Latest **version 0.2** builds (linked against the upgraded Starta Engine Core with HDR, MSAA 4×, PBR materials, bloom, SSAO, and cascaded shadows) are in [`bin/version 0.2/`](bin/version%200.2/):

- Double-click **`bin/version 0.2/StartaEngine.app`** (or run `./bin/version\ 0.2/StartaEngine`) and press **1**, **2**, or **3** to select a game in the order listed above.
- Double-click **`bin/version 0.2/Bhai ka Farmhouse.app`** for standalone Bhai ka Farmhouse, or **`bin/version 0.2/StartaWorldDemo.app`** for the procedural world sandbox.
- Press **F3** for live CPU/GPU stats, **Shift+F3** to cycle render scale (`100/85/75/50%`), **F4** to cycle anti-aliasing (`OFF/MSAA 2X/MSAA 4X/FXAA`), and **R** to restart.

Older pre-Core-upgrade snapshots remain untouched in `bin/macos-arm64/`.

## Build from source

This repository consumes `Starta Engine Core` via CMake `add_subdirectory` (defaulting to `../Starta Engine Core`, or pass `-DSTARTA_CORE_DIR=/path/to/Starta Engine Core`).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
