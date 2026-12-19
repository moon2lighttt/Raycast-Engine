[Raycast Engine](../README.md) / Windows

# Build and run on Windows x64

> [!NOTE]
> The engine and the collision test have been cross-compiled for Windows x64. Neither executable has been tested on a native Windows system.

Use the **MSYS2 UCRT64** terminal for all commands on this page. The build produces a native Windows executable. The [assembly routine](assembly.md) follows the System V x86-64 calling convention, so Windows builds use the C implementation for every wall column.

## 1. Install the toolchain

Install [MSYS2](https://www.msys2.org/) and open **MSYS2 UCRT64** from the Start menu. Check the environment and [update the packages](https://www.msys2.org/docs/updating/).

```bash
echo "$MSYSTEM"
pacman -Suy
```

The first command should print `UCRT64`. If the update asks to close the terminal, reopen **MSYS2 UCRT64** and run `pacman -Suy` again. Then install Git, GCC, [CMake and Ninja](https://www.msys2.org/docs/cmake/) and the [SDL2 compatibility package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-sdl2-compat).

```bash
pacman -S --needed git \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-sdl2-compat
```

The compatibility package provides the SDL2 headers, CMake configuration and runtime backed by SDL3. Pacman installs its dependencies.

## 2. Build from the repository root

If you already have the source, change into the directory containing `CMakeLists.txt` and skip the clone step.

```bash
git clone https://github.com/moon2lighttt/Raycast-Engine.git
cd Raycast-Engine
```

```bash
cmake -S . -B build/win -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/win --parallel
ctest --test-dir build/win --output-on-failure
```

Expect `Wall columns: C` and one passing test, `barrel_collision`. The assembly benchmark and `column_equivalence` test require an x86-64 Linux or macOS target.

## 3. Launch the engine

Stay in the repository root so the engine can find `assets/`. Run the default map and press `Esc` to exit.

```bash
./build/win/raycast-engine.exe
```

Try the [two-barrel room](maps.md#a-playable-example).

```bash
./build/win/raycast-engine.exe tests/maps/barrels.map
```

Hold `W` to stop at the barrel. Back up with `S`, step right with `D` and walk forward past it. Turn with the mouse or arrow keys. Hold `Shift` to run.

## Troubleshooting

| Symptom | What to check |
|---|---|
| CMake cannot find SDL2 | Run `echo "$MSYSTEM"` and `which cmake`. Expect `UCRT64` and `/ucrt64/bin/cmake`. Check the installed package with `pacman -Q mingw-w64-ucrt-x86_64-sdl2-compat`. |
| CMake has cached a different compiler or generator | Use a fresh build directory such as `build/win-ucrt` in every command. |
| Windows cannot find SDL2.dll or SDL3.dll | Launch the locally built program inside UCRT64. That terminal puts `/ucrt64/bin` on the search path for DLLs. |
| A map or BMP cannot be opened | Run `ls assets/maps assets/textures`. If those folders are missing, change back to the repository root before launching. |

[Controls](../README.md#controls) · [Map format](maps.md) · [Movement and collisions](architecture.md#movement-and-collisions)
