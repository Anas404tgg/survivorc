#include "particle.h"

#include "utils.h"

#include <math.h>
#include <stdio.h>

#define PARTICLE_INITIAL_CAPACITY 256

static bool particle_reserve(ParticleSystem *system, size_t target_capacity)
{
    if (system == NULL || system->memory == NULL) {
        return false;
    }

    if (target_capacity <= system->capacity) {
        return true;
    }

    const size_t bytes = target_capacity * sizeof(*system->items);
    Particle *new_items = NULL;

    if (system->items == NULL) {
        new_items = (Particle *)memory_alloc(system->memory, bytes);
    } else {
        new_items = (Particle *)memory_realloc(system->memory, system->items, bytes);
    }

    if (new_items == NULL) {
        return false;
    }

    system->items = new_items;
    system->capacity = target_capacity;
    return true;
}

static bool particle_add(ParticleSystem *system, const Particle *p)
{
    if (system == NULL || p == NULL) {
        return false;
    }

    if (system->count >= system->capacity) {
        const size_t new_cap = (system->capacity == 0) ? PARTICLE_INITIAL_CAPACITY : system->capacity * 2;
        if (!particle_reserve(system, new_cap)) {
            return false;
        }
    }

    system->items[system->count] = *p;
    system->count++;
    return true;
}

static void particle_remove_at(ParticleSystem *system, size_t index)
{
    if (system == NULL || index >= system->count) {
        return;
    }

    const size_t last = system->count - 1;
    if (index != last) {
        system->items[index] = system->items[last];
    }
    system->count--;
}

static Color particle_lerp_color(Color a, Color b, float t)
{
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t),
        (unsigned char)(a.a + (b.a - a.a) * t)
    };
}

bool particle_init(ParticleSystem *system, MemoryTracker *memory)
{
    if (system == NULL || memory == NULL) {
        return false;
    }

    system->items = NULL;
    system->count = 0;
    system->capacity = 0;
    system->memory = memory;

    return particle_reserve(system, PARTICLE_INITIAL_CAPACITY);
}

void particle_update(ParticleSystem *system, float dt)
{
    if (system == NULL || system->items == NULL) {
        return;
    }

    size_t i = 0;
    while (i < system->count) {
        Particle *p = &system->items[i];

        p->lifetime -= dt;
        if (p->lifetime <= 0.0f) {
            particle_remove_at(system, i);
            continue;
        }

        p->position.x += p->velocity.x * dt;
        p->position.y += p->velocity.y * dt;

        p->velocity.x *= 0.98f;
        p->velocity.y *= 0.98f;

        if (p->type == PARTICLE_EXPLOSION || p->type == PARTICLE_SPARK) {
            p->velocity.y += 120.0f * dt;
        }

        if (p->type == PARTICLE_SCORE) {
            p->velocity.y -= 40.0f * dt;
        }

        if (p->type == PARTICLE_HEAL) {
            p->velocity.y -= 80.0f * dt;
        }

        p->rotation += p->rotation_speed * dt;

        i++;
    }
}

void particle_draw(const ParticleSystem *system)
{
    if (system == NULL || system->items == NULL) {
        return;
    }

    for (size_t i = 0; i < system->count; i++) {
        const Particle *p = &system->items[i];
        const float life_ratio = p->lifetime / p->max_lifetime;
        const Color current_color = particle_lerp_color(p->fade_color, p->color, life_ratio);

        if (p->type == PARTICLE_SCORE) {
            char buf[32];
            snprintf(buf, sizeof(buf), "+%d", p->score_value);
            const int font_size = 18 + (int)(life_ratio * 6.0f);
            const int text_width = MeasureText(buf, font_size);
            DrawText(buf, 
                     (int)p->position.x - text_width / 2, 
                     (int)p->position.y, 
                     font_size, 
                     current_color);
        } else if (p->type == PARTICLE_HEAL) {
            DrawCircleV(p->position, p->size * life_ratio, current_color);
            DrawCircleV(p->position, p->size * life_ratio * 0.5f, WHITE);
        } else if (p->type == PARTICLE_HIT || p->type == PARTICLE_TRAIL) {
            const float size = p->size * (0.3f + life_ratio * 0.7f);
            DrawCircleV(p->position, size, current_color);
        } else {
            const float size = p->size * life_ratio;
            if (p->type == PARTICLE_SPARK) {
                DrawRectanglePro(
                    (Rectangle){p->position.x, p->position.y, size * 2.5f, size * 0.8f},
                    (Vector2){size * 1.25f, size * 0.4f},
                    p->rotation * (180.0f / 3.14159f),
                    current_color
                );
            } else {
                DrawPoly(p->position, 6, size, p->rotation * (180.0f / 3.14159f), current_color);
            }
        }
    }
}

void particle_clear(ParticleSystem *system)
{
    if (system != NULL) {
        system->count = 0;
    }
}

void particle_destroy(ParticleSystem *system)
{
    if (system == NULL) {
        return;
    }

    if (system->items != NULL && system->memory != NULL) {
        memory_free(system->memory, system->items);
    }

    system->items = NULL;
    system->count = 0;
    system->capacity = 0;
    system->memory = NULL;
}

