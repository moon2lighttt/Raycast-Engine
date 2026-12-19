[Raycast Engine](../README.md) / Textures

# Textures and color

Each [`Texture`](../include/texture.h) contains 64 × 64 ARGB8888 pixels. The renderer reserves eight textures, each with 16,384 bytes of pixel data. The game loads the BMP files relative to the repository root.

| Surface | Source | If the file is missing or invalid |
|---|---|---|
| Walls 1–4 | Procedural brickwork | No file needed |
| Wall 5 | [secret_panel.bmp](../assets/textures/secret_panel.bmp) | Prints a warning and keeps the generated bricks |
| Floor and ceiling | Procedural stone and wood | No files needed |
| All barrels | [barrel.bmp](../assets/textures/barrel.bmp) | A level containing `B` stops before SDL opens a window. Other levels skip this load. |

## Floor and ceiling

[`initPlanes`](../src/renderer.c) starts each run with the same seed, 42. A small variation from −8 to +7 gives the surfaces a repeatable grain. Each 64 × 64 tile covers one map cell.

- **Floor.** Stone blocks measure 32 × 16 texels. Alternate rows shift by 16 texels. The same intensity goes into red, green and blue.
- **Ceiling.** Each wooden board is 16 texels wide. A sine wave bends the grain. The red, green and blue channels receive 75%, 45% and 25% of the wood intensity, with integer truncation.

[`floorCasting`](rendering.md#cast-the-floor-and-ceiling) halves each channel once. A wood intensity of 160 gives RGB (120, 72, 40) in the texture and (60, 36, 20) on screen. This factor stays constant with distance.

## Procedural brickwork

[`initWallTextures`](../src/renderer.c) fills all five slots before loading the BMP. Each course of bricks is eight pixels high. Every other course shifts horizontally by eight pixels, half the width of one brick.

```c
int shift = (y / 8 % 2) * 8;
int u = (x + shift) % 16;
int v = y % 8;
```

The renderer checks these conditions in order.

1. If either coordinate is 0, draw the mortar.
2. If either coordinate is 1, draw a highlight.
3. If `u == 15` or `v == 7`, darken the right or bottom edge.
4. Fill the remaining pixels with the base color for that wall.

Wall IDs start at 1, so `hit.wallId = 5` selects `walls[4]`. The base colors below precede the edge highlights and any [face shading](rendering.md#shade-the-face-and-choose-the-implementation).

| Wall ID | 1 | 2 | 3 | 4 | 5 fallback |
|---|---|---|---|---|---|
| RGB | `#9C311C` | `#193C3E` | `#5A6988` | `#E4A672` | `#DED145` |

## Prepare a barrel sprite

Draw on a 64 × 64 transparent canvas. Center the barrel horizontally and place its base at the bottom. Keep the margins when exporting. The [sprite renderer](sprites.md#keep-the-base-on-the-floor) scales the entire canvas to 80% of the projected wall height.

The bundled sprite spans 42 of the 64 columns at its widest point. With a scale of 0.8, half its visible width is about `0.8 × 42 / 64 / 2 ≈ 0.26` cells. If you change the artwork or scale, review `barrelRadius` in [player.c](../src/player.c) and the [collision test](../tests/test_collision.c). The engine uses a fixed radius.

The loader accepts 24-bit BMPs, which have no alpha channel. Reserve **pure magenta (`#FF00FF`)** for transparency. When `drawBarrel` reads `0xFFFF00FF`, it leaves the existing framebuffer pixel untouched. Black and every other color remain visible. Walls do not use this color key.

If you have ImageMagick 7, export a 64 × 64 RGBA image to `assets/barrel.png` and run the following commands. The output goes to `build/` so the bundled artwork stays intact.

```bash
mkdir -p build
magick assets/barrel.png \
  -channel A -threshold 50% +channel \
  -background '#ff00ff' -alpha remove -alpha off \
  -type TrueColor -depth 8 -compress none BMP3:build/barrel.bmp
file build/barrel.bmp
```

Check for `64 x 64 x 24`. To use the result, replace `assets/textures/barrel.bmp` with that file and restart the [two-barrel room](maps.md#a-playable-example). The repository ignores PNG and Aseprite sources. Commit the BMP if you want to share a new texture.

## Replace the panel

1. Back up the [original BMP](../assets/textures/secret_panel.bmp) if you want to restore it later.
2. Export a **64 × 64** image as an uncompressed 24-bit BMP with bottom-up rows.
3. Save it as `assets/textures/secret_panel.bmp`.
4. From the repository root, run `./build/raycast-engine assets/maps/panel.map`. Turn left by a quarter turn to see three adjacent `5` tiles.

[`textureLoadBMP`](../src/texture.c) decodes into a temporary structure. It updates `walls[4]` only after the entire file has been read successfully and the stream has closed without error. On failure, the renderer prints a warning and keeps the procedural brick texture.

## Accepted BMP headers

| Field | Byte offset | Required value |
|---|---:|---|
| Signature | 0 | `BM` |
| Pixel data offset | 10 | At least `14 + dib` |
| DIB header size | 14 | 40, 108, or 124 bytes |
| Width and height | 18 and 22 | Both equal to 64. Negative heights are unsupported. |
| Color planes | 26 | 1 |
| Bits per pixel | 28 | 24 |
| Compression | 30 | 0 |

`read16` and `read32` decode unsigned little-endian integers. `readBMP` reads the first 54 bytes, then uses `fseek` to locate the pixel data. A short read on any row fails the load.

BMP rows are aligned to four bytes. The expression `((TEX_SIZE * 3 + 3) / 4) * 4` gives 192 bytes here. A width of 64 needs no extra padding.

## Convert BGR to ARGB8888

The first row in the file goes into texture row 63 and the last goes into row 0. For a three-byte pixel at `p`, the loader packs the channels into a 32-bit value.

```c
uint32_t color = 0xFF000000u | ((uint32_t)p[2] << 16)
                             | ((uint32_t)p[1] << 8) | p[0];
```

For example, the bytes `1C 31 9C` produce `0xFF9C311C`. On a `SIDE_Y` face, `darken` turns that value into `0xFF4E180E`.

[Texture coordinates](rendering.md) · [Texture functions](api.md#textures)
