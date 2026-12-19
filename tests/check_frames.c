// Optional Linux x86-64 check. See docs/benchmarks.md for the linker flags.
#include "column.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ColumnFn __real_drawColumnAsm;
static int useReference;
static int calls;
static Framebuffer reference, result;

void __wrap_drawColumnAsm(uint32_t rows[][SCREEN_WIDTH], const Texture *tex,
                          int x, int count, int texX, int shaded, double texPos,
                          double step) {
  if (useReference) {
    drawColumnC(rows, tex, x, count, texX, shaded, texPos, step);
  } else {
    ++calls;
    __real_drawColumnAsm(rows, tex, x, count, texX, shaded, texPos, step);
  }
}

static int checkMap(const char *path) {
  Player player;
  Vec2 spawn;
  Map *map = mapLoad(path, &spawn);
  if (!map || !playerInit(&player, map, spawn)) {
    if (map)
      mapDestroy(map);
    return EXIT_FAILURE;
  }

  if (mapBarrels(map)->count > 0 && !initBarrelTexture()) {
    fprintf(stderr, "%s: cannot load barrel.bmp\n", path);
    mapDestroy(map);
    return EXIT_FAILURE;
  }

  int total = 0;
  for (int angle = 0; angle < 360; ++angle) {
    double theta = angle * acos(-1.0) / 180.0;
    player.direction = (Vec2){-cos(theta), sin(theta)};
    useReference = 1;
    renderFrame(&reference, map, &player, false);
    calls = 0;
    useReference = 0;
    renderFrame(&result, map, &player, false);
    if (memcmp(&reference, &result, sizeof result) != 0) {
      fprintf(stderr, "%s: mismatch at %d degrees\n", path, angle);
      mapDestroy(map);
      return EXIT_FAILURE;
    }
    if (angle == 0)
      printf("%s: first frame %d/%d ASM\n", path, calls, SCREEN_WIDTH);
    total += calls;
  }
  printf("%s: 360 frames matched, %d/%d ASM\n", path, total, 360 * SCREEN_WIDTH);
  mapDestroy(map);
  return EXIT_SUCCESS;
}

int main(void) {
  Texture panel;
  if (!textureLoadBMP(&panel, "assets/textures/secret_panel.bmp")) {
    fprintf(stderr, "Cannot load secret_panel.bmp for frame comparison.\n");
    return EXIT_FAILURE;
  }
  initWallTextures();
  if (checkMap("assets/maps/level01.map") != EXIT_SUCCESS)
    return EXIT_FAILURE;
  if (checkMap("assets/maps/level02.map") != EXIT_SUCCESS)
    return EXIT_FAILURE;
  if (checkMap("tests/maps/barrels.map") != EXIT_SUCCESS)
    return EXIT_FAILURE;
  return checkMap("assets/maps/secret.map");
}
