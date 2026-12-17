[Raycast Engine](../README.md) / Architecture

# From input to a finished frame

[`main`](../src/main.c) selects the map file and calls `mapLoad`. Once the loader accepts the map, `runGame` initializes the player, opens a window, and creates an SDL surface around the framebuffer. `initWallTextures` prepares all five textures before the loop starts. The BMP file is read only once.

## The game loop

1. [`pollInput`](../src/input.c) collects mouse motion and window events, then reads the keyboard. An exit request breaks the loop.
2. `runGame` converts the difference between two SDL performance counter readings to seconds.
3. [`playerUpdate`](../src/player.c) rotates the view, computes the movement vector, and checks for collisions.
4. [`renderFrame`](../src/renderer.c) fills the sky and floor. For each column, it calls [`castRay`](../src/raycast.c), finds the texture coordinate, and draws the visible part of the wall.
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

## Memory ownership

| Resource | Owner and lifetime |
|---|---|
| `Map *` | `mapLoad` allocates it. `main` calls `mapDestroy` after `runGame` returns. |
| `Player` | Local to `runGame` and updated in place. |
| `InputState` | A fresh value for each frame. |
| `RayHit` | A value returned for one column. |
| `walls[5]` | Static storage in the renderer. The pixels occupy 81,920 bytes. |
| `Framebuffer` | Static storage in `runGame`. The pixels occupy 1,228,800 bytes. |
| `frame` | An SDL surface that wraps the existing pixel buffer. `SDL_FreeSurface` releases the wrapper. |
| `screenSurface` | Owned by the window. |

On exit, `runGame` releases the framebuffer wrapper, disables relative mouse mode if active, destroys the window, and shuts down SDL2.

[Next — Trace a ray](raycasting.md) · [Function reference](api.md)
