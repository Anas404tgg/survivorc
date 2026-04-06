#ifndef BULLET_H
#define BULLET_H

#include <stdbool.h>
#include <stddef.h>

#include "memory.h"
#include "raylib.h"

typedef struct Bullet {
    Vector2 position;
    Vector2 velocity;
    float radius;
    int damage;
    bool is_jam;
} Bullet;

typedef struct BulletList {
    Bullet *items;
    size_t count;
    size_t capacity;
    MemoryTracker *memory;
} BulletList;

bool bullet_init(BulletList *list, MemoryTracker *memory);
bool bullet_spawn(BulletList *list,
                  Vector2 position,
                  Vector2 direction,
                  float speed,
                  int damage,
                  bool is_jam);
void bullet_update(BulletList *list, float dt, int screen_width, int screen_height);
void bullet_draw(const BulletList *list);
void bullet_remove_at(BulletList *list, size_t index);
void bullet_clear(BulletList *list);
void bullet_destroy(BulletList *list);

#endif
