#include <math.h>
#include <stdio.h>

#include "column.h"
#include "raycast.h"
#include "renderer.h"
#include "texture.h"

static Texture walls[WALL_COUNT];
static Texture floorTile, ceilingTile;

// Draw ceiling and floor
static void initPlanes(void) {
  for (int y = 0; y < TEX_SIZE; ++y) {
    for (int x = 0; x < TEX_SIZE; ++x) {
      int u = x % 32;
      int v = y % 32;

      uint32_t stone = (x / 32 == y / 32) ? 0xFF575767u : 0xFF4A4D4Cu;
      uint32_t metal = 0xFF303E51u;

      if (u == 0 || v == 0) {
        stone = 0xFF232633u;
        metal = 0xFF111C2Cu;
      } else if (u == 1 || v == 1) {
        stone = 0xFF77798Au;
        metal = 0xFF536170u;
      }

      floorTile.pixels[y][x] = stone;
      ceilingTile.pixels[y][x] = metal;
    }
  }
}

static uint32_t shade(uint32_t color, unsigned light) {
  unsigned r = ((color >> 16) & 255) * light / 256;
  unsigned g = ((color >> 8) & 255) * light / 256;
  unsigned b = (color & 255) * light / 256;

  return 0xFF000000u | (r << 16) | (g << 8) | b;
}

static int wrapTexel(double world) {
  int period = 2 * TEX_SIZE;
  int i = (int)floor(world * TEX_SIZE) % period;
  return i < 0 ? i + period : i;
}

// Floor (and ceiling) texturing
static void floorCasting(Framebuffer *framebuffer, const Player *player,
                         Vec2 plane) {
  const double half = SCREEN_HEIGHT / 2.0;
  Vec2 left = {player->direction.x - plane.x, player->direction.y - plane.y};

  for (int y = SCREEN_HEIGHT / 2; y < SCREEN_HEIGHT; ++y) {
    double depth = half / (y + 0.5 - half);

    Vec2 pos = {player->position.x + depth * left.x,
                player->position.y + depth * left.y};
    Vec2 step = {2 * depth * plane.x / SCREEN_WIDTH,
                 2 * depth * plane.y / SCREEN_WIDTH};

    unsigned light = (unsigned)(64 + 192 / (1 + 0.1 * depth));

    int top = SCREEN_HEIGHT - 1 - y;

    for (int x = 0; x < SCREEN_WIDTH; ++x) {

      int u = wrapTexel(pos.x);
      int v = wrapTexel(pos.y);

      uint32_t floorColor = floorTile.pixels[v % TEX_SIZE][u % TEX_SIZE];

      uint32_t ceilingColor = ceilingTile.pixels[v / 2][u / 2];

      framebuffer->pixels[y][x] = shade(floorColor, light);

      framebuffer->pixels[top][x] = shade(ceilingColor, light);

      pos.x += step.x;
      pos.y += step.y;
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

  initPlanes();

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

  Vec2 plane = playerCameraPlane(player);

  floorCasting(framebuffer, player, plane);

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