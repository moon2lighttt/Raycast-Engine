#ifndef RAYCAST_TEXTURE_H
#define RAYCAST_TEXTURE_H

#include <stdbool.h>
#include <stdint.h>

enum {
    TEX_SIZE = 64
};

typedef struct {
    uint32_t pixels[TEX_SIZE][TEX_SIZE];
} Texture;

bool textureLoadBMP(Texture *out, const char *path);

#endif