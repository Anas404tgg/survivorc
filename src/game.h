#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#include "bullet.h"
#include "effects.h"
#include "enemy.h"
#include "memory.h"
#include "particle.h"
#include "player.h"

typedef enum GameState {
    GAME_STATE_MENU = 0,
    GAME_STATE_PLAYING = 1,
    GAME_STATE_PAUSED = 2,
    GAME_STATE_GAME_OVER = 3
} GameState;

typedef struct AbilityState {
    float purge_cooldown;
    float purge_timer;
    float purge_radius;
    float purge_flash_timer;
    int purge_last_removed;

    float jam_cooldown;
    float jam_timer;
    int jam_bullets;

    float sprint_cooldown;
    float sprint_timer;
    float sprint_duration;
    float sprint_active_timer;
} AbilityState;

typedef struct HealOrb {
    bool active;
    Vector2 position;
    float radius;
    int heal_amount;
    float spawn_timer;
    float spawn_interval;
    float pulse_time;
} HealOrb;

typedef struct ComboSystem {
    int combo_count;
    float combo_timer;
    float combo_window;
    float combo_multiplier;
    int max_combo;
} ComboSystem;

typedef struct Game {
    GameState state;
    int screen_width;
    int screen_height;

    MemoryTracker memory;
    Player player;
    BulletList bullets;
    EnemyList enemies;
    ParticleSystem particles;
    ScreenEffects effects;

    int score;
    int best_score;
    int enemies_killed;
    int score_from_kills;
    int score_from_survival;
    float elapsed_time;
    float score_multiplier;
    float survival_score_timer;

    float spawn_timer;
    float spawn_interval;
    float difficulty_timer;
    int difficulty_level;

    AbilityState abilities;
    HealOrb heal_orb;
    ComboSystem combo;

    bool highscore_dirty;
} Game;

bool game_init(Game *game, int screen_width, int screen_height);
void game_update(Game *game, float dt);
void game_draw(const Game *game);
void game_destroy(Game *game);

#endif
