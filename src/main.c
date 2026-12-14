#include <SDL.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define mapWidth 24
#define mapHeight 24
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

// Define a macro to convert a hex color value to an ARGB format
#define RGB(hex) (0xFF000000u | (hex))

// Example map
int worldMap[mapHeight][mapWidth] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0, 0, 3, 0, 3, 0, 3, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 2, 2, 0, 2, 2, 0, 0, 0, 0, 3, 0, 3, 0, 3, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 0, 4, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 0, 4, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 0, 4, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};

// Starts up SDL and creates window
bool init() {}
// Loads media
bool loadMedia() {}
// Frees media and shuts down SDL
bool quit() {}

static bool canMove(double x, double y) {
  const double r = 0.18;

  if (x - r < 0 || x + r >= mapWidth || y - r < 0 || y + r >= mapHeight) {
    return false;
  }

  int left = (int)(x - r);
  int right = (int)(x + r);
  int top = (int)(y - r);
  int bottom = (int)(y + r);

  return worldMap[top][left] == 0 && worldMap[top][right] == 0 &&
         worldMap[bottom][left] == 0 && worldMap[bottom][right] == 0;
}

int main(int argc, char **args) {
  // Player poistion
  double posX = 20;
  double posY = 9.5;

  // Direction vector
  double dirX = -1, dirY = 0;

  // Plane vector
  // (We use FOV that equals to 66 degree, FOV = 2 * arctan(|plane|/|dir|))
  double planeX = 0, planeY = 0.66;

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

  SDL_Event event;
  bool quit = false;
  int status = EXIT_SUCCESS;
  bool debugMode = false;

  const Uint64 frequency = SDL_GetPerformanceFrequency();
  Uint64 previous = SDL_GetPerformanceCounter();

  // Movement parameters
  const double walkSpeed = 2.0;
  const double runSpeed = 4.0;
  const double rotationSpeed = 2.0;
  const double mouseSensitivity = 0.0025;

  bool mouseEnabled = SDL_SetRelativeMouseMode(SDL_TRUE) == 0;

  if (!mouseEnabled) {
    fprintf(stderr, "Relative mouse mode failed: %s\n", SDL_GetError());
  }

  // Game loop
  while (!quit) {
    double mouseDX = 0.0;

    // Process game events
    while (SDL_PollEvent(&event)) {
    
      // Quit event
      if (event.type == SDL_QUIT) {
        quit = true;
      }
      else if (mouseEnabled && event.type == SDL_MOUSEMOTION) {
        mouseDX += event.motion.xrel;
      }
    }

    if (quit) {
      break;
    }

    Uint64 now = SDL_GetPerformanceCounter();
    double deltaTime = (double)(now - previous) / frequency;
    previous = now;

    if (deltaTime > 0.05)
      deltaTime = 0.05;

    // Get keyboard state
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    if (keys[SDL_SCANCODE_ESCAPE]) {
      break;
    }

    int turn = keys[SDL_SCANCODE_LEFT] - keys[SDL_SCANCODE_RIGHT];

    double angle = turn * rotationSpeed * deltaTime - mouseDX * mouseSensitivity;

    if (angle != 0.0) {
      double c = cos(angle);
      double s = sin(angle);

      double oldDirX = dirX;

      // Multiply with rotation matrix
      dirX = dirX * c - dirY * s;
      dirY = oldDirX * s + dirY * c;

      planeX = 0.66 * dirY;
      planeY = -0.66 * dirX;
    }

    int forward = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
    int strafe = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];

    double deltaX = forward * dirX + strafe * dirY;
    double deltaY = forward * dirY - strafe * dirX;

    bool running = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];

    double moveSpeed = running ? runSpeed : walkSpeed;

    double length = hypot(deltaX, deltaY);

    if (length > 0.0) {
      double step = moveSpeed * deltaTime / length;

      double nextX = posX + deltaX * step;
      double nextY = posY + deltaY * step;

      // Resolving collisions for each axis
      if (canMove(nextX, posY))
        posX = nextX;
      if (canMove(posX, nextY))
        posY = nextY;
    }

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
      double rayDirX = dirX + planeX * cameraX;
      double rayDirY = dirY + planeY * cameraX;

      // Which box of the map we are in
      int mapX = (int)posX;
      int mapY = (int)posY;

      // Distance from start position of the ray to the first x-side (y-side)
      double sideDistX;
      double sideDistY;

      double deltaDistX = (rayDirX == 0) ? 1e30 : 1.0 / fabs(rayDirX);
      double deltaDistY = (rayDirY == 0) ? 1e30 : 1.0 / fabs(rayDirY);

      int stepX;
      int stepY;

      int hit = 0;
      int side;

      if (rayDirX < 0) {
        stepX = -1;
        sideDistX = (posX - mapX) * deltaDistX;
      } else {
        stepX = 1;
        sideDistX = (mapX + 1.0 - posX) * deltaDistX;
      }

      if (rayDirY < 0) {
        stepY = -1;
        sideDistY = (posY - mapY) * deltaDistY;
      } else {
        stepY = 1;
        sideDistY = (mapY + 1.0 - posY) * deltaDistY;
      }

      // Perform DDA
      while (hit == 0) {
        if (sideDistX < sideDistY) {
          sideDistX += deltaDistX;
          mapX += stepX;
          side = 0;
        } else {
          sideDistY += deltaDistY;
          mapY += stepY;
          side = 1;
        }

        // For undefined behavior
        if (mapX < 0 || mapX >= mapWidth || mapY < 0 || mapY >= mapHeight) {
          break;
        }

        if (worldMap[mapY][mapX] > 0)
          hit = 1;
      }

      if (!hit)
        continue;

      // Wall projection
      double perpWallDist;

      if (side == 0) {
        perpWallDist = sideDistX - deltaDistX;
      } else {
        perpWallDist = sideDistY - deltaDistY;
      }

      if (perpWallDist <= 0.0)
        continue;

      // Calculate height of line to draw on screen
      int lineHeight = perpWallDist < 1.0 ? SCREEN_HEIGHT
                                          : (int)(SCREEN_HEIGHT / perpWallDist);

      int drawStart = (SCREEN_HEIGHT - lineHeight) / 2;
      int drawEnd = drawStart + lineHeight;

      uint32_t color;

      switch (worldMap[mapY][mapX]) {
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
      if (side == 1) {
        color = 0xFF000000u | ((color >> 1) & 0x007F7F7Fu);
      }

      // Drawing the colored vertical stripe of the wall
      for (int y = drawStart; y < drawEnd; y++) {
        framebuffer[y][x] = color;
      }

      if (debugMode &&
          (x == 0 || x == 160 || x == 320 || x == 480 || x == 639)) {
        printf("x = %d | cell = (%d, %d) | wall = %d | "
               "side = %d | distance = %.4f\n",
               x, mapX, mapY, worldMap[mapY][mapX], side, perpWallDist);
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
  if (mouseEnabled) SDL_SetRelativeMouseMode(SDL_FALSE);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return status;
}