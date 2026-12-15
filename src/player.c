#include <math.h>

#include "player.h"

static bool canMove(const Map *map, double x, double y) {
  const double r = 0.18;

  int left = (int)floor(x - r);
  int right = (int)floor(x + r);
  int top = (int)floor(y - r);
  int bottom = (int)floor(y + r);

  return mapGetCell(map, left, top) == MAP_EMPTY &&
         mapGetCell(map, right, top) == MAP_EMPTY &&
         mapGetCell(map, left, bottom) == MAP_EMPTY &&
         mapGetCell(map, right, bottom) == MAP_EMPTY;
}

bool playerInit(Player *player, const Map *map, Vec2 spawn) {
  if (!canMove(map, spawn.x, spawn.y)) {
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

  if (canMove(map, nextX, pos->y)) {
    pos->x = nextX;
  }

  if (canMove(map, pos->x, nextY)) {
    pos->y = nextY;
  }
}
