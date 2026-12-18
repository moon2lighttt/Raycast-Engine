[Raycast Engine](../README.md) / Architecture

# From input to a finished frame

[`main`](../src/main.c) selects the map file and calls `mapLoad`. The loader stores walls in a grid and records the player spawn and [barrel positions](maps.md#tile-reference) separately.

## Startup

1. `runGame` initializes the player. If the level contains a barrel, `initBarrelTexture` must load `assets/textures/barrel.bmp` before the window opens. A failed load ends the run.
2. SDL2 creates the window. An SDL surface wraps the existing 640 × 480 ARGB8888 framebuffer.
3. `initWallTextures` generates the floor, ceiling and five wall textures. It tries to replace the fifth wall texture with `secret_panel.bmp`. If the file cannot be decoded, the generated bricks remain available.

Both file paths are relative to the working directory. All texture initialization happens before the game loop.

## The game loop

1. [`pollInput`](../src/input.c) collects mouse motion and window events, then reads the keyboard. An exit request breaks the loop.
2. `runGame` converts the difference between two SDL performance counter readings to seconds.
3. [`playerUpdate`](../src/player.c) rotates the view, computes the movement vector, and checks for collisions.
4. [`renderFrame`](../src/renderer.c) draws three passes. It samples the floor and ceiling by row, casts a wall ray per column and records its depth, then draws the [barrels](sprites.md) from far to near.
5. `SDL_BlitSurface` copies the finished frame to the window surface. `SDL_UpdateWindowSurface` presents it.

## Input and time

Opposite keys cancel each other. If SDL2 cannot enable relative mouse mode, the arrow keys still turn the camera.

The engine caps the time step at 0.05 seconds. At a running speed of four cells per second, the largest step after a pause is $4\cdot0.05=0.2$ cells. If frames consistently take longer than 50 ms, the simulation falls behind real time.

## Turning

The view direction $d$ rotates through an angle in radians.

$$
\alpha=2\,\text{turn}\,\Delta t-0.0025\,\text{mouseDX}
$$

The arrow keys set a turn rate, so their contribution scales with elapsed time. The mouse already reports the accumulated displacement for this frame. Multiplying it by time again would change mouse sensitivity with frame rate.

$$
d'=(d_x\cos\alpha-d_y\sin\alpha,\ d_x\sin\alpha+d_y\cos\alpha)
$$

The engine derives the camera plane from the updated direction each frame. This keeps the two vectors perpendicular.

[Camera orientation after a turn](https://lodev.org/cgtutor/images/raycastingcamerarotate.gif) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#The_Basic_Idea_)

## Movement and collisions

Let $f$ represent `forward` and $s$ represent `strafe`. The perpendicular vector $(d'_y,-d'_x)$ points to the player's right.

$$
v=f d'+s(d'_y,-d'_x),\qquad \Delta p=\frac{v}{\lVert v\rVert}\,k\,\Delta t
$$

If $v$ is zero, the player stays in place. Otherwise normalization keeps diagonal movement at the same speed as forward movement. Walking uses $k=2$ cells per second, running uses $k=4$.

`canMove` tests the four corners of a square centered on the proposed position. Its half-width is 0.18 cells. Every corner must land in an empty cell. The engine tries the X step first, then the Y step using the accepted X position. A wall can block one component while the other moves the player along its surface.

A barrel cell is empty in the collision grid. Players can pass through barrels even when a barrel covers much of the screen. The depth test in the renderer affects which pixels are visible. Only `canMove` decides whether a step succeeds.

## Memory ownership

| Resource | Owner and lifetime |
|---|---|
| `Map *` | `mapLoad` allocates it. `main` calls `mapDestroy` after `runGame` returns. |
| `Barrels` | Stored inside `Map`. The pointer returned by `mapBarrels` is valid until `mapDestroy`. |
| `Player` | Local to `runGame` and updated in place. |
| `InputState` | A fresh value for each frame. |
| `RayHit` | A value returned for one column. |
| `walls[5]` | Static storage in the renderer. The pixels occupy 81,920 bytes. |
| `floorTile`, `ceilingTile`, `barrel` | Three static textures occupy another 49,152 bytes. All barrels share one bitmap. |
| `wallDepth[640]` | Local to `renderFrame`. Each entry holds one wall depth for the current frame. |
| `visible[32]` | Local to `drawBarrels`. Holds the projected centers and depths for sorting. |
| `Framebuffer` | Static storage in `runGame`. The pixels occupy 1,228,800 bytes. |
| `frame` | An SDL surface that wraps the existing pixel buffer. `SDL_FreeSurface` releases the wrapper. |
| `screenSurface` | Owned by the window. |

On exit, `runGame` releases the framebuffer wrapper, disables relative mouse mode if active, destroys the window, and shuts down SDL2.

[Next — Trace a ray](raycasting.md) · [Function reference](api.md)
