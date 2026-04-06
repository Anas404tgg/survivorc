#ifndef COLLISION_H
#define COLLISION_H

#include <stdbool.h>

#include "bullet.h"
#include "enemy.h"
#include "player.h"

typedef struct CollisionStats {
    int enemies_killed;
    int player_hits;
} CollisionStats;

void collision_init(void);
CollisionStats collision_update(BulletList *bullets, EnemyList *enemies, Player *player, int *score);
void collision_draw(void);
void collision_destroy(void);

bool collision_check_circles(Vector2 center_a,
                             float radius_a,
                             Vector2 center_b,
                             float radius_b);

#endif
