#include "map.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MAP_LIMIT = 64 };

struct Map {
  Barrels barrels;
  int width;
  int height;
  int cells[MAP_LIMIT][MAP_LIMIT];
};

const Barrels *mapBarrels(const Map *map) { return &map->barrels; }

// Get an error message caused by concrete cell
static bool mapError(const char *path, int x, int y, const char *reason) {
  fprintf(stderr, "%s:%d:%d: %s\n", path, y + 1, x + 1, reason);

  return false;
}

static bool checkBorder(const Map *map, const char *path) {
  for (int y = 0; y < map->height; ++y) {
    for (int x = 0; x < map->width; ++x) {
      bool edge =
          x == 0 || y == 0 || x == map->width - 1 || y == map->height - 1;

      if (edge && map->cells[y][x] == MAP_EMPTY) {
        return mapError(path, x, y, "Expected a wall on the map border!");
      }
    }
  }

  return true;
}

// Parse concrete map from .map file
static bool readMap(FILE *file, const char *path, Map *map, Vec2 *spawn) {
  // Flag if we found player position
  bool found = false;

  map->barrels.count = 0;

  int x = 0;
  int y = 0;

  for (;;) {
    int c = fgetc(file);

    // For Windows platform
    if (c == '\r') {

      c = fgetc(file);

      if (c != '\n') {
        return mapError(path, x, y, "Expected LF after CR!");
      }
    }

    if (c == EOF && ferror(file)) {
      return mapError(path, x, y, "Read Error!");
    }

    if (c == EOF && x == 0) {
      break;
    }

    if (c == '\n' || c == EOF) {
      if (y == 0) {
        map->width = x;
      }

      if (x < 3) {
        return mapError(path, x, y, "Row needs at least 3 cells!");
      }

      if (x != map->width) {
        return mapError(path, x, y, "Row is shorter than the first row!");
      }

      ++y;
      x = 0;

      if (c == EOF) {
        break;
      }

      continue;
    }

    if (x >= MAP_LIMIT || y >= MAP_LIMIT) {
      return mapError(path, x, y, "Map exceeds 64 x 64 cells!");
    }

    if (y > 0 && x >= map->width) {
      return mapError(path, x, y, "Row is longer than the first row!");
    }

    if (c == 'P') {
      if (found) {
        return mapError(path, x, y, "Duplicate player spawn!");
      }

      *spawn = (Vec2){x + 0.5, y + 0.5};
      found = true;

      map->cells[y][x] = MAP_EMPTY;
    } else if (c == 'B') {

      Barrels *b = &map->barrels;

      if (b->count == MAX_BARRELS) {
        return (mapError(path, x, y, "Too many barrels!"));
      }

      b->pos[b->count++] = (Vec2){x + 0.5, y + 0.5};
      map->cells[y][x] = MAP_EMPTY;

    } else if (c >= '0' && c <= '0' + WALL_COUNT) {
      map->cells[y][x] = c - '0';
    } else {
      return mapError(path, x, y, "Invalid tile or unknown wall ID!");
    }

    ++x;
  }

  if (y < 3) {
    return mapError(path, x, y, "Map needs at least 3 rows!");
  }

  if (!found) {
    return mapError(path, 0, 0, "Missing player spawn P!");
  }

  map->height = y;

  return checkBorder(map, path);
}

Map *mapLoad(const char *path, Vec2 *spawn) {
  FILE *file = fopen(path, "rb");

  if (!file) {
    perror(path);
    return NULL;
  }

  Map *map = malloc(sizeof *map);

  if (!map) {
    fprintf(stderr, "Cannot allocate map!\n");
    fclose(file);
    return NULL;
  }

  Vec2 start;

  bool ok = readMap(file, path, map, &start);

  if (fclose(file) != 0) {
    perror(path);
    ok = false;
  }

  if (!ok) {
    free(map);
    return NULL;
  }

  *spawn = start;
  return map;
}

// Frees memory allocated for map
void mapDestroy(Map *map) { free(map); }

// Get concrete cell from map
int mapGetCell(const Map *map, int x, int y) {
  if (x < 0 || x >= map->width || y < 0 || y >= map->height) {
    return MAP_OUTSIDE;
  }

  return map->cells[y][x];
}
