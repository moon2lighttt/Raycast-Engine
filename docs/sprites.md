[Raycast Engine](../README.md) / Sprites

# How a wall hides half a barrel

Run the [two-barrel room](maps.md#a-playable-example) and leave the camera at the spawn point. Both barrels use the same [64 × 64 BMP](../assets/textures/barrel.bmp). Their positions determine how large they appear and which pixels survive the depth test.

![Near barrel at the center of the screen and far barrel partly visible to the right of a green wall](images/barrels.webp)

The image is a 640 × 480 frame from the renderer. At row 250, column 481 shows the green wall and column 482 shows the far barrel. The change happens within a single sprite.

## From a map marker to a billboard

When [`readMap`](../src/map.c) encounters `B`, it stores the center of the cell in `Barrels.pos` and leaves the grid cell empty. The [movement check](architecture.md#movement-and-collisions) uses the same centers to block the player. All barrels share a texture. A billboard is a flat image that faces the camera, so the renderer can draw it as a rectangle on the screen.

[`renderFrame`](../src/renderer.c) draws the floor, ceiling and walls first. It records the nearest wall depth for each of the 640 columns. Then `drawBarrels` projects the barrel centers and sorts them by depth.

## Project the center

Let $P$ be the player position, $B$ a barrel center, $d$ the unit view direction and $q$ the [camera plane vector](raycasting.md#1-build-the-camera-plane). The offset is $v=B-P$.

$$
z=v\cdot d,\qquad a=\frac{v\cdot q}{q\cdot q},\qquad
x_{\mathrm{center}}=320\left(1+\frac{a}{z}\right)
$$

The renderer skips objects with $z\leq0.05$ before dividing by depth. The side coordinate $a$ uses the squared length of $q$ because the plane vector has length 0.66. In the example, $P=(8.5,4.5)$, $d=(-1,0)$ and $q=(0,0.66)$.

| Barrel | Center in the map | Offset $v$ | Depth $z$ | Screen center |
|---|---|---|---:|---:|
| Near | (6.5, 4.5) | (−2, 0) | 2 | 320 |
| Far | (2.5, 6.5) | (−6, 2) | 6 | 481.62 |

## Keep the base on the floor

At depth $z$, a unit wall projects to $H=480/z$ pixels. In `drawBarrel`, `barrelScale` sets the size of the square texture canvas relative to this wall. The bottom of the canvas stays at the floor line as the scale changes.

$$
S=0.75H,\qquad L=x_{\mathrm{center}}-S/2,\qquad
T=(480+H)/2-S
$$

The near canvas is 180 pixels wide and starts at $(230,180)$. Its bottom edge is at 360. The far canvas is 60 pixels wide with a bottom edge at 280. Transparent margins make the painted object smaller than the canvas. Keep the base of the artwork at the bottom of the image to avoid a visible gap above the floor.

## Test each column against the wall

A sprite and a wall can cover the same column. Both use [depth along the view direction](raycasting.md#4-use-perpendicular-depth), so the renderer can compare them directly.

```c
if (s.depth >= wallDepth[x])
  continue;
```

In this room, the green wall occupies cell `(3, 5)`. Its near face is at world X = 4, a depth of 4.5. At that depth, the ray for column 481 reaches Y ≈ 5.994 and hits the wall. The next ray reaches Y ≈ 6.004 and clears its edge.

| Pixel | Wall depth | Far barrel depth | Visible color |
|---|---:|---:|---|
| (481, 250) | 4.5 | 6 | Green brick, `0xFF0C1E1F` |
| (482, 250) | 7.5 | 6 | Barrel, `0xFF542E1D` |

## Sample only the visible pixels

`drawBarrel` clips the projected rectangle to the screen. It still measures texture coordinates from the original left and top edges, so a partially visible sprite keeps its proportions. For a visible pixel inside the rectangle, the sample indices are

$$
u=\left\lfloor(x-L)\frac{64}{S}\right\rfloor,\qquad
v_{\mathrm{tex}}=\left\lfloor(y+0.5-T)\frac{64}{S}\right\rfloor.
$$

The renderer skips [pure magenta](textures.md#prepare-a-barrel-sprite) and copies every other texel at its stored brightness. The wall buffer contains only wall depths. To handle overlapping sprites, `drawBarrels` uses insertion sort to draw distant barrels first. A nearer barrel can overwrite an earlier one wherever its own texture is opaque.

[Build a room](maps.md) · [Wall projection](rendering.md) · [Renderer functions](api.md#renderer-and-wall-columns)
