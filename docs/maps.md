[Raycast Engine](../README.md) / Maps

# Build a room

A map is a rectangular grid of ASCII characters. Each character represents one square cell. The engine reads the file at startup, so editing a level only requires a restart.

## A playable example

After [building the engine](../README.md#build-and-run), launch the [room used by the collision test](../tests/maps/barrels.map) from the repository root. See the [Windows launch command](windows.md#3-launch-the-engine) if you used MSYS2.

```bash
./build/raycast-engine tests/maps/barrels.map
```

To design your own room, copy this layout into a new text file and pass its path to the executable.

```text
111111111111
100000000001
100003000001
100003000001
100000B0P001
100200000001
10B000000001
100000000001
111111111111
```

![A barrel directly ahead and a second one partly hidden by green brickwork](images/barrels.webp)

The player starts at `(8.5, 4.5)` facing left on the map. The first barrel stands two cells ahead. Strafe right with `D` to reveal more of the second barrel behind the green wall. The [sprite guide](sprites.md) works through the exact screen coordinates for this view.

## Tile reference

| Character | Meaning | Walkable |
|---|---|---|
| `0` | Empty cell | Yes |
| `P` | Player spawn | Yes |
| `B` | Solid barrel | Around the circular base |
| `1` | Red brick | No |
| `2` | Dark green brick | No |
| `3` | Blue brick | No |
| `4` | Tan brick | No |
| `5` | [BMP panel](textures.md#replace-the-panel) or its fallback brickwork | No |

Coordinates start at zero in the upper left. X increases to the right and Y increases downward. The center of cell `(x, y)` is `(x + 0.5, y + 0.5)`. The player always starts facing `(-1, 0)`.

The loader records the positions of `P` and `B` separately and writes `MAP_EMPTY` into their grid cells. A barrel can hide part of a wall on screen, but the wall ray travels through its cell. The [movement check](architecture.md#movement-and-collisions) tests the circular base of each barrel separately. A player can step into the edge of a barrel cell while keeping clear of its center.

## Format rules

- Width and height must each be between 3 and 64 cells. Every row must match the first row's width.
- Place exactly one uppercase `P` and at most 32 uppercase `B` markers inside the map.
- Every border cell must contain a wall from `1` through `5`. All walls have the same height.
- Use LF or CRLF line endings. The final newline is optional.
- Omit spaces, comments, blank lines and the byte order mark (BOM).

[`readMap`](../src/map.c) validates each character and row. `checkBorder` then inspects the perimeter. The loader accepts enclosed spaces even when the player cannot reach them.

## Read a diagnostic

```bash
./build/raycast-engine assets/maps/error.map
```

```text
assets/maps/error.map:2:3: Duplicate player spawn!
```

The second row of [the invalid map](../assets/maps/error.map) reads `2PP1`. The second `P` is in column 3. Diagnostics use one-based line and column numbers. A missing spawn is reported at the start of the file.

| Message | What to check |
|---|---|
| `Too many barrels!` | The indicated `B` is the 33rd barrel. |
| `Expected a wall on the map border!` | Look for `0`, `P` or `B` on the outer edge. |
| `Invalid tile or unknown wall ID!` | Check for a space, lowercase letter or unsupported tile. |
| `Expected assets/textures/barrel.bmp (64x64, 24-bit BMP file)` | The map passed validation. Check the working directory and [BMP format](textures.md#accepted-bmp-headers). |

## Included maps

| File | Width × height | Spawn cell | Barrels |
|---|---:|---|---:|
| [level01.map](../assets/maps/level01.map) | 24 × 24 | (22, 12) | 7 |
| [level02.map](../assets/maps/level02.map) | 51 × 26 | (46, 4) | 0 |
| [panel.map](../assets/maps/panel.map) | 10 × 9 | (5, 4) | 0 |
| [secret.map](../assets/maps/secret.map) | 10 × 9 | (5, 4) | 0 |
| [barrels.map](../tests/maps/barrels.map) | 12 × 9 | (8, 4) | 2 |
| [error.map](../assets/maps/error.map) | 4 × 3 | Duplicate spawn | 0 |

[Texture formats](textures.md) · [Map functions](api.md#map-loading)
