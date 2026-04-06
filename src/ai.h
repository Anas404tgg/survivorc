#ifndef AI_H
#define AI_H

#include "raylib.h"

typedef struct Enemy Enemy;
typedef struct Player Player;

void ai_init(void);
Vector2 ai_direction_to_player(Vector2 from, Vector2 target);
void ai_update_enemy(Enemy *enemy, const Player *player, float dt);
void ai_draw(void);
void ai_destroy(void);

#endif
