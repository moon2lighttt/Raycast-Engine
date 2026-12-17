[Raycast Engine](../README.md) / Maps

# Build a room

A map is a rectangular grid of ASCII characters. Each character represents one square cell. You can edit the level and restart the executable without rebuilding it.

## A playable example

Run these commands in Bash or Zsh from the repository root after [building the engine](../README.md#build-and-run).

```bash
mkdir -p build
cat > build/room.map <<'MAP'
1111111
1000001
1005001
10000P1
1020001
1000001
1111111
MAP
./build/raycast-engine build/room.map
```

The player starts at `(5.5, 3.5)` facing left. Look straight ahead for a red wall, turn right for the textured panel, or turn left for a green block.

## Tile reference

| Character | Meaning | Walkable |
|---|---|---|
| `0` | Empty cell | Yes |
| `P` | Spawn at the center of the cell. The loader stores it as `0`. | Yes |
| `1` | Red brick | No |
| `2` | Green brick | No |
| `3` | Blue brick | No |
| `4` | Yellow brick | No |
| `5` | [BMP panel](textures.md) or its fallback texture | No |

`P` controls the position only. [`playerInit`](../src/player.c) sets the initial direction to `(-1, 0)`. Every wall has the same height. A panel behaves like a solid wall.

## Format rules

- Width and height must each be between 3 and 64 cells. Every row must match the first row's width.
- Place exactly one uppercase `P` inside the map. Every border cell must contain a wall from `1` through `5`.
- Use LF or CRLF line endings. The final newline is optional.
- Omit spaces, comments, blank lines, and the byte order mark (BOM).

[`readMap`](../src/map.c) validates each character and row while reading. `checkBorder` then inspects the perimeter. The loader accepts enclosed empty areas even when the player cannot reach them.

## Read a diagnostic

```bash
./build/raycast-engine assets/maps/error.map
```

```text
assets/maps/error.map:2:3: Duplicate player spawn!
```

The second row of [the invalid map](../assets/maps/error.map) reads `2PP1`. The second `P` is in column 3. Diagnostics use one-based line and column numbers. `mapGetCell(map, x, y)` uses zero-based coordinates. A missing spawn is reported at the start of the file.

## Included maps

| File | Width × height | Use it to check |
|---|---|---|
| [level01.map](../assets/maps/level01.map) | 24 × 24 | Distant walls, corridors, and short columns |
| [panel.map](../assets/maps/panel.map) | 10 × 9 | BMP sampling and the [worked example](raycasting.md) |
| [error.map](../assets/maps/error.map) | 4 × 3 | Rejection of duplicate spawns |

[Texture formats](textures.md) · [Map functions](api.md#map-loading)
