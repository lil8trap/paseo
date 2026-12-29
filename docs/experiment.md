# First experiment · How far should full-rate animation reach?

Start in [src/crowd.hpp](../src/crowd.hpp). Search for `nearLimit` and `middleLimit`. The values are distances in metres from the camera to the centre of the walker.

## 1. Measure the original behaviour

Run these commands from the project root.

```sh
make test
make bench
./build/paseo_bench --count 1000 --csv build/original.csv
```

Read the two lines for 1,000 walkers. Record the mean samples per tick and the p95 animation time. If you have time, run the same command five times and compare the medians. The camera follows the same path on each run.

## 2. Make one change

Change `nearLimit` from `9.f` to `12.f` and keep `middleLimit` at `18.f`. Predict how the sample count will change. Rebuild the native benchmark.

```sh
make build/paseo_bench
./build/paseo_bench --count 1000 --csv build/wider.csv
```

The original threshold test places a walker exactly 9 m away. It should now fail because that walker belongs to the closest group. Once you decide to retain the new setting, adapt the boundary test to exercise points just inside and exactly on the new thresholds. Rebuild the viewer and update the help text if you publish a changed policy. Restore the default before running the original test suite again.

## 3. Check what the result means

- How much did the number of full skeleton evaluations change?
- Did the difference move the p95 CPU time in the same direction?
- Which movement errors could remain even when the nearby joint differences are zero?
- Would a sudden player-controlled jump still permit the same look-ahead technique?

The fixed route evaluates both modes on one shared movement simulation. Their separate caches persist across ticks. Evaluation order alternates to reduce order bias. The native timer uses a monotonic clock. The browser timer has coarser resolution and may round individual ticks to zero.

## Code map

| File | What to inspect |
| --- | --- |
| [crowd.hpp](../src/crowd.hpp) | World movement, grid, visibility policy and camera route |
| [math.hpp](../src/math.hpp) | Frames, projections and frustum tests |
| [rig.hpp](../src/rig.hpp) | Forward kinematics and the two-key animation cache |
| [scene.hpp](../src/scene.hpp) | Instance layout and draw list capacity |
| [avatars.cpp](../src/avatars.cpp) and [plaza.cpp](../src/plaza.cpp) | Character parts, trees, buildings and fountain |
| [bench.cpp](../src/bench.cpp) | Paired native timing and CSV output |
| [bridge.cpp](../src/bridge.cpp) | C++ entry points exported to WebAssembly |
| [renderer.js](../viewer/renderer.js) and [mesh.js](../viewer/mesh.js) | GPU buffers, shaders and mesh generation |
| [player.js](../viewer/player.js) | Browser playback, camera interaction, metrics and comparison |
| [engine_tests.cpp](../tests/engine_tests.cpp) | Repeatability, cache behaviour and geometric checks |
