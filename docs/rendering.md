[Raycast Engine](../README.md) / Rendering

# From a wall hit to a pixel

In the [raycasting example](raycasting.md), the ray for `x = 120` hits wall 1 at $(1,2.64375)$ with depth $t=4.5$. We can now predict the values that the [renderer](../src/renderer.c) writes to the framebuffer.

## Project the wall

A wall at depth 1 fills all 480 screen rows. Doubling the depth halves its projected height. Let $H$ be the full projected height and $h$ the number of visible pixels.

$$
H=\frac{480}{t}=106.666\ldots,\qquad h=\min(480,\lfloor H\rfloor)=106
$$

Integer division gives `start = (480 - 106) / 2 = 187`. The last visible row is $187+106-1=292$. The sky and floor remain visible at rows 186 and 293. The drawing function receives `&framebuffer->pixels[187]`, so its local row 0 corresponds to screen row 187.

[Projecting a wall hit onto the view direction](https://lodev.org/cgtutor/images/raycastperpwalldist2.png) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#Untextured_Raycaster_)

## Select a texture column

At a vertical boundary (`SIDE_X`), Y measures the position along the wall. At a horizontal boundary (`SIDE_Y`), X plays that role. The fractional part selects a position within the tile.

$$
f=2.64375-\lfloor 2.64375\rfloor=0.64375,\qquad
\text{texX}=\lfloor64f\rfloor=41
$$

`textureX` flips the column with `texX = 63 - texX` for `SIDE_X` when `rayDir.x > 0` and for `SIDE_Y` when `rayDir.y < 0`. This ray travels left and hits `SIDE_X`, so the column stays at 41.

## Select texture rows

The top of the full projection $T$ retains its fractional part. Each screen pixel advances the texture coordinate by $s$. Adding half a pixel places the first sample at the center of the first visible row.

$$
T=\frac{480-H}{2},\qquad s=\frac{64}{H},\qquad
p_0=(\text{start}+0.5-T)s
$$

Here $T\approx186.667$, $s=0.6$, and $p_0\approx0.5$. On each iteration, [`drawColumnC`](../src/column.c) truncates the position to an integer, reads `tex->pixels[texY][41]`, and advances by one step. The final sample is at $p_{105}\approx63.5$.

| Screen row | Texture row or background | ARGB8888 value |
|---:|---|---|
| 186 | Sky | `0xFF202C40` |
| 187 | 0 | `0xFF302A32` |
| 188 | 1 | `0xFFCE988E` |
| **190** | **2** | **`0xFF9C311C`** |
| 292 | 63 | `0xFFCE988E` |
| 293 | Floor | `0xFF494551` |

For pixel (120, 190), three steps have elapsed since row 187. The texture position is $0.5+3\cdot0.6=2.3$, so the renderer reads row 2 of the red brick texture.

## Clip a nearby wall

At $t=0.5$, the projected wall is 960 pixels tall. The screen shows only 480 rows. The wall starts at $T=-240$ and the sampling step stays at $64/960$. The visible part runs from texture row 16 through 47. Using $64/480$ instead would squeeze the entire texture into the window.

## Shade the face and choose the implementation

On `SIDE_Y`, [`darken`](../include/column.h) halves each RGB channel. The mask clears bits shifted in from neighboring channels, and the final OR restores full opacity.

```c
return 0xFF000000u | ((color >> 1) & 0x007F7F7Fu);
```

`SIDE_X` preserves the sampled color. Our 106-pixel column uses C even when assembly is available. The [assembly guide](assembly.md) explains how the engine handles shorter columns.

[Texture formats](textures.md) · [Benchmark results](benchmarks.md)
