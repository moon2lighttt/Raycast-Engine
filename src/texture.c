#include <stdio.h>

#include "texture.h"

// Read 16-bit word
static uint16_t read16(const uint8_t *p) {
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

// Read 32-bit word
static uint32_t read32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

// Function for .bmp file full read
static bool readBMP(FILE *file, Texture *tex) {
  uint8_t h[54];

  if (fread(h, 1, sizeof h, file) != sizeof h) {
    return false;
  }

  uint32_t offset = read32(h + 10);
  uint32_t dib = read32(h + 14);

  if (h[0] != 'B' || h[1] != 'M' || (dib != 40 && dib != 108 && dib != 124) ||
      offset < 14 + dib || read32(h + 18) != TEX_SIZE ||
      read32(h + 22) != TEX_SIZE || read16(h + 26) != 1 ||
      read16(h + 28) != 24 || read32(h + 30) != 0) {
    return false;
  }

  if (fseek(file, offset, SEEK_SET) != 0) {
    return false;
  }

  uint8_t row[((TEX_SIZE * 3 + 3) / 4) * 4];

  for (int y = TEX_SIZE - 1; y >= 0; y--) {

    if (fread(row, 1, sizeof row, file) != sizeof row) {
      return false;
    }

    for (int x = 0; x < TEX_SIZE; x++) {
      const uint8_t *p = row + 3 * x;

      // Convert BGR to ARGB8888
      tex->pixels[y][x] =
          0xFF000000u | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
    }    
  }
  return true;
}

// Load a texture from a BMP file
bool textureLoadBMP(Texture *out, const char *path) {
  FILE *file = fopen(path, "rb");

  if (!file) {
    return false;
  }

  Texture temp;

  bool ok = readBMP(file, &temp);

  if (fclose(file) != 0 || !ok) {
    return false;
  }

  *out = temp;
  return true;
}
