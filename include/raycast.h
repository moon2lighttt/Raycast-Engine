#ifndef RAYCAST_RAYCAST_H
#define RAYCAST_RAYCAST_H

#include "map.h"
#include "vec2.h"

typedef enum { SIDE_X, SIDE_Y } RaySide;

typedef struct {
  int mapX;
  int mapY;
  int wallId;
  RaySide side;
  double t;
} RayHit;

RayHit castRay(const Map *map, Vec2 origin, Vec2 direction);

#endif
