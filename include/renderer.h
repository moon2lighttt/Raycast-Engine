#ifndef RAYCAST_RENDERER_H
#define RAYCAST_RENDERER_H

#include <stdbool.h>
#include <stdint.h>

#include "map.h"
#include "player.h"

enum { SCREEN_WIDTH = 640, SCREEN_HEIGHT = 480 };

typedef struct {
  uint32_t pixels[SCREEN_HEIGHT][SCREEN_WIDTH];
} Framebuffer;

void renderFrame(Framebuffer *framebuffer, const Map *map, const Player *player,
                 bool debugMode);

void initWallTextures(void);

bool initBarrelTexture(void);

#endif
