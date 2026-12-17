[Raycast Engine](../README.md) / Textures

# Where wall colors come from

The renderer keeps five `Texture` objects in `walls`. Wall IDs begin at 1, so `hit.wallId = 5` selects `walls[4]`. Each texture holds $64\cdot64\cdot4=16{,}384$ bytes of pixel data.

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
