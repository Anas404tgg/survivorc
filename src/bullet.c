#include "bullet.h"

#include "raymath.h"
#include "utils.h"

static bool bullet_reserve(BulletList *list, size_t target_capacity)
{
    if (list == NULL || list->memory == NULL) {
        return false;
    }

    if (target_capacity <= list->capacity) {
        return true;
    }

    const size_t bytes = target_capacity * sizeof(*list->items);
    Bullet *new_items = NULL;

    if (list->items == NULL) {
        new_items = (Bullet *)memory_alloc(list->memory, bytes);
    } else {
        new_items = (Bullet *)memory_realloc(list->memory, list->items, bytes);
    }

    if (new_items == NULL) {
        return false;
    }

    list->items = new_items;
    list->capacity = target_capacity;
    return true;
}

bool bullet_init(BulletList *list, MemoryTracker *memory)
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

bool bullet_spawn(BulletList *list,
                  Vector2 position,
                  Vector2 direction,
                  float speed,
                  int damage,
                  bool is_jam)
{
    if (list == NULL || list->memory == NULL) {
        return false;
    }

    if (list->count == list->capacity) {
        const size_t next_capacity = (list->capacity == 0U) ? 32U : list->capacity * 2U;
        if (!bullet_reserve(list, next_capacity)) {
            return false;
        }
    }

    Vector2 safe_direction = utils_safe_normalize(direction);
    if (safe_direction.x == 0.0f && safe_direction.y == 0.0f) {
        safe_direction = (Vector2){1.0f, 0.0f};
    }

    list->items[list->count] = (Bullet){
        .position = position,
        .velocity = Vector2Scale(safe_direction, speed),
        .radius = is_jam ? 5.5f : 4.0f,
        .damage = (damage <= 0) ? 1 : damage,
        .is_jam = is_jam,
    };

    list->count++;
    return true;
}

void bullet_update(BulletList *list, float dt, int screen_width, int screen_height)
{
    if (list == NULL) {
        return;
    }

    const float margin = 64.0f;
    size_t index = 0U;

    while (index < list->count) {
        Bullet *bullet = &list->items[index];
        bullet->position = Vector2Add(bullet->position, Vector2Scale(bullet->velocity, dt));

        const bool out_of_bounds = bullet->position.x < -margin ||
                                   bullet->position.x > (float)screen_width + margin ||
                                   bullet->position.y < -margin ||
                                   bullet->position.y > (float)screen_height + margin;

        if (out_of_bounds) {
            bullet_remove_at(list, index);
            continue;
        }

        index++;
    }
}

void bullet_draw(const BulletList *list)
{
    if (list == NULL || list->items == NULL) {
        return;
    }

    for (size_t i = 0U; i < list->count; ++i) {
        const Bullet *bullet = &list->items[i];
        const Vector2 tail = Vector2Subtract(
            bullet->position,
            Vector2Scale(utils_safe_normalize(bullet->velocity), bullet->radius * 2.3f));

        const Color trail_color = bullet->is_jam ? (Color){255, 95, 95, 230}
                                                 : (Color){180, 230, 255, 190};
        const Color body_color = bullet->is_jam ? (Color){255, 42, 42, 255}
                                                : (Color){235, 250, 255, 255};

        DrawLineEx(tail, bullet->position, bullet->is_jam ? 3.3f : 2.0f, trail_color);
        DrawCircleV(bullet->position, bullet->radius, body_color);
    }
}

void bullet_remove_at(BulletList *list, size_t index)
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

void bullet_clear(BulletList *list)
{
    if (list == NULL) {
        return;
    }

    list->count = 0U;
}

void bullet_destroy(BulletList *list)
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
