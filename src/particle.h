#ifndef PARTICLE_H
#define PARTICLE_H

#include <stdbool.h>
#include <stddef.h>

#include "memory.h"
#include "raylib.h"

typedef enum ParticleType {
    PARTICLE_EXPLOSION = 0,
    PARTICLE_SPARK = 1,
    PARTICLE_HEAL = 2,
    PARTICLE_HIT = 3,
    PARTICLE_TRAIL = 4,
    PARTICLE_SCORE = 5
} ParticleType;

typedef struct Particle {
    Vector2 position;
    Vector2 velocity;
    Color color;
    Color fade_color;
    float size;
    float lifetime;
    float max_lifetime;
    float rotation;
    float rotation_speed;
    ParticleType type;
    int score_value;
} Particle;

typedef struct ParticleSystem {
    Particle *items;
    size_t count;
    size_t capacity;
    MemoryTracker *memory;
} ParticleSystem;

bool particle_init(ParticleSystem *system, MemoryTracker *memory);
void particle_update(ParticleSystem *system, float dt);
void particle_draw(const ParticleSystem *system);
void particle_clear(ParticleSystem *system);
void particle_destroy(ParticleSystem *system);

void particle_spawn_explosion(ParticleSystem *system, Vector2 position, Color color, int count);
void particle_spawn_sparks(ParticleSystem *system, Vector2 position, Color color, int count);
void particle_spawn_heal(ParticleSystem *system, Vector2 position, int count);
void particle_spawn_hit(ParticleSystem *system, Vector2 position, Vector2 direction);
void particle_spawn_score(ParticleSystem *system, Vector2 position, int score_value);
void particle_spawn_muzzle_flash(ParticleSystem *system, Vector2 position, Vector2 direction);

#endif
