#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>
#include <stddef.h>

#include "memory.h"
#include "player.h"
#include "raylib.h"

typedef enum EnemyType {
    ENEMY_TYPE_CHASER = 0,
    ENEMY_TYPE_FAST = 1,
    ENEMY_TYPE_TANK = 2
} EnemyType;

typedef struct Enemy {
    EnemyType type;
    Vector2 position;
    float speed;
    float radius;
    int hp;
    int damage;
} Enemy;

typedef struct EnemyList {
    Enemy *items;
    size_t count;
    size_t capacity;
    MemoryTracker *memory;
} EnemyList;

bool enemy_init(EnemyList *list, MemoryTracker *memory);
bool enemy_spawn(EnemyList *list, EnemyType type, Vector2 position, float speed_multiplier);
void enemy_update(EnemyList *list, const Player *player, float dt);
void enemy_draw(const EnemyList *list);
void enemy_remove_at(EnemyList *list, size_t index);
void enemy_clear(EnemyList *list);
void enemy_destroy(EnemyList *list);

int enemy_get_score_value(EnemyType type);
Color enemy_get_color(EnemyType type);

#endif
