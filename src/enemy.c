#include "enemy.h"

#include "ai.h"
#include "raymath.h"

static bool enemy_reserve(EnemyList *list, size_t target_capacity)
{
    if (list == NULL || list->memory == NULL) {
        return false;
    }

    if (target_capacity <= list->capacity) {
        return true;
    }

    const size_t bytes = target_capacity * sizeof(*list->items);
    Enemy *new_items = NULL;

    if (list->items == NULL) {
        new_items = (Enemy *)memory_alloc(list->memory, bytes);
    } else {
        new_items = (Enemy *)memory_realloc(list->memory, list->items, bytes);
    }

    if (new_items == NULL) {
        return false;
    }

    list->items = new_items;
    list->capacity = target_capacity;
    return true;
}

static Enemy enemy_build(EnemyType type, Vector2 position, float speed_multiplier)
{
    if (speed_multiplier <= 0.0f) {
        speed_multiplier = 1.0f;
    }

    Enemy enemy = {0};
    enemy.type = type;
    enemy.position = position;

    if (type == ENEMY_TYPE_FAST) {
        enemy.speed = 185.0f * speed_multiplier;
        enemy.radius = 11.0f;
        enemy.hp = 1;
        enemy.damage = 1;
        return enemy;
    }

    if (type == ENEMY_TYPE_TANK) {
        enemy.speed = 78.0f * speed_multiplier;
        enemy.radius = 22.0f;
        enemy.hp = 6;
        enemy.damage = 2;
        return enemy;
    }

    enemy.speed = 112.0f * speed_multiplier;
    enemy.radius = 15.0f;
    enemy.hp = 2;
    enemy.damage = 1;
    return enemy;
}

static void enemy_draw_chaser_octagon(const Enemy *enemy, Color color)
{
    const float base_rotation = 22.5f;

    DrawPoly(enemy->position, 8, enemy->radius, base_rotation, color);
    DrawPolyLinesEx(enemy->position,
                    8,
                    enemy->radius,
                    base_rotation,
                    2.5f,
                    (Color){28, 8, 8, 230});

    DrawPolyLinesEx(enemy->position,
                    8,
                    enemy->radius * 0.74f,
                    base_rotation + 22.5f,
                    1.4f,
                    (Color){255, 165, 165, 170});
}

static void enemy_draw_tank_sharp(const Enemy *enemy, Color color)
{
    const float outer_radius = enemy->radius;

    DrawPoly(enemy->position, 6, outer_radius, 30.0f, color);
    DrawPolyLinesEx(enemy->position,
                    6,
                    outer_radius,
                    30.0f,
                    2.8f,
                    (Color){20, 20, 24, 240});

    DrawPoly(enemy->position,
             8,
             outer_radius * 0.74f,
             22.5f,
             (Color){112, 118, 128, 255});
    DrawPolyLinesEx(enemy->position,
                    8,
                    outer_radius * 0.74f,
                    22.5f,
                    1.6f,
                    (Color){44, 46, 54, 240});

    DrawPoly(enemy->position, 4, outer_radius * 0.34f, 45.0f, (Color){188, 196, 205, 255});
}

bool enemy_init(EnemyList *list, MemoryTracker *memory)
{
    if (list == NULL || memory == NULL) {
        return false;
    }

    list->items = NULL;
    list->count = 0U;
    list->capacity = 0U;
    list->memory = memory;
    return true;
}

bool enemy_spawn(EnemyList *list, EnemyType type, Vector2 position, float speed_multiplier)
{
    if (list == NULL || list->memory == NULL) {
        return false;
    }

    if (list->count == list->capacity) {
        const size_t next_capacity = (list->capacity == 0U) ? 32U : list->capacity * 2U;
        if (!enemy_reserve(list, next_capacity)) {
            return false;
        }
    }

    list->items[list->count] = enemy_build(type, position, speed_multiplier);
    list->count++;
    return true;
}

void enemy_update(EnemyList *list, const Player *player, float dt)
{
    if (list == NULL || player == NULL || list->items == NULL) {
        return;
    }

    for (size_t i = 0U; i < list->count; ++i) {
        ai_update_enemy(&list->items[i], player, dt);
    }
}

void enemy_draw(const EnemyList *list)
{
    if (list == NULL || list->items == NULL) {
        return;
    }

    for (size_t i = 0U; i < list->count; ++i) {
        const Enemy *enemy = &list->items[i];
        const Color color = enemy_get_color(enemy->type);

        if (enemy->type == ENEMY_TYPE_CHASER) {
            enemy_draw_chaser_octagon(enemy, color);
        } else if (enemy->type == ENEMY_TYPE_TANK) {
            enemy_draw_tank_sharp(enemy, color);
        } else {
            DrawCircleV(enemy->position, enemy->radius, color);
            DrawCircleLines((int)enemy->position.x,
                            (int)enemy->position.y,
                            enemy->radius,
                            (Color){12, 14, 18, 220});
        }
    }
}

void enemy_remove_at(EnemyList *list, size_t index)
{
    if (list == NULL || index >= list->count) {
        return;
    }

    const size_t last_index = list->count - 1U;
    if (index != last_index) {
        list->items[index] = list->items[last_index];
    }

    list->count--;
}

void enemy_clear(EnemyList *list)
{
    if (list == NULL) {
        return;
    }

    list->count = 0U;
}

void enemy_destroy(EnemyList *list)
{
    if (list == NULL) {
        return;
    }

    if (list->items != NULL && list->memory != NULL) {
        memory_free(list->memory, list->items);
    }

    list->items = NULL;
    list->count = 0U;
    list->capacity = 0U;
    list->memory = NULL;
}

int enemy_get_score_value(EnemyType type)
{
    if (type == ENEMY_TYPE_FAST) {
        return 15;
    }
    if (type == ENEMY_TYPE_TANK) {
        return 30;
    }
    return 10;
}

Color enemy_get_color(EnemyType type)
{
    if (type == ENEMY_TYPE_FAST) {
        return (Color){242, 112, 72, 255};
    }
    if (type == ENEMY_TYPE_TANK) {
        return (Color){74, 79, 88, 255};
    }
    return (Color){203, 83, 83, 255};
}
