# Paseo · Avatar Crowd Simulator

How much animation work can a crowded plaza skip while keeping nearby walkers smooth?

[Launch Interactive Demo](https://lil8trap.github.io/paseo/Paseo.html) · [C++ Engine Source Code](https://github.com/lil8trap/paseo/tree/main/src)

Paseo runs up to 1,000 articulated walkers in a 3D city square. A C++20 engine handles movement, visibility, pose sampling and instance transforms. The interactive viewer runs that engine as WebAssembly and draws the scene with WebGL 2.

![A frame from Paseo showing walkers around the plaza fountain](docs/plaza.png)

## Try it in a minute

Download the project, extract it, then open **Paseo.html** in a browser with WebGL 2 enabled. The file includes the compiled engine, shaders, control panel and font. It runs locally without a server or a package install.

1. Drag to orbit. Scroll to zoom. Select a walker to follow them. Select the tracking label to release the camera.
2. Switch on **Color by rate**. Nearby shirts turn green, middle-distance shirts turn blue and distant shirts turn orange. Move the camera to watch the groups change.
3. Switch between **Full rate** and **Adaptive**. Both modes advance the same movement at 60 ticks per simulated second.
4. Set the population to **1,000**, leave **Frustum culling** on and press **Compare modes**. The comparison uses a repeatable camera route. Select **Save CSV** to inspect individual ticks.

If your device requests reduced motion, the simulation starts paused. Press the play button to begin. Press **?** for controls.

| Control | Action |
| --- | --- |
| Space / R | Pause or resume / restart walkers |
| 1 / 2 / 3 | Plaza / street / aerial camera |
| Shift-drag or right-drag | Pan the camera |
| Pinch, wheel or + / − | Change viewing distance |
| Home / Escape | Reset camera / stop following a walker |
| A / C | Switch animation policy / toggle shirt colors |
| B / H | Run comparison / hide or restore controls |

## Results from the included experiment

The fixed route advances through 45 warm-up ticks and 360 measured ticks with seed 7123, a 16∶9 camera and culling enabled. Both modes use the same positions and camera for each tick. The rows below show a native Linux x86-64 run built with GCC 14.2 at `-O3`.

| Walkers | Full samples per tick | Adaptive samples per tick | Samples saved |
| ---: | ---: | ---: | ---: |
| 100 | 51.6 | 18.8 | 63.6% |
| 360 | 179.8 | 62.2 | 65.4% |
| 1,000 | 511.0 | 173.4 | 66.1% |

The 1,000-walker test found identical transforms for the nearby joints on every measured tick. The largest observed difference in the other tiers was about 15 mm in the rig's local coordinate system. A separate check of the embedded WebAssembly build counted 183,956 full-rate and 62,421 adaptive samples over those 360 ticks.

A pose sample evaluates the entire walk cycle for one avatar. The savings count these evaluations. The timing measurement includes camera visibility checks, animation, cache updates and blending. It excludes walking, instance assembly, draw calls and GPU work. FPS also depends on hardware and scene complexity. Use the live monitor and a local benchmark to check both effects.

## Run the C++ project

Use a C++20 compiler and Make. On macOS, install Apple's Command Line Tools if needed. In Finder, open the extracted Paseo folder in Terminal. The working directory should contain this README and the Makefile.

```sh
make test
make bench
./build/paseo_bench --count 1000 --csv build/results.csv
./build/paseo_bench --count 1000 --no-cull
```

The native targets provide a command-line benchmark and tests. The interactive graphics run in the included viewer. CMake is an alternative build route.

```sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --parallel
ctest --test-dir build/cmake --output-on-failure
```

## How the engine works

- **Movement** uses a fixed time step. Walkers drift between alternating circular lanes, steer around planters and separate from their neighbours using a spatial grid. A fixed seed makes a run repeatable within a build.
- **Visibility** tests a bounding sphere against six camera planes. Offscreen walkers keep moving. Their pose caches refresh when they return.
- **Animation** uses a procedural 12-transform hierarchy. The shoulder follows the torso, the forearm follows the upper arm, and knee rotation affects the foot. The rig shifts vertically to place the lowest shoe corner on the ground.
- **Adaptive sampling** keeps full updates within 9 m. From 9 to 18 m it samples every other tick. At 18 m or beyond it samples every fourth tick. Each walker has an offset so updates are spread over time. The periodic gait permits one key of look-ahead. Linear interpolation fills intermediate ticks.
- **Rendering** batches repeated meshes by shape. Each instance takes 64 bytes for its transform, color and material. A directional depth pass supplies filtered shadows. The ground shader generates the tile pattern and the fountain uses a parametric trefoil mesh.

For a guided code exercise, see [First experiment](docs/experiment.md).

## Rebuild the interactive viewer

Only needed after changing the engine or viewer. The build script uses Python 3 and Zig 0.13.0 as a C++ cross-compiler. If that Zig version is on your PATH, run `make web`. A local toolchain can also be installed in a Python virtual environment.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install ziglang==0.13.0
make web ZIG="$(.venv/bin/python -c 'import pathlib, ziglang; print(pathlib.Path(ziglang.__file__).parent / "zig")')"
```

Reopen **Paseo.html** after rebuilding. To test the embedded binary with Node.js, run `node tests/check_viewer.mjs`. The viewer requires no network access. The bundled DM Sans font comes with its [SIL Open Font License](viewer/DM-Sans-OFL.txt).

## Current limits

This is an experiment in animation scheduling with an original, rigid-part character rig. The steering model can allow shoulder overlap or foot sliding in dense crowds. Linear matrix blending can slightly shorten a limb axis between distant samples. The test suite checks this effect over a range of walking speeds. Very slow display frames trigger a 12-tick catch-up limit, so the scene can slow down under heavy load.
