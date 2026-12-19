[Raycast Engine](../README.md) / Raycasting

# Trace one ray through the map

The player starts on [`secret.map`](../assets/maps/secret.map) at $P=(5.5,4.5)$ facing left. X increases to the right and Y increases downward. Cell indices start at zero. We will trace **column 120** of a 640-pixel screen and find the exact point where its ray hits a wall.

## 1. Build the camera plane

Let $d=(d_x,d_y)$ be the unit vector pointing forward. [`playerCameraPlane`](../src/player.c) returns $q=0.66(d_y,-d_x)$. The dot product $d\cdot q$ is zero, so the two vectors are perpendicular. The virtual screen runs from $P+d-q$ to $P+d+q$.

The screen has a half-width of 0.66 and lies one unit ahead of the player. The horizontal field of view is therefore $2\arctan(0.66)\approx66.85^\circ$.

[View direction and camera plane](https://lodev.org/cgtutor/images/raycastingcamera.gif) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#The_Basic_Idea_)

## 2. Choose a direction for the column

[`renderFrame`](../src/renderer.c) converts the column index $x$ to a coordinate $u$ along the camera plane. The ray direction is $r$, and $H(t)$ is a point on the ray.

$$
u=\frac{2x}{640}-1,\qquad r=d+u q,\qquad H(t)=P+t r
$$

| Column | $u$ | Ray direction for $d=(-1,0)$ |
|---:|---:|---|
| 0 | −1 | $(-1,-0.66)$ |
| **120** | **−0.625** | $(-1,-0.4125)$ |
| 320 | 0 | $(-1,0)$ |
| 639 | 0.996875 | $(-1,0.6579375)$ |

The code uses $x$ directly, so the last column falls just short of $u=1$. Substituting the values for column 120 gives $H(t)=(5.5-t,\ 4.5-0.4125t)$.

## 3. Visit grid crossings in order

Sampling a ray at fixed intervals can skip a wall when the ray clips a corner. The Digital Differential Analyzer (DDA) in [`castRay`](../src/raycast.c) advances to the next grid boundary each time.

[Fixed steps can skip a wall](https://lodev.org/cgtutor/images/raycastmiss.gif) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#The_Basic_Idea_)

[Checking grid boundaries finds the hit](https://lodev.org/cgtutor/images/raycasthit.gif) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#The_Basic_Idea_)

We start in cell $(\lfloor P_x\rfloor,\lfloor P_y\rfloor)=(5,4)$. Crossing a full cell along X requires $|r_x|\Delta t=1$. Applying the same reasoning to Y gives the increments in the ray parameter.

$$
\Delta_x=\frac{1}{|r_x|}=1,\qquad
\Delta_y=\frac{1}{|r_y|}\approx2.42424
$$

If a component is zero, its increment is `INFINITY`. A ray parallel to vertical grid lines will never take an X step. A zero direction vector causes an immediate return with `MAP_EMPTY`.

Both components are negative, so `stepX = stepY = -1`. The player starts half a cell away from either lower coordinate boundary. The first two candidates are `sideX = 0.5` and `sideY ≈ 1.21212`. In general, each candidate is the gap to the next boundary in the direction of travel multiplied by the corresponding increment.

[Initial offsets and successive crossings](https://lodev.org/cgtutor/images/raycastdelta.gif) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#Untextured_Raycaster_)

DDA compares `sideX` and `sideY`, saves the smaller value in `hit.t`, and advances that candidate by its increment. It then steps into the adjacent cell and calls `mapGetCell`. The implementation chooses Y first on a tie.

| Step | Boundary | $t$ | Cell entered | Tile |
|---:|---|---:|---|---:|
| 1 | X = 5 | 0.5000 | (4, 4) | 0 |
| 2 | Y = 4 | 1.2121 | (4, 3) | 0 |
| 3 | X = 4 | 1.5000 | (3, 3) | 0 |
| 4 | X = 3 | 2.5000 | (2, 3) | 0 |
| 5 | X = 2 | 3.5000 | (1, 3) | 0 |
| 6 | Y = 3 | 3.6364 | (1, 2) | 0 |
| 7 | X = 1 | 4.5000 | (0, 2) | 5 |

The first wall has `wallId = 5` and `side = SIDE_X`. The ray hits $H(4.5)=(1,2.64375)$. The boundary is at $X=1$, and the wall cell immediately to its left has index 0.

A `B` marker never ends this traversal. [The map loader](maps.md#tile-reference) puts its position in a separate list and returns `MAP_EMPTY` for the cell. The ray can therefore reach the wall behind a barrel.

## 4. Use perpendicular depth

The distance traveled along a ray is $t\lVert r\rVert$. Even when a wall runs parallel to the screen, rays near the edges travel farther than the center ray. Using this length for projection would make the wall appear shorter at both edges, producing a fisheye effect.

[Ray length and perpendicular depth](https://lodev.org/cgtutor/images/raycastdist.png) · Diagram by [Lode Vandevenne](https://lodev.org/cgtutor/raycasting.html#Untextured_Raycaster_)

The renderer needs depth along the view direction. Since $\lVert d\rVert=1$ and $d\cdot q=0$,

$$
(H-P)\cdot d=t(d+u q)\cdot d=t(1+0)=t.
$$

This is why `renderFrame` leaves `rayDir` unnormalized. The value in `hit.t` already gives the depth needed for projection. Normalizing each ray would change the meaning of $t$.

## 5. Reuse depth across the frame

The same camera model drives three calculations in [`renderer.c`](../src/renderer.c).

| Surface | How the renderer obtains depth | What it does with the result |
|---|---|---|
| Floor and ceiling | Compute one depth per pair of rows from the distance to the horizon. | Step across the map to sample both textures. |
| Wall | Take `hit.t` from the first valid hit along each ray. | Project the strip and store its depth in `wallDepth[x]`. |
| Barrel | Project the offset from the player onto $d$ with a dot product. | Compare the result against the wall depth in every covered column. |

For a column without a valid hit, `wallDepth[x]` stays at `INFINITY`. The [two-barrel example](sprites.md#test-each-column-against-the-wall) shows two neighboring rays that pass on opposite sides of a wall edge.

[Next — Project the hit onto 106 screen rows](rendering.md#project-the-wall)
