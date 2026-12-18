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

On [revision 8cc3838](https://github.com/moon2lighttt/Raycast-Engine/commit/8cc38386486721ee57b053848da8daa65d0b53f6), the following experiment keeps the player at the spawn point and rotates the camera in one-degree steps. For each angle, it renders the frame twice. A linker wrapper sends assembly calls to C on the first pass, then counts and forwards them to assembly on the second. The comparison covers all 640 × 480 pixels, including the seven barrels on `level01.map` whenever they are visible. The table counts only wall calls on the second pass.

| Map | Assembly calls in the first frame | Assembly calls over one turn | Matching frames |
|---|---:|---:|---:|
| `level01.map` | 244 / 640 | 26,123 / 230,400 (11.34%) | 360 / 360 |
| `level02.map` | 0 / 640 | 15,072 / 230,400 (6.54%) | 360 / 360 |
| `panel.map` | 0 / 640 | 0 / 230,400 | 360 / 360 |
| `secret.map` | 0 / 640 | 0 / 230,400 | 360 / 360 |

Why zero calls on both small maps? For positive depth, $\lfloor480/t\rfloor\le32$ requires $t>480/33\approx14.55$. From either small map’s spawn, every ray hits a wall sooner. On `level02.map` the spawn faces a nearby pillar, but turning reveals longer sight lines. To see the assembly path in action, start on `level01.map` and look straight ahead. The fraction of calls differs from the fraction of time spent drawing them because short columns contain fewer pixels.

<details>
<summary>Reproduce the 1,440-frame comparison on Linux x86-64</summary>

This optional experiment uses GNU linker wrapping and runs separately from CTest. Run both blocks from the repository root. The first writes a temporary C source file inside `build/`. Keep both bundled BMP files in `assets/textures/` to reproduce the same scenes. The code checks for a missing barrel texture because the default map contains `B` markers.

```bash
mkdir -p build
cat > build/check_frames.c <<'END_C'
#include "column.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ColumnFn __real_drawColumnAsm;
static int useReference;
static int calls;
static Framebuffer reference, result;

void __wrap_drawColumnAsm(uint32_t rows[][SCREEN_WIDTH], const Texture *tex,
                          int x, int count, int texX, int shaded, double texPos,
                          double step) {
  if (useReference) {
    drawColumnC(rows, tex, x, count, texX, shaded, texPos, step);
  } else {
    ++calls;
    __real_drawColumnAsm(rows, tex, x, count, texX, shaded, texPos, step);
  }
}

static int checkMap(const char *path) {
  Player player;
  Vec2 spawn;
  Map *map = mapLoad(path, &spawn);
  if (!map || !playerInit(&player, map, spawn)) {
    if (map)
      mapDestroy(map);
    return EXIT_FAILURE;
  }

  if (mapBarrels(map)->count > 0 && !initBarrelTexture()) {
    fprintf(stderr, "%s: cannot load barrel.bmp\n", path);
    mapDestroy(map);
    return EXIT_FAILURE;
  }

  int total = 0;
  for (int angle = 0; angle < 360; ++angle) {
    double theta = angle * acos(-1.0) / 180.0;
    player.direction = (Vec2){-cos(theta), sin(theta)};
    useReference = 1;
    renderFrame(&reference, map, &player, false);
    calls = 0;
    useReference = 0;
    renderFrame(&result, map, &player, false);
    if (memcmp(&reference, &result, sizeof result) != 0) {
      fprintf(stderr, "%s: mismatch at %d degrees\n", path, angle);
      mapDestroy(map);
      return EXIT_FAILURE;
    }
    if (angle == 0)
      printf("%s: first frame %d/%d ASM\n", path, calls, SCREEN_WIDTH);
    total += calls;
  }
  printf("%s: 360 frames matched, %d/%d ASM\n", path, total, 360 * SCREEN_WIDTH);
  mapDestroy(map);
  return EXIT_SUCCESS;
}

int main(void) {
  initWallTextures();
  if (checkMap("assets/maps/level01.map") != EXIT_SUCCESS)
    return EXIT_FAILURE;
  if (checkMap("assets/maps/level02.map") != EXIT_SUCCESS)
    return EXIT_FAILURE;
  if (checkMap("assets/maps/panel.map") != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return checkMap("assets/maps/secret.map");
}
END_C
```

```bash
gcc -O2 -std=c11 -DRAYCAST_USE_ASM -Iinclude \
  build/check_frames.c src/column.c src/map.c src/player.c \
  src/raycast.c src/renderer.c src/texture.c asm/column_x86_64.S \
  -Wl,--wrap=drawColumnAsm -lm -o build/check_frames
./build/check_frames
```

</details>

## 3. Measure column drawing time

```bash
./build/bench_column
```

[`bench_column.c`](../tests/bench_column.c) measures CPU time with `clock()`. Each pass generates 640 columns with varying heights and texture coordinates. The benchmark calls each implementation directly across the entire range, including heights that the engine would normally send to C.

The test alternates the order of the implementations across nine samples. Each sample contains 1,200 passes for heights up to 32 or 100 passes for heights up to 480. The table reports the median time per pass for each implementation in **microseconds per 640 columns**.

The speed ratio is $S=T_C/T_{ASM}$. A value above 1 favors assembly. The timings include column setup and drawing. They exclude input, floor and ceiling casting, DDA traversal, sprite projection, depth tests and window presentation.

### Linux x86-64

Five consecutive runs on [revision bc2d273](https://github.com/moon2lighttt/Raycast-Engine/commit/bc2d2733313b12d3bfa4aed6967ae1cd54c695c5). The test environment reported an Intel Xeon Platinum 8573C. The Release build used GCC 14.2 and CMake 3.31.

| Run | C 1–32 | ASM 1–32 | S | C 1–480 | ASM 1–480 | S |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 19.06 | 17.56 | 1.085 | 345.86 | 346.72 | 0.998 |
| 2 | 17.65 | 14.43 | 1.223 | 361.04 | 337.49 | 1.070 |
| 3 | 24.17 | 19.03 | 1.270 | 393.51 | 411.83 | 0.956 |
| 4 | 18.94 | 14.99 | 1.263 | 401.90 | 421.60 | 0.953 |
| 5 | 20.28 | 18.09 | 1.121 | 411.31 | 451.20 | 0.912 |

The median of the five ratios was **1.223** for heights 1–32 and **0.956** for heights 1–480. The second range crossed 1 in one run, so a single measurement would give an incomplete picture.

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
