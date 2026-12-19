#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "input.h"
#include "map.h"
#include "player.h"
#include "renderer.h"
#include "vec2.h"

// Define a macro to convert a hex color value to an ARGB format
#define RGB(hex) (0xFF000000u | (hex))

static int runGame(const Map *map, Vec2 spawn) {
  Player player;

  if (!playerInit(&player, map, spawn)) {
    fprintf(stderr, "Invalid player spawn position!\n");
    return EXIT_FAILURE;
  }

  if (mapBarrels(map)->count > 0 && !initBarrelTexture()) {
    fprintf(stderr,
            "Expected assets/textures/barrel.bmp (64x64, 24-bit BMP file)\n");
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
    SDL_Quit();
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
  static Framebuffer framebuffer;

  SDL_Surface *frame = SDL_CreateRGBSurfaceWithFormatFrom(
      framebuffer.pixels, SCREEN_WIDTH, SCREEN_HEIGHT, 32,
      sizeof framebuffer.pixels[0], SDL_PIXELFORMAT_ARGB8888);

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

  // Drawing textures before the game loop starts
  initWallTextures();

  // Game loop
  while (true) {
    // Input
    InputState input = pollInput(mouseEnabled);

    if (input.quitRequested)
      break;

    // Delta time calculation
    Uint64 now = SDL_GetPerformanceCounter();
    double deltaTime = (double)(now - previous) / frequency;
    previous = now;

    if (deltaTime > 0.05)
      deltaTime = 0.05;

    // Update
    playerUpdate(&player, map, &input, deltaTime);

    // Render
    renderFrame(&framebuffer, map, &player, debugMode);
    debugMode = false;

    // Present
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

int main(int argc, char **args) {

  if (argc > 2) {
    fprintf(stderr, "Usage: raycast-engine [level.map]\n");
    return EXIT_FAILURE;
  }

  const char *path = argc > 1 ? args[1] : "assets/maps/level01.map";

  Vec2 spawn;
  Map *map = mapLoad(path, &spawn);

  if (!map) {
    return EXIT_FAILURE;
  }

  // Main game loop
  int status = runGame(map, spawn);

  // End of map object life cycle
  mapDestroy(map);

  return status;
}
