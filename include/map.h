#ifndef RAYCAST_MAP_H
#define RAYCAST_MAP_H

typedef struct Map Map;

enum {
    MAP_OUTSIDE = -1,
    MAP_EMPTY = 0
};

const Map *mapDefault(void);

int mapGetCell(const Map *map, int x, int y);

#endif