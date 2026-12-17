[Raycast Engine](../README.md) / Function reference

# Function reference

Include the appropriate header from `include/` to use a module. Functions marked *internal* are local to their source file. The game, benchmark, and optional frame comparison have separate entry points.

## Application and input

[main.c](../src/main.c) · [input.h](../include/input.h) · [input.c](../src/input.c)

| Function | Responsibility |
|---|---|
| `main(argc, args)` | Accepts zero or one map path. Loads the map, calls `runGame`, frees the map, and returns the exit status. |
| `runGame(map, spawn)` · internal | Creates the player, initializes SDL2, runs the loop, and releases the window resources. |
| `pollInput(mouseEnabled)` | Returns an `InputState` for the frame. Esc and window close events set `quitRequested`. |

## Map loading

[map.h](../include/map.h) · [map.c](../src/map.c) · [Map format](maps.md)

| Function | Responsibility |
|---|---|
| `mapLoad(path, spawn)` | Returns a new map or `NULL` on failure. Writes the starting position to `*spawn` only on success. |
| `mapDestroy(map)` | Releases the map. The caller must stop using the pointer. |
| `mapGetCell(map, x, y)` | Returns `MAP_OUTSIDE = -1` outside the map, `MAP_EMPTY = 0` in a passage, or a wall ID from 1 to 5. |
| `mapError(path, x, y, reason)` · internal | Prints a diagnostic to `stderr` and returns `false`. |
| `readMap(file, path, map, spawn)` · internal | Parses the stream, checks its dimensions and symbols, and records the cells and spawn. |
| `checkBorder(map, path)` · internal | Checks that walls enclose the entire perimeter. |

`Map` is opaque. Only the map module knows the dimensions and the layout of `cells[y][x]`. Callers pass coordinates in `x, y` order.

## Player and geometry

[vec2.h](../include/vec2.h) · [player.h](../include/player.h) · [player.c](../src/player.c) · [raycast.h](../include/raycast.h) · [raycast.c](../src/raycast.c)

| Function | Responsibility |
|---|---|
| `playerInit(player, map, spawn)` | Checks the spawn, stores the position, and sets the direction to `(-1, 0)`. Returns `false` if the player overlaps a wall. |
| `playerUpdate(player, map, input, deltaTime)` | Updates the player's direction and position in place. Time is measured in seconds. |
| `playerCameraPlane(player)` | Returns a perpendicular vector of length 0.66 for a unit view direction. |
| `canMove(map, x, y)` · internal | Checks the four corners of the player's bounding square. |
| `rotate(v, angle)` · internal | Returns a vector rotated by the given angle in radians. |
| `castRay(map, origin, direction)` | Finds the first nonempty cell and returns a `RayHit`. A zero direction yields an empty hit. |

`Vec2` stores two `double` coordinates. In `RayHit`, `mapX` and `mapY` identify the cell, `wallId` selects the material, `side` records the axis crossed, and `t` is the ray parameter. The renderer accepts only wall IDs 1–5 with positive `t`.

## Renderer and wall columns

[renderer.h](../include/renderer.h) · [renderer.c](../src/renderer.c) · [column.h](../include/column.h) · [column.c](../src/column.c) · [column_x86_64.S](../asm/column_x86_64.S)

| Function | Responsibility |
|---|---|
| `initWallTextures()` | Prepares the textures before the first frame. |
| `renderFrame(framebuffer, map, player, debugMode)` | Draws the sky, floor, and walls. A true debug flag prints selected ray hits. The game loop leaves it off. |
| `drawBackground(framebuffer)` · internal | Fills the top half with sky color and the bottom half with floor color. |
| `wallColor(wallId)` · internal | Selects a base color for procedural bricks. |
| `textureX(origin, rayDir, hit)` · internal | Computes the horizontal texture coordinate and applies any face-dependent flip. |
| `drawWallColumn(framebuffer, x, hit, texX)` · internal | Projects the wall, clips the visible rows, and chooses the drawing function. |
| `darken(color)` · inline | Halves each RGB component and forces full opacity. |
| `drawColumnC` / `drawColumnAsm` | Share the `ColumnFn` signature. C is always available. Assembly requires a supported build. |

### ColumnFn contract

```c
typedef void ColumnFn(uint32_t rows[][SCREEN_WIDTH], const Texture *tex, int x,
                      int count, int texX, int shaded, double texPos,
                      double step);
```

- `rows` points to the start of the first visible row. For positive `count`, the caller must supply at least that many writable rows.
- `x` must be in 0–639 and `texX` in 0–63. Every sampled `(int)texPos` must be in 0–63. Each iteration advances the position by `step`.
- Any nonzero `shaded` enables shading. A call with `count <= 0` writes nothing.

## Textures

[texture.h](../include/texture.h) · [texture.c](../src/texture.c)

| Function | Responsibility |
|---|---|
| `textureLoadBMP(out, path)` | Loads a texture. On failure it returns `false` and leaves `*out` unchanged. |
| `readBMP(file, tex)` · internal | Validates the header, reads bottom-up rows, and converts BGR to ARGB8888. |
| `read16(p)` / `read32(p)` · internal | Decode unsigned little-endian integers from two or four bytes. |

## Benchmarks

[bench_column.c](../tests/bench_column.c) · [Method and measurements](benchmarks.md)

| Function | Responsibility |
|---|---|
| `main(argc, argv)` | Builds a test texture and compares the results. With `--check` it exits before timing. |
| `checkColumns()` · internal | Checks boundary heights, screen edges, clipping, and shading. |
| `drawScene(draw, fb, offset, limit)` · internal | Generates 640 columns and calls the supplied implementation. |
| `measure(draw, limit, frames)` · internal | Returns average CPU time per pass in microseconds. |
| `compare(a, b)` · internal | Compares two `double` values for `qsort`. |
| `benchmark(limit, frames)` · internal | Alternates the implementations and reports median times and their ratio. |

The optional [frame comparison](benchmarks.md#2-count-assembly-calls-in-real-frames) has a separate `main` that calls `checkMap` for each level. `__wrap_drawColumnAsm` directs calls to C or counts and forwards them to the assembly implementation.
