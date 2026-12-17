#include <math.h>
#include <stdio.h>

#include "raycast.h"
#include "renderer.h"
#include "texture.h"
#include "column.h"

static Texture walls[WALL_COUNT];

// Draw sky and floor
static void drawBackground(Framebuffer *framebuffer) {
  for (int y = 0; y < SCREEN_HEIGHT; y++) {

    uint32_t color = y < SCREEN_HEIGHT / 2 ? 0xFF202C40u : 0xFF494551u;

    for (int x = 0; x < SCREEN_WIDTH; x++) {
      framebuffer->pixels[y][x] = color;
    }
  }
}

// Select wall color based on wall ID
static uint32_t wallColor(int wallId) {
  switch (wallId) {
  case 1:
    return 0xFF9c311cu; // Red
  case 2:
    return 0xFF3a9449u; // Green
  case 3:
    return 0xFF5ea5ccu; // Blue
  case 4:
    return 0xFFedd011u; // Yellow
  default:
    return 0xFFded145u;
  }
}

// Initialize my own textures on walls
void initWallTextures(void) {
  for (int i = 0; i < WALL_COUNT; i++) {
    uint32_t base = wallColor(i + 1);
    uint32_t light = darken(base) | 0x00808080u;

    for (int y = 0; y < TEX_SIZE; y++) {
      int shift = (y / 8 % 2) * 8;

      for (int x = 0; x < TEX_SIZE; x++) {
        int u = (x + shift) % 16;
        int v = y % 8;

        uint32_t color = base;

        if (u == 0 || v == 0) {
          color = 0xFF302A32u;
        } else if (v == 1 || u == 1) {
          color = light;
        } else if (v == 7 || u == 15) {
          color = darken(base);
        }

        walls[i].pixels[y][x] = color;
      }
    }
  }

  // In case there is an issue with texture files
  if (!textureLoadBMP(&walls[4], "assets/textures/secret_panel.bmp")) {
    fprintf(stderr,
            "Cannot load secret_panel.bmp, using procedural bricks instead.\n");
  }
}

static int textureX(Vec2 origin, Vec2 rayDir, RayHit hit) {
  double along = hit.side == SIDE_X ? origin.y + hit.t * rayDir.y
                                    : origin.x + hit.t * rayDir.x;

  double wallX = along - floor(along);
  int texX = (int)(wallX * TEX_SIZE);

  if ((hit.side == SIDE_X && rayDir.x > 0) ||
      (hit.side == SIDE_Y && rayDir.y < 0)) {
    texX = TEX_SIZE - 1 - texX;
  }

  return texX;
}

// Draw a vertical column of the wall on the framebuffer
static void drawWallColumn(Framebuffer *framebuffer, int x, RayHit hit,
                           int texX) {

  const Texture *tex = &walls[hit.wallId - 1];

  double projectedHeight = SCREEN_HEIGHT / hit.t;

  int height =
      projectedHeight >= SCREEN_HEIGHT ? SCREEN_HEIGHT : (int)projectedHeight;

  int start = (SCREEN_HEIGHT - height) / 2;

  double top = (SCREEN_HEIGHT - projectedHeight) / 2.0;

  double step = TEX_SIZE / projectedHeight;
  double texPos = (start + 0.5 - top) * step;

  // Draw one textured column
  uint32_t (*rows)[SCREEN_WIDTH] = &framebuffer->pixels[start];
  int shaded = hit.side == SIDE_Y;

  #ifdef RAYCAST_USE_ASM
    if (height <= ASM_COLUMN_LIMIT) {
        drawColumnAsm(rows, tex, x, height, texX, shaded, texPos, step);
        return;
    }
  #endif
                        
  drawColumnC(rows, tex, x, height, texX, shaded, texPos, step);

}

// Main function for rendering a frame based on the player's position and
// direction
void renderFrame(Framebuffer *framebuffer, const Map *map, const Player *player,
                 bool debugMode) {

  drawBackground(framebuffer);

  Vec2 plane = playerCameraPlane(player);

  for (int x = 0; x < SCREEN_WIDTH; x++) {

    double cameraX = 2.0 * x / SCREEN_WIDTH - 1.0;

    Vec2 rayDir = {player->direction.x + plane.x * cameraX,
                   player->direction.y + plane.y * cameraX};

    RayHit hit = castRay(map, player->position, rayDir);

    if (hit.wallId <= MAP_EMPTY || hit.wallId > WALL_COUNT || hit.t <= 0.0) {
      continue;
    }

    int texX = textureX(player->position, rayDir, hit);

    // Draw the wall column for the current x-coordinate
    drawWallColumn(framebuffer, x, hit, texX);

    if (debugMode && (x % (SCREEN_WIDTH / 4) == 0 || x == SCREEN_WIDTH - 1)) {
      printf("x = %d | cell = (%d, %d) | wall = %d | "
             "side = %d | distance = %.4f\n",
             x, hit.mapX, hit.mapY, hit.wallId, (int)hit.side, hit.t);
    }
  }
}