# Raycast Engine

<p align="center">
  <img src="docs/images/raycast-engine.webp"
       alt="Raycast Engine"
       width="500">
</p>

[Watch the demo](docs/media/Raycast-Engine-Demo.mp4)

A first-person software renderer written in **C11** with **SDL2**. The CPU draws a 640 × 480 scene from a text map. It casts rays through a grid for the walls, projects textures onto the floor and ceiling, and draws barrel sprites that can disappear behind corners. Barrels block movement, so you can walk around them or slide past their edges.

[Build and run](#build-and-run) · [Choose a map](#choose-a-map) · [Build a room](docs/maps.md) · [Trace a ray](docs/raycasting.md) · [Compare C and assembly](docs/benchmarks.md)

## Build and run

You need a C11 compiler, CMake and the SDL2 development files. On **Windows x64**, follow the [MSYS2 UCRT64 guide](docs/windows.md). On macOS and Linux, use the commands below with a single-configuration generator such as Ninja or Unix Makefiles.

| Platform                                             | Install dependencies                                 |
| ---------------------------------------------------- | ---------------------------------------------------- |
| macOS with Homebrew and the Xcode command line tools | `brew install cmake sdl2`                            |
| Debian or Ubuntu                                     | `sudo apt install build-essential cmake libsdl2-dev` |

```bash
git clone https://github.com/moon2lighttt/Raycast-Engine.git
cd Raycast-Engine
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
(cd build && ctest --output-on-failure)
./build/raycast-engine
```

Run the executable **from the repository root**. The engine looks for maps and textures relative to the current working directory. The default level needs [barrel.bmp](assets/textures/barrel.bmp). If [secret_panel.bmp](assets/textures/secret_panel.bmp) fails to load, the engine uses procedural brickwork for wall 5.

## Controls

| Input                                  | Action                  |
| -------------------------------------- | ----------------------- |
| `W` / `S`                              | Move forward / backward |
| `A` / `D`                              | Strafe left / right     |
| `←` / `→` or horizontal mouse movement | Turn                    |
| Hold either `Shift` key while moving   | Run                     |
| `Esc` or close the window              | Quit                    |

## Choose a map

The engine opens `level01.map` by default. Pass a map path as the only argument to start elsewhere.

```bash
./build/raycast-engine assets/maps/level02.map
```

| Map                                    | Size in cells | What to look for                                                                                                             |
| -------------------------------------- | ------------: | ---------------------------------------------------------------------------------------------------------------------------- |
| [level01.map](assets/maps/level01.map) |       24 × 24 | Seven barrels, blue brick pillars and a panel in the green wall. Turn slightly left at the start to face the nearest barrel. |
| [level02.map](assets/maps/level02.map) |       51 × 26 | Rows of red pillars near the spawn and a single panel in the blue corridor at the bottom of the map.                         |
| [panel.map](assets/maps/panel.map)     |        10 × 9 | Turn left by a quarter turn to see three adjacent panels.                                                                    |
| [secret.map](assets/maps/secret.map)   |        10 × 9 | Every wall uses the same BMP. Turn a corner to compare the shading on adjacent faces.                                        |

To try the collision shown at **00:13** in the demo, run `./build/raycast-engine tests/maps/barrels.map`. Hold `W` until the first barrel stops you, step right with `D` and continue forward. The demo uses scripted input and adds a map and key display alongside the engine's output.

Edit a map and restart the program to try a new layout. The [map guide](docs/maps.md) includes a room with two barrels and an example of a [loader diagnostic](docs/maps.md#read-a-diagnostic).

## How a frame takes shape

1. **Floor and ceiling.** Each horizontal scanline gives the world coordinates for one row of stone tiles and the matching row of wooden boards above it.
2. **Walls.** A Digital Differential Analyzer (DDA) steps through the grid for each screen column. The renderer draws a vertical texture strip and saves the wall depth.
3. **Sprites.** The renderer draws barrels from far to near. A depth test hides the parts behind walls. Transparent pixels leave the scene underneath visible.

SDL2 presents the completed framebuffer. To follow the calculations, [trace column 120](docs/raycasting.md) on `panel.map`, [calculate the color of pixel (120, 190)](docs/rendering.md#select-texture-rows), or [see how a wall hides half a barrel](docs/sprites.md).

## Optional x86-64 assembly

On x86-64 Linux and macOS, the default build uses [assembly](asm/column_x86_64.S) for wall columns up to 32 pixels tall and C for taller columns. Native ARM64 and Windows builds use C for all columns. The floor, ceiling and sprites always use C.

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

On Apple Silicon, you can [run the standalone benchmark under Rosetta](docs/assembly.md#apple-silicon).

## Documentation

| Guide                                | What it covers                                                         |
| ------------------------------------ | ---------------------------------------------------------------------- |
| [Windows](docs/windows.md)           | Install the toolchain, build, run tests and resolve DLL errors         |
| [Maps](docs/maps.md)                 | Create a room, place barrels and interpret loader errors               |
| [Textures](docs/textures.md)         | Generate surfaces and prepare 24-bit BMPs with a transparency key      |
| [Architecture](docs/architecture.md) | Follow the game loop, movement checks and resource lifetimes           |
| [Raycasting](docs/raycasting.md)     | Trace a ray through seven grid crossings and calculate depth           |
| [Rendering](docs/rendering.md)       | Project horizontal surfaces and sample a wall column                   |
| [Sprites](docs/sprites.md)           | Place a billboard on the floor and check it against the depth buffer   |
| [Assembly](docs/assembly.md)         | Understand target selection, the calling convention and the inner loop |
| [Benchmarks](docs/benchmarks.md)     | Compare pixels on four maps and interpret column timings               |
| [Function reference](docs/api.md)    | Look up public interfaces and internal helpers                         |

## Credits and license

The renderer follows Lode Vandevenne’s tutorials on [raycasting](https://lodev.org/cgtutor/raycasting.html), [floor and ceiling casting](https://lodev.org/cgtutor/raycasting2.html) and [sprites](https://lodev.org/cgtutor/raycasting3.html). The linked tutorial diagrams belong to Lode Vandevenne. The [MIT license](LICENSE) covers the project code.
