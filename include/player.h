#ifndef RAYCAST_PLAYER_H
#define RAYCAST_PLAYER_H

#include <stdbool.h>

#include "input.h"
#include "map.h"
#include "vec2.h"

typedef struct {
  Vec2 position;
  Vec2 direction;
} Player;

bool playerInit(Player *player, const Map *map, Vec2 spawn);
void playerUpdate(Player *player, const Map *map, const InputState *input,
                  double deltaTime);
Vec2 playerCameraPlane(const Player *player);

#endif
