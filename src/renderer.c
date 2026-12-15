#include <stdio.h>

#include "raycast.h"
#include "renderer.h"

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
    return 0xFFded145u; // White
  }
}

// Draw a vertical column of the wall on the framebuffer
static void drawWallColumn(Framebuffer *framebuffer, int x, RayHit hit) {
  double projectedHeight = SCREEN_HEIGHT / hit.t;
  int height =
      projectedHeight >= SCREEN_HEIGHT ? SCREEN_HEIGHT : (int)projectedHeight;

  int start = (SCREEN_HEIGHT - height) / 2;
  int end = start + height;

  uint32_t color = wallColor(hit.wallId);

  // Darken color for Y-side walls
  if (hit.side == SIDE_Y) {
    color = 0xFF000000u | ((color >> 1) & 0x7F7F7F7Fu);
  }

  for (int y = start; y < end; y++) {
    framebuffer->pixels[y][x] = color;
  }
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

    if (hit.wallId <= MAP_EMPTY || hit.t <= 0.0) {
      continue;
    }

    // Draw the wall column for the current x-coordinate
    drawWallColumn(framebuffer, x, hit);

    if (debugMode && (x % (SCREEN_WIDTH / 4) == 0 || x == SCREEN_WIDTH - 1)) {
      printf("x = %d | cell = (%d, %d) | wall = %d | "
             "side = %d | distance = %.4f\n",
             x, hit.mapX, hit.mapY, hit.wallId, (int)hit.side, hit.t);
    }
  }
}