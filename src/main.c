#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "input.h"
#include "map.h"
#include "vec2.h"
#include "player.h"
#include "raycast.h"

// Define a macro to convert a hex color value to an ARGB format
#define RGB(hex) (0xFF000000u | (hex))
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

int main(int argc, char **args) {
  const Map *map = mapDefault();

  Player player;

  if (!playerInit(&player, map, (Vec2){22.0, 12.0})) {
    fprintf(stderr, "Invalid player spawn position!\n");
    return EXIT_FAILURE;
  }

  SDL_Window *window = NULL;
  SDL_Surface *screenSurface = NULL;

  // Initialize SDL
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    printf("SDL couldn't initialize! SDL_Error: %s\n", SDL_GetError());
    return EXIT_FAILURE;
  }

  // Create window
  window = SDL_CreateWindow("RaycastEngine", SDL_WINDOWPOS_UNDEFINED,
                            SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH,
                            SCREEN_HEIGHT, SDL_WINDOW_SHOWN);

  if (window == NULL) {
    printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
    return EXIT_FAILURE;
  }

  // Get window surface
  screenSurface = SDL_GetWindowSurface(window);

  if (screenSurface == NULL) {
    printf("Could not get window surface! SDL_Error: %s\n", SDL_GetError());

    SDL_DestroyWindow(window);
    SDL_Quit();

    return EXIT_FAILURE;
  }

  // Create a framebuffer to store pixel data
  static uint32_t framebuffer[SCREEN_HEIGHT][SCREEN_WIDTH];

  SDL_Surface *frame = SDL_CreateRGBSurfaceWithFormatFrom(
      framebuffer, SCREEN_WIDTH, SCREEN_HEIGHT, 32, sizeof framebuffer[0],
      SDL_PIXELFORMAT_ARGB8888);

  if (frame == NULL) {
    printf("Could not create framebuffer surface! SDL_Error: %s\n",
           SDL_GetError());

    SDL_DestroyWindow(window);
    SDL_Quit();

    return EXIT_FAILURE;
  }

  int status = EXIT_SUCCESS;
  bool debugMode = false;

  const Uint64 frequency = SDL_GetPerformanceFrequency();
  Uint64 previous = SDL_GetPerformanceCounter();

  bool mouseEnabled = SDL_SetRelativeMouseMode(SDL_TRUE) == 0;
  if (!mouseEnabled) {
    fprintf(stderr, "Relative mouse mode failed: %s\n", SDL_GetError());
  }

  // Game loop
  while (true) {

    InputState input = pollInput(mouseEnabled);

    if (input.quitRequested) {
      break;
    }

    // Delta time calculation
    Uint64 now = SDL_GetPerformanceCounter();
    double deltaTime = (double)(now - previous) / frequency;
    previous = now;

    if (deltaTime > 0.05)
      deltaTime = 0.05;

    playerUpdate(&player, map, &input, deltaTime);
    Vec2 plane = playerCameraPlane(&player);

    // Draw sky and floor
    for (int y = 0; y < SCREEN_HEIGHT; ++y) {
      uint32_t color = y < SCREEN_HEIGHT / 2 ? 0xFF202C40 : 0xFF494551;
      for (int x = 0; x < SCREEN_WIDTH; ++x) {
        framebuffer[y][x] = color;
      }
    }

    // Calculating ray position and direction for each x-stripe on computer
    // screen - (Render one frame)
    for (int x = 0; x < SCREEN_WIDTH; ++x) {
      double cameraX = 2 * x / (double)SCREEN_WIDTH - 1;

      Vec2 rayDir = {
          player.direction.x + plane.x * cameraX,
          player.direction.y + plane.y * cameraX
      };

      RayHit hit = castRay(map, player.position, rayDir);
      
      if (hit.wallId <= MAP_EMPTY || hit.t <= 0.0) {
        continue;
      }

      double perpWallDist = hit.t;
      
      // Calculate height of line to draw on screen
      int lineHeight = perpWallDist < 1.0 ? SCREEN_HEIGHT
                                          : (int)(SCREEN_HEIGHT / perpWallDist);

      int drawStart = (SCREEN_HEIGHT - lineHeight) / 2;
      int drawEnd = drawStart + lineHeight;

      uint32_t color;

      switch (hit.wallId) {
      case 1:
        color = 0xFF9c311c; // Red
        break;
      case 2:
        color = 0xFF3a9449; // Green
        break;
      case 3:
        color = 0xFF5ea5cc; // Blue
        break;
      case 4:
        color = 0xFFedd011; // Yellow
        break;
      default:
        color = 0xFFded145; // White
        break;
      }

      // Darken color for y-side walls to create a shading effect
      if (hit.side == SIDE_Y) {
        color = 0xFF000000u | ((color >> 1) & 0x007F7F7Fu);
      }

      // Drawing the colored vertical stripe of the wall
      for (int y = drawStart; y < drawEnd; y++) {
        framebuffer[y][x] = color;
      }

      // Debug output 
      if (debugMode &&
          (x == 0 || x == 160 || x == 320 || x == 480 || x == 639)) {
        printf("x = %d | cell = (%d, %d) | wall = %d | "
               "side = %d | distance = %.4f\n",
               x, hit.mapX, hit.mapY, hit.wallId, hit.side, perpWallDist);
      }

    }

    debugMode = false;

    if (SDL_BlitSurface(frame, NULL, screenSurface, NULL) < 0 ||
        SDL_UpdateWindowSurface(window) < 0) {
      fprintf(stderr, "Frame presentation failed! SDL_Error:  %s\n",
              SDL_GetError());

      status = EXIT_FAILURE;
      break;
    }
  }

  // Clean up and quit SDL
  SDL_FreeSurface(frame);
  if (mouseEnabled)
    SDL_SetRelativeMouseMode(SDL_FALSE);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return status;
}