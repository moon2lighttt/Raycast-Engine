#ifndef RAYCAST_INPUT_H
#define RAYCAST_INPUT_H

#include <stdbool.h>

typedef struct {
    int forward;
    int strafe;
    int turn;

    double mouseDX;

    bool running;
    bool quitRequested;
} InputState;

// Function for polling input
InputState pollInput(bool mouseEnabled);

#endif