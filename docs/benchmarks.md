[Raycast Engine](../README.md) / Benchmarks

# When does x86-64 assembly help?

Assembly was faster for heights 1–32 in all five Linux x86-64 runs below. For heights 1–480, the winner varied between runs. Under Rosetta, C was faster in both ranges in the recorded run. Treat the threshold of 32 in [`column.h`](../include/column.h) as a choice to retest on each target.

The two checks below answer different questions. The first compares wall columns in isolation. The second runs the complete renderer, including the floor, ceiling and any barrel sprites, while switching only the wall drawing routine.

## 1. Check pixel equivalence

From the repository root on x86-64 Linux or macOS with SDL2 installed, run the following commands.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRAYCAST_USE_ASM=ON
cmake --build build --parallel
(cd build && ctest --output-on-failure)
./build/bench_column --check
```

Expect `C and ASM outputs match.` If CMake prints `Wall columns: C`, it skips the `bench_column` target and the `column_equivalence` test. Apple Silicon users can [build the test separately under Rosetta](assembly.md#apple-silicon).

[`checkColumns`](../tests/bench_column.c) tests 16 heights with shading on and off, including 0, 31, 32, 33, and 480. The cases alternate between the left and right screen edges. One case simulates a wall clipped at both ends. Comparing the complete buffers also catches stray writes to neighboring pixels inside the buffer. A final check compares a synthetic scene of 640 columns.

## 2. Count assembly calls in real frames

The [comparison program](../tests/check_frames.c) keeps the player at the spawn point and rotates the camera in one-degree steps. For each angle, it renders the frame twice. A linker wrapper sends assembly calls to C on the first pass, then counts and forwards them to assembly on the second. The comparison covers all 640 × 480 pixels, including any visible barrels. The table counts only wall calls on the second pass.

These results use the maps and textures from [revision 695a1de](https://github.com/moon2lighttt/Raycast-Engine/commit/695a1de36ebdf4e6bc2e15e74177bc1029cfe332). The fourth scene below is the collision test room.

| Map | Assembly calls in the first frame | Assembly calls over one turn | Matching frames |
|---|---:|---:|---:|
| `level01.map` | 244 / 640 | 26,123 / 230,400 (11.34%) | 360 / 360 |
| `level02.map` | 0 / 640 | 15,072 / 230,400 (6.54%) | 360 / 360 |
| `secret.map` | 0 / 640 | 0 / 230,400 | 360 / 360 |
| `barrels.map` | 0 / 640 | 0 / 230,400 | 360 / 360 |

Why zero calls on both small maps? For positive depth, $\lfloor480/t\rfloor\le32$ requires $t>480/33\approx14.55$. From either small map’s spawn, every ray hits a wall sooner. On `level02.map` the spawn faces a nearby pillar, but turning reveals longer sight lines. To see the assembly path in action, start on `level01.map` and look straight ahead. The fraction of calls differs from the fraction of time spent drawing them because short columns contain fewer pixels.

### Reproduce the comparison

Use Linux x86-64 with GCC and a linker that supports GNU `--wrap`. Run from the repository root with both bundled BMP files in place. This optional check runs separately from CTest and needs no SDL window.

```bash
mkdir -p build
gcc -O2 -std=c11 -DRAYCAST_USE_ASM -Iinclude \
  tests/check_frames.c src/column.c src/map.c src/player.c \
  src/raycast.c src/renderer.c src/texture.c asm/column_x86_64.S \
  -Wl,--wrap=drawColumnAsm -lm -o build/check_frames
./build/check_frames
```

Each map should report `360 frames matched`. The program stops at the first mismatch and prints the map and angle.

## 3. Measure column drawing time

```bash
./build/bench_column
```

[`bench_column.c`](../tests/bench_column.c) measures CPU time with `clock()`. Each pass generates 640 columns with varying heights and texture coordinates. The benchmark calls each implementation directly across the entire range, including heights that the engine would normally send to C.

The test alternates the order of the implementations across nine samples. Each sample contains 1,200 passes for heights up to 32 or 100 passes for heights up to 480. The table reports the median time per pass for each implementation in **microseconds per 640 columns**.

The speed ratio is $S=T_C/T_{ASM}$. A value above 1 favors assembly. The timings include column setup and drawing. They exclude input, floor and ceiling casting, DDA traversal, sprite projection, depth tests and window presentation.

### Linux x86-64

Five consecutive runs on [revision 695a1de](https://github.com/moon2lighttt/Raycast-Engine/commit/695a1de36ebdf4e6bc2e15e74177bc1029cfe332) in a Linux x86-64 environment reporting an AMD EPYC 9V74 processor. The Release build used GCC 14.2 and CMake 3.31.

| Run | C 1–32 | ASM 1–32 | S | C 1–480 | ASM 1–480 | S |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 13.81 | 12.10 | 1.141 | 140.41 | 143.75 | 0.977 |
| 2 | 14.49 | 12.10 | 1.198 | 144.36 | 144.55 | 0.999 |
| 3 | 14.25 | 12.56 | 1.134 | 135.77 | 135.35 | 1.003 |
| 4 | 14.00 | 12.39 | 1.130 | 137.73 | 145.99 | 0.943 |
| 5 | 13.84 | 12.46 | 1.110 | 146.77 | 144.82 | 1.013 |

The median of the five ratios was **1.134** for heights 1–32 and **0.999** for heights 1–480. The second range produced two runs above 1 and three below it.

### macOS on Apple Silicon

One standalone x86-64 benchmark run under Rosetta 2, compiled with Clang `-O3`.

| Heights | C (µs) | ASM (µs) | S |
|---|---:|---:|---:|
| 1–32 | 13.45 | 18.74 | 0.718 |
| 1–480 | 227.54 | 263.74 | 0.863 |

Rosetta translates both x86-64 implementations. The native ARM64 game uses C. The systems differ in processor, compiler, and execution environment, so these results cannot isolate the cost of translation.

## 4. Interpret the results

The benchmark measures the cost of drawing columns. It cannot establish an FPS improvement for the entire game. To measure the effect on frame time, replay the same camera path in both builds and time `renderFrame`. The 1,440-frame test above checks output equivalence and counts calls without timing the renderer.

[Assembly guide](assembly.md) · [Build and run](../README.md#build-and-run)
