#include <math.h>

#include "raycast.h"

// Raycasting algorithm based on the DDA (Digital Differential Analyzer) method
RayHit castRay(const Map *map, Vec2 origin, Vec2 direction) {
  if (direction.x == 0.0 && direction.y == 0.0) {
    return (RayHit){.wallId = MAP_EMPTY};
  }

  RayHit hit = {.mapX = (int)floor(origin.x),
                .mapY = (int)floor(origin.y),
                .wallId = MAP_EMPTY};

  double deltaX = direction.x == 0.0 ? INFINITY : 1.0 / fabs(direction.x);
  double deltaY = direction.y == 0.0 ? INFINITY : 1.0 / fabs(direction.y);

  int stepX = direction.x < 0 ? -1 : 1;
  int stepY = direction.y < 0 ? -1 : 1;

  double sideX =
      (direction.x < 0 ? origin.x - hit.mapX : hit.mapX + 1.0 - origin.x) *
      deltaX;
  double sideY =
      (direction.y < 0 ? origin.y - hit.mapY : hit.mapY + 1.0 - origin.y) *
      deltaY;

  // Perform DDA
  while (hit.wallId == MAP_EMPTY) {

    if (sideX < sideY) {
      hit.t = sideX;
      sideX += deltaX;
      hit.mapX += stepX;
      hit.side = SIDE_X;
    } else {
      hit.t = sideY;
      sideY += deltaY;
      hit.mapY += stepY;
      hit.side = SIDE_Y;
    }

    hit.wallId = mapGetCell(map, hit.mapX, hit.mapY);
  }

  return hit;
}
