# Raycast Engine

A first-person software renderer written in **C11**. The engine casts one ray per screen column through a 2D grid, finds the first wall, and draws a vertical strip of its texture. A 24 × 24 text file is enough to build the main level.

[Trace a ray by hand](docs/raycasting.md) · [Build a room](docs/maps.md) · [Compare C and assembly](docs/benchmarks.md) · [Function reference](docs/api.md)

## Build and run

You need a C11 compiler, CMake, and the SDL2 development files, including the SDL2 CMake configuration. The commands below assume a single-configuration generator such as Ninja or Unix Makefiles.

| Platform | Install dependencies |
|---|---|
| macOS with Homebrew and the Xcode command line tools | `brew install cmake sdl2` |
| Debian or Ubuntu | `sudo apt install build-essential cmake libsdl2-dev` |

```bash
git clone https://github.com/moon2lighttt/Raycast-Engine.git
cd Raycast-Engine
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/raycast-engine
```

Run the executable **from the repository root**. The engine resolves the default map and the BMP texture relative to the working directory. The Linux x86-64 build was tested with GCC 14.2, CMake 3.31, and SDL2 2.32.

## Try the included maps

| Command | What to look for |
|---|---|
| `./build/raycast-engine` | Explore the long corridor in `level01.map`. Distant walls produce short columns. |
| `./build/raycast-engine assets/maps/panel.map` | Turn left by a quarter turn to see the BMP texture across three adjacent wall tiles. |
| `./build/raycast-engine assets/maps/error.map` | The loader reports a duplicate spawn at line 2, column 3 and exits with an error. |

## Controls

| Input | Action |
|---|---|
| `W` / `S` | Move forward / backward |
| `A` / `D` | Strafe left / right |
| `←` / `→` or horizontal mouse movement | Turn |
| Hold either `Shift` key while moving | Run |
| `Esc` or close the window | Quit |

## How a frame takes shape

The CPU fills a 640 × 480 ARGB8888 framebuffer. A grid traversal algorithm called DDA finds each wall hit. The renderer projects the wall onto the screen, samples a 64 × 64 texture, and shades faces according to their orientation. SDL2 handles input, timing, and presentation.

At the starting position on `panel.map`, the ray for **column 120** crosses seven grid boundaries and hits a red wall. The wall occupies rows 187 through 292. Follow the [seven crossings](docs/raycasting.md) and [calculate the color of pixel (120, 190)](docs/rendering.md).

[Two rays meeting walls on a grid](https://lodev.org/cgtutor/images/raycastgrid.gif) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#The_Basic_Idea_)

## Optional x86-64 assembly

On x86-64 Linux and macOS, the default build uses [assembly](asm/column_x86_64.S) for wall columns up to 32 pixels tall and C for taller columns. Native ARM64 and Windows builds use C for all columns.

If CMake prints `Wall columns: C + x86-64 ASM`, run the equivalence test and the benchmark from the repository root.

```bash
(cd build && ctest --output-on-failure)
./build/bench_column
```

To force the C implementation, use a separate build directory.

```bash
cmake -S . -B build/c-only -DCMAKE_BUILD_TYPE=Release -DRAYCAST_USE_ASM=OFF
cmake --build build/c-only --parallel
./build/c-only/raycast-engine
```

On Apple Silicon, you can [run the standalone benchmark under Rosetta](docs/assembly.md#apple-silicon). The [measurements](docs/benchmarks.md) show how the results vary with the platform and the height of the columns.

## Documentation

| Guide | What it covers |
|---|---|
| [Architecture](docs/architecture.md) | The game loop, movement, collision detection, and memory ownership |
| [Raycasting](docs/raycasting.md) | Camera geometry, DDA, and perpendicular depth |
| [Rendering](docs/rendering.md) | Wall projection, clipping, and texture coordinates |
| [Maps](docs/maps.md) | File format, a playable example, and loader diagnostics |
| [Textures](docs/textures.md) | Procedural brickwork, BMP decoding, and pixel formats |
| [Assembly](docs/assembly.md) | Build selection, calling convention, and the inner loop |
| [Benchmarks](docs/benchmarks.md) | Pixel comparisons, timings, and limits of the measurements |
| [Function reference](docs/api.md) | Public interfaces, helper functions, and data contracts |

## Credits and license

The raycasting approach follows [Lode Vandevenne’s Computer Graphics Tutorial](https://lodev.org/cgtutor/raycasting.html). The [MIT license](LICENSE) covers the project code. The linked diagrams belong to Lode Vandevenne.
