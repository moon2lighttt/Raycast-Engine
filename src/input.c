#include <SDL.h>

#include "input.h"

InputState pollInput(bool mouseEnabled) {
  InputState input = {0};
  SDL_Event event;

  // Process game events
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      input.quitRequested = true;
    } else if (mouseEnabled && event.type == SDL_MOUSEMOTION) {
      input.mouseDX += event.motion.xrel;
    }
  }

  // Get keyboard state
  const Uint8 *keys = SDL_GetKeyboardState(NULL);

  if (keys[SDL_SCANCODE_ESCAPE]) {
    input.quitRequested = true;
  }

  input.forward = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
  input.strafe = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
  input.turn = keys[SDL_SCANCODE_LEFT] - keys[SDL_SCANCODE_RIGHT];

  input.running = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];

  return input;
}
