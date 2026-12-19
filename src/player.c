#include <math.h>

#include "player.h"

static double distanceToInterval(double value, double a, double b) {
  double lo = fmin(a, b);
  double hi = fmax(a, b);
  if (value < lo)
    return lo - value;
  if (value > hi)
    return value - hi;
  return 0.0;
}

// Each move changes one axis. A spawn check has identical endpoints.
static bool canMove(const Map *map, Vec2 from, double x, double y) {
  const double playerRadius = 0.18;
  const double barrelRadius = 0.20;
  const double clearance = playerRadius + barrelRadius;

  int left = (int)floor(x - playerRadius);
  int right = (int)floor(x + playerRadius);
  int top = (int)floor(y - playerRadius);
  int bottom = (int)floor(y + playerRadius);

  if (mapGetCell(map, left, top) != MAP_EMPTY ||
      mapGetCell(map, right, top) != MAP_EMPTY ||
      mapGetCell(map, left, bottom) != MAP_EMPTY ||
      mapGetCell(map, right, bottom) != MAP_EMPTY)
    return false;

  const Barrels *barrels = mapBarrels(map);
  for (int i = 0; i < barrels->count; ++i) {
    Vec2 b = barrels->pos[i];

    // Closest point on the step catches grazing hits between endpoints.
    double dx = distanceToInterval(b.x, from.x, x);
    double dy = distanceToInterval(b.y, from.y, y);
    if (dx * dx + dy * dy < clearance * clearance)
      return false;
  }
  return true;
}

bool playerInit(Player *player, const Map *map, Vec2 spawn) {
  if (!canMove(map, spawn, spawn.x, spawn.y)) {
    return false;
  }

  player->position = spawn;
  player->direction = (Vec2){-1.0, 0.0};

  return true;
}

Vec2 playerCameraPlane(const Player *player) {
  const double scale = 0.66;
  Vec2 d = player->direction;

  return (Vec2){scale * d.y, -scale * d.x};
}

static Vec2 rotate(Vec2 v, double angle) {
  double c = cos(angle);
  double s = sin(angle);

  return (Vec2){c * v.x - s * v.y, s * v.x + c * v.y};
}

void playerUpdate(Player *player, const Map *map, const InputState *input,
                  double deltaTime) {
  const double walkSpeed = 2.0;
  const double runSpeed = 4.0;
  const double rotationSpeed = 2.0;
  const double mouseSensitivity = 0.0025;

  double angle = input->turn * rotationSpeed * deltaTime -
                 input->mouseDX * mouseSensitivity;

  if (angle != 0.0) {
    player->direction = rotate(player->direction, angle);
  }

  Vec2 d = player->direction;
  Vec2 move = {input->forward * d.x + input->strafe * d.y,
               input->forward * d.y - input->strafe * d.x};

  double length = hypot(move.x, move.y);

  if (length == 0.0) {
    return;
  }

  double speed = input->running ? runSpeed : walkSpeed;
  double step = speed * deltaTime / length;

  Vec2 *pos = &player->position;

  double nextX = pos->x + move.x * step;
  double nextY = pos->y + move.y * step;

  if (canMove(map, *pos, nextX, pos->y)) {
    pos->x = nextX;
  }

  if (canMove(map, *pos, pos->x, nextY)) {
    pos->y = nextY;
  }
}
