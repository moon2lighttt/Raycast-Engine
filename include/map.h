#ifndef RAYCAST_MAP_H
#define RAYCAST_MAP_H

#include "vec2.h"

typedef struct Map Map;

enum { MAP_OUTSIDE = -1, MAP_EMPTY = 0, WALL_COUNT = 5 };
enum { MAX_BARRELS = 32 };

typedef struct {
  Vec2 pos[MAX_BARRELS];
  int count;
} Barrels;

const Barrels *mapBarrels(const Map *map);

Map *mapLoad(const char *path, Vec2 *spawn);

void mapDestroy(Map *map);

int mapGetCell(const Map *map, int x, int y);

#endif