void particle_spawn_explosion(ParticleSystem *system, Vector2 position, Color color, int count)
{
    if (system == NULL || count <= 0) {
        return;
    }

    for (int i = 0; i < count; i++) {
        const float angle = utils_random_range(0.0f, 6.28318f);
        const float speed = utils_random_range(80.0f, 220.0f);

        Particle p = {
            .position = position,
            .velocity = {cosf(angle) * speed, sinf(angle) * speed},
            .color = color,
            .fade_color = (Color){color.r, color.g, color.b, 0},
            .size = utils_random_range(4.0f, 9.0f),
            .lifetime = utils_random_range(0.3f, 0.7f),
            .max_lifetime = 0.7f,
            .rotation = utils_random_range(0.0f, 6.28f),
            .rotation_speed = utils_random_range(-8.0f, 8.0f),
            .type = PARTICLE_EXPLOSION,
            .score_value = 0
        };
        p.max_lifetime = p.lifetime;

        particle_add(system, &p);
    }
}

void particle_spawn_sparks(ParticleSystem *system, Vector2 position, Color color, int count)
{
    if (system == NULL || count <= 0) {
        return;
    }

    for (int i = 0; i < count; i++) {
        const float angle = utils_random_range(0.0f, 6.28318f);
        const float speed = utils_random_range(120.0f, 300.0f);

        Particle p = {
            .position = position,
            .velocity = {cosf(angle) * speed, sinf(angle) * speed - 40.0f},
            .color = color,
            .fade_color = (Color){255, 200, 100, 0},
            .size = utils_random_range(2.5f, 5.0f),
            .lifetime = utils_random_range(0.2f, 0.5f),
            .max_lifetime = 0.5f,
            .rotation = angle,
            .rotation_speed = utils_random_range(-10.0f, 10.0f),
            .type = PARTICLE_SPARK,
            .score_value = 0
        };
        p.max_lifetime = p.lifetime;

        particle_add(system, &p);
    }
}

void particle_spawn_heal(ParticleSystem *system, Vector2 position, int count)
{
    if (system == NULL || count <= 0) {
        return;
    }

    for (int i = 0; i < count; i++) {
        const float offset_x = utils_random_range(-12.0f, 12.0f);
        const float offset_y = utils_random_range(-8.0f, 8.0f);

        Particle p = {
            .position = {position.x + offset_x, position.y + offset_y},
            .velocity = {utils_random_range(-15.0f, 15.0f), utils_random_range(-40.0f, -80.0f)},
            .color = (Color){88, 255, 134, 255},
            .fade_color = (Color){180, 255, 200, 0},
            .size = utils_random_range(3.0f, 6.0f),
            .lifetime = utils_random_range(0.5f, 0.9f),
            .max_lifetime = 0.9f,
            .rotation = 0.0f,
            .rotation_speed = 0.0f,
            .type = PARTICLE_HEAL,
            .score_value = 0
        };
        p.max_lifetime = p.lifetime;

        particle_add(system, &p);
    }
}

void particle_spawn_hit(ParticleSystem *system, Vector2 position, Vector2 direction)
{
    if (system == NULL) {
        return;
    }

    for (int i = 0; i < 5; i++) {
        const float spread = utils_random_range(-0.5f, 0.5f);
        const float speed = utils_random_range(80.0f, 150.0f);
        const float dir_x = direction.x + spread;
        const float dir_y = direction.y + spread;

        Particle p = {
            .position = position,
            .velocity = {dir_x * speed, dir_y * speed},
            .color = (Color){255, 230, 180, 255},
            .fade_color = (Color){255, 150, 50, 0},
            .size = utils_random_range(2.0f, 4.0f),
            .lifetime = utils_random_range(0.1f, 0.25f),
            .max_lifetime = 0.25f,
            .rotation = 0.0f,
            .rotation_speed = 0.0f,
            .type = PARTICLE_HIT,
            .score_value = 0
        };
        p.max_lifetime = p.lifetime;

        particle_add(system, &p);
    }
}

void particle_spawn_score(ParticleSystem *system, Vector2 position, int score_value)
{
    if (system == NULL || score_value <= 0) {
        return;
    }

    Particle p = {
        .position = {position.x, position.y - 20.0f},
        .velocity = {utils_random_range(-10.0f, 10.0f), -60.0f},
        .color = (Color){255, 240, 120, 255},
        .fade_color = (Color){255, 200, 80, 0},
        .size = 0.0f,
        .lifetime = 1.0f,
        .max_lifetime = 1.0f,
        .rotation = 0.0f,
        .rotation_speed = 0.0f,
        .type = PARTICLE_SCORE,
        .score_value = score_value
    };

    particle_add(system, &p);
}

void particle_spawn_muzzle_flash(ParticleSystem *system, Vector2 position, Vector2 direction)
{
    if (system == NULL) {
        return;
    }

    for (int i = 0; i < 4; i++) {
        const float spread = utils_random_range(-0.3f, 0.3f);
        const float speed = utils_random_range(150.0f, 280.0f);

        Particle p = {
            .position = position,
            .velocity = {(direction.x + spread) * speed, (direction.y + spread) * speed},
            .color = (Color){255, 250, 200, 255},
            .fade_color = (Color){255, 180, 80, 0},
            .size = utils_random_range(2.0f, 3.5f),
            .lifetime = utils_random_range(0.05f, 0.12f),
            .max_lifetime = 0.12f,
            .rotation = 0.0f,
            .rotation_speed = 0.0f,
            .type = PARTICLE_TRAIL,
            .score_value = 0
        };
        p.max_lifetime = p.lifetime;

        particle_add(system, &p);
    }
}
