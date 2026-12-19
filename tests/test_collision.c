#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "player.h"
#include "raycast.h"

#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expr);               \
      return false;                                                            \
    }                                                                          \
  } while (0)

static bool checkMovement(const Map *map, Vec2 spawn) {
  Player p;
  const InputState run = {.forward = 1, .running = true};
  const InputState right = {.strafe = 1};
  const double dt = 0.05;
  const double clearance = 0.18 + 0.20; // Player and barrel radii in cells.
  const double runStep = 4.0 * dt;
  const double inside = 4.5 + clearance - 0.01;

  CHECK(mapBarrels(map)->count == 2);
  CHECK(mapGetCell(map, 6, 4) == MAP_EMPTY);
  CHECK(!playerInit(&p, map, (Vec2){6.5, 4.5}));
  CHECK(!playerInit(&p, map, (Vec2){2.5, 6.5}));
  CHECK(!playerInit(&p, map, (Vec2){6.5, inside}));
  CHECK(playerInit(&p, map, (Vec2){6.5, 4.5 + clearance + 0.01}));
  CHECK(!playerInit(&p, map, (Vec2){1.1, 4.5}));

  // The center ray reaches the wall behind the first barrel.
  CHECK(playerInit(&p, map, spawn));
  RayHit hit = castRay(map, spawn, p.direction);
  CHECK(hit.mapX == 0 && hit.mapY == 4 && hit.t == 7.5);

  // The player stops in front of it even at maximum frame time and speed.
  for (int i = 0; i < 30; ++i)
    playerUpdate(&p, map, &run, dt);
  CHECK(p.position.x >= 6.5 + clearance);
  CHECK(p.position.x < 6.5 + clearance + runStep);
  CHECK(p.position.y == spawn.y);

  // Strafe past the side of the barrel, then walk around it.
  for (int i = 0; i < 8; ++i)
    playerUpdate(&p, map, &right, dt);
  for (int i = 0; i < 9; ++i)
    playerUpdate(&p, map, &run, dt);
  CHECK(p.position.x < 6.0 && p.position.y > 5.2);

  // Both endpoints are clear but the segment clips the circle.
  CHECK(playerInit(&p, map, (Vec2){6.4, inside}));
  CHECK(playerInit(&p, map, (Vec2){6.6, inside}));
  playerUpdate(&p, map, &run, dt);
  CHECK(p.position.x == 6.6);

  // A diagonal input can still slide along the free axis.
  const double nearX = 6.5 + clearance + 0.02;
  CHECK(playerInit(&p, map, (Vec2){nearX, 4.5}));
  InputState diagonal = {.forward = 1, .strafe = 1};
  playerUpdate(&p, map, &diagonal, dt);
  CHECK(p.position.x == nearX && p.position.y > 4.5);

  CHECK(playerInit(&p, map, (Vec2){2.5, 5.5}));
  for (int i = 0; i < 20; ++i)
    playerUpdate(&p, map, &right, dt);
  CHECK(p.position.y <= 6.5 - clearance);
  CHECK(p.position.y > 6.5 - clearance - 2.0 * dt);
  return true;
}

int main(int argc, char **argv) {
  if (argc != 2)
    return EXIT_FAILURE;
  Vec2 spawn;
  Map *map = mapLoad(argv[1], &spawn);
  if (!map)
    return EXIT_FAILURE;
  bool ok = checkMovement(map, spawn);
  mapDestroy(map);
  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
