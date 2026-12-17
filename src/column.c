#include "column.h"

#ifdef RAYCAST_USE_ASM

_Static_assert(sizeof(uint32_t[SCREEN_WIDTH]) == 2560,
               "Update ASM screen stride");
_Static_assert(sizeof(uint32_t[TEX_SIZE]) == 256, "Update ASM texture stride");

#endif

void drawColumnC(uint32_t rows[][SCREEN_WIDTH], const Texture *tex, int x,
                 int count, int texX, int shaded, double texPos, double step) {

  for (int i = 0; i < count; i++) {
    int texY = (int)texPos;
    uint32_t color = tex->pixels[texY][texX];

    rows[i][x] = shaded ? darken(color) : color;

    texPos += step;
  }
}
