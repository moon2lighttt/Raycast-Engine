# Raycast Engine

<p align="center">
    <img src="docs/images/raycast-engine.webp" alt="Raycast Engine" width="500">
</p>

<p align="center">
  <a href="docs/media/Raycast-Engine-Demo.mp4">
    Watch the gameplay demo (1:30, MP4)
  </a>
</p>

Raycast Engine is a first-person software renderer written in **C11**. It turns a text map into a 640 × 480 scene on the CPU. SDL2 handles input and displays the finished frame. An optional x86-64 assembly routine draws short wall columns.

<p align="left">
  <a href="docs/media/Raycast-Engine-Demo.mp4">
    Watch the gameplay demo (1:30, MP4)
  </a>
</p>

The video shows a continuous run through `level01.map` on macOS. Watch the player approach a barrel at **0:07**, enter the room with three barrels at **0:35** and find the custom wall panel at **1:01**.

[Build and run](#build-and-run) · [Windows setup](docs/windows.md) · [Controls](#controls) · [Maps](#choose-a-map) · [Tests](#tests-and-benchmarks) · [Documentation](#documentation)

## Build and run

For **Windows x64**, follow the [MSYS2 UCRT64 guide](docs/windows.md). The Windows build has been cross-compiled. A native Windows run is still unverified.

On macOS or Linux, install Git, a C11 compiler, CMake and the SDL2 development files. The commands below use a single-configuration generator such as Unix Makefiles or Ninja.

| Platform                                         | Install dependencies                                     |
| ------------------------------------------------ | -------------------------------------------------------- |
| macOS with Homebrew and Xcode Command Line Tools | `brew install cmake sdl2`                                |
| Debian or Ubuntu                                 | `sudo apt install git build-essential cmake libsdl2-dev` |

```bash
git clone https://github.com/moon2lighttt/Raycast-Engine.git
cd Raycast-Engine
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/raycast-engine
```

Run the executable **from the repository root**. The map and texture paths are relative to the current working directory. Maps with barrels require [barrel.bmp](assets/textures/barrel.bmp). If [secret_panel.bmp](assets/textures/secret_panel.bmp) fails to load, the engine uses generated bricks for wall 5.

## Controls

| Input                                  | Action                  |
| -------------------------------------- | ----------------------- |
| `W` / `S`                              | Move forward / backward |
| `A` / `D`                              | Strafe left / right     |
| `←` / `→` or horizontal mouse movement | Turn                    |
| Hold either `Shift` key while moving   | Run                     |
| `Esc` or close the window              | Quit                    |

## Choose a map

Run `./build/raycast-engine` to open the first level. To start elsewhere, pass one map path.

```bash
./build/raycast-engine assets/maps/level02.map
```

| Map                                    |    Size | What to try                                                                                           |
| -------------------------------------- | ------: | ----------------------------------------------------------------------------------------------------- |
| [level01.map](assets/maps/level01.map) | 24 × 24 | Turn slightly left to face the nearest of seven barrels. Walk around it and explore the blue pillars. |
| [level02.map](assets/maps/level02.map) | 51 × 26 | Walk past the red pillars and look down the long corridors.                                           |
| [secret.map](assets/maps/secret.map)   |  10 × 9 | Compare the shading on two perpendicular walls with the same texture.                                 |
| [barrels.map](tests/maps/barrels.map)  |  12 × 9 | Try the collision test room described below.                                                          |

Run `./build/raycast-engine tests/maps/barrels.map`. Hold `W` until the barrel stops you. Release `W`, step right with `D` and walk forward again. The green wall hides part of the second barrel until you move sideways.

To create your own level, [edit a copy of the test room](docs/maps.md#a-playable-example) and restart the program. [error.map](assets/maps/error.map) deliberately contains two player spawns to demonstrate [loader diagnostics](docs/maps.md#read-a-diagnostic).

## How a frame takes shape

1. **Floor and ceiling.** Each horizontal scanline gives the world coordinates for one row of stone tiles and the matching row of wooden boards above it.
2. **Walls.** A Digital Differential Analyzer (DDA) steps through the grid for each screen column. The renderer draws a vertical texture strip and saves the wall depth.
3. **Sprites.** The renderer draws barrels from far to near. A depth test hides the parts behind walls. Transparent pixels leave the scene underneath visible.

SDL2 presents the completed framebuffer. To follow the calculations, [trace column 120](docs/raycasting.md) on [secret.map](assets/maps/secret.map), [calculate the color of pixel (120, 190)](docs/rendering.md#select-texture-rows), or [see how a wall hides half a barrel](docs/sprites.md).

## Tests and benchmarks

Run the automated checks after building. They do not open a window.

```bash
(cd build && ctest --output-on-failure)
```

| Test                                       | When it runs         | What it checks                                                                      |
| ------------------------------------------ | -------------------- | ----------------------------------------------------------------------------------- |
| [barrel_collision](tests/test_collision.c) | Every build          | Spawn clearance, running, sliding, grazing contact and the wall ray behind a barrel |
| [column_equivalence](tests/bench_column.c) | Builds with assembly | C and assembly write identical pixels for clipped, shaded and boundary cases        |

On x86-64 Linux and macOS, the default build uses assembly for wall columns up to 32 pixels tall and C for taller columns. Native ARM64 and Windows targets use C for every column. The floor, ceiling and sprites always use C.

If CMake prints `Wall columns: C + x86-64 ASM`, run `./build/bench_column` for timings. The [benchmark guide](docs/benchmarks.md) also explains how to compare 1,440 complete frames on Linux. On Apple Silicon, you can [run the standalone benchmark under Rosetta](docs/assembly.md#apple-silicon).

To force C on a supported x86-64 target, use a separate build directory.

```bash
cmake -S . -B build/c-only -DCMAKE_BUILD_TYPE=Release -DRAYCAST_USE_ASM=OFF
cmake --build build/c-only --parallel
(cd build/c-only && ctest --output-on-failure)
./build/c-only/raycast-engine
```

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
