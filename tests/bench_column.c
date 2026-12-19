#include "column.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { SAMPLES = 9 };

static Texture texture;
static Framebuffer reference, result;

static void drawScene(ColumnFn *draw, Framebuffer *fb, int offset, int limit) {
  for (int x = 0; x < SCREEN_WIDTH; ++x) {
    int count = 1 + (x + offset) % limit;
    int start = (SCREEN_HEIGHT - count) / 2;
    double step = (double)TEX_SIZE / count;
    draw(&fb->pixels[start], &texture, x, count, x % TEX_SIZE, (x / 32) % 2,
         step * 0.5, step);
  }
}

static int checkColumns(void) {
  // Include empty, short, odd and full-height columns.
  const int counts[] = {0,
                        1,
                        2,
                        3,
                        4,
                        5,
                        6,
                        7,
                        31,
                        32,
                        33,
                        63,
                        64,
                        65,
                        SCREEN_HEIGHT - 1,
                        SCREEN_HEIGHT};
  for (int shaded = 0; shaded <= 1; ++shaded) {
    for (size_t i = 0; i < sizeof counts / sizeof counts[0]; ++i) {
      int n = counts[i];
      int start = (SCREEN_HEIGHT - n) / 2;
      int x = i % 2 ? 0 : SCREEN_WIDTH - 1;
      int u = i % 2 ? TEX_SIZE - 1 : 0;
      double step = (double)TEX_SIZE / (n + 0.75);
      double pos = step * 0.375;
      if (n == SCREEN_HEIGHT) {
        step = (double)TEX_SIZE / (2 * n);
        pos = TEX_SIZE * 0.25 + 0.5 * step; // Near wall clipped at both ends.
      }
      memset(&reference, 0x55, sizeof reference);
      result = reference;
      drawColumnC(&reference.pixels[start], &texture, x, n, u, shaded, pos,
                  step);
      drawColumnAsm(&result.pixels[start], &texture, x, n, u, shaded, pos,
                    step);
      if (memcmp(&reference, &result, sizeof result) != 0) {
        fprintf(stderr, "Mismatch at count=%d, shaded=%d\n", n, shaded);
        return 0;
      }
    }
  }
  return 1;
}

static double measure(ColumnFn *draw, int limit, int frames) {
  clock_t begin = clock();
  for (int i = 0; i < frames; ++i)
    drawScene(draw, &result, i, limit);
  double elapsed = (double)(clock() - begin) / (double)CLOCKS_PER_SEC;
  return 1e6 * elapsed / frames;
}

static int compare(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

static void benchmark(int limit, int frames) {
  double c[SAMPLES], assembly[SAMPLES];
  for (int i = 0; i < SAMPLES; ++i) {
    if (i % 2 == 0) {
      c[i] = measure(drawColumnC, limit, frames);
      assembly[i] = measure(drawColumnAsm, limit, frames);
    } else {
      assembly[i] = measure(drawColumnAsm, limit, frames);
      c[i] = measure(drawColumnC, limit, frames);
    }
  }
  qsort(c, SAMPLES, sizeof *c, compare);
  qsort(assembly, SAMPLES, sizeof *assembly, compare);
  double tc = c[SAMPLES / 2], ta = assembly[SAMPLES / 2];
  printf("Height 1..%d, median per %d columns: C %.2f us, ASM %.2f us, C/ASM "
         "%.3fx\n",
         limit, SCREEN_WIDTH, tc, ta, tc / ta);
}

int main(int argc, char **argv) {
  for (uint32_t y = 0; y < TEX_SIZE; ++y)
    for (uint32_t x = 0; x < TEX_SIZE; ++x)
      texture.pixels[y][x] = 0xff000000u | (y * 0x30101u + x * 0x103u);

  if (!checkColumns())
    return EXIT_FAILURE;
  drawScene(drawColumnC, &reference, 0, SCREEN_HEIGHT);
  drawScene(drawColumnAsm, &result, 0, SCREEN_HEIGHT);
  if (memcmp(&reference, &result, sizeof result) != 0) {
    fprintf(stderr, "Scene mismatch\n");
    return EXIT_FAILURE;
  }
  puts("C and ASM outputs match.");
  if (argc == 2 && strcmp(argv[1], "--check") == 0)
    return EXIT_SUCCESS;

  benchmark(ASM_COLUMN_LIMIT, 1200);
  benchmark(SCREEN_HEIGHT, 100);
  return EXIT_SUCCESS;
}
