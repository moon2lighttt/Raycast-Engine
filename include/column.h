#ifndef RAYCAST_COLUMN_H
#define RAYCAST_COLUMN_H

#include "renderer.h"
#include "texture.h"

typedef void ColumnFn (
    uint32_t rows[][SCREEN_WIDTH],
    const Texture *tex,
    int x, 
    int count,
    int texX,
    int shaded,
    double texPos,
    double step
);

ColumnFn drawColumnC;

#ifdef RAYCAST_USE_ASM
ColumnFn drawColumnAsm;

enum {
    ASM_COLUMN_LIMIT = 32
};
#endif

static inline uint32_t darken(uint32_t color) {
    return 0xFF000000u | ((color >> 1) & 0x007F7F7Fu);
}

#endif