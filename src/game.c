2#include "game.h"

#include "ai.h"
#include "collision.h"
#include "ui.h"
#include "utils.h"

#include "rlgl.h"

#include <math.h>
#include <stdio.h>

#define GAME_HIGHSCORE_FILE "highscore.dat"
#define SCORE_MULTIPLIER_STEP_TIME 18.0f
#define SCORE_MULTIPLIER_STEP_VALUE 0.2f
#define SCORE_MULTIPLIER_MAX 3.0f
#define SURVIVAL_SCORE_INTERVAL 1.0f
#define SURVIVAL_SCORE_BASE 2
#define KILL_SCORE_BASE 25
#define PURGE_FLASH_DURATION 0.45f
#define PURGE_COOLDOWN_TIME 15.0f
#define PURGE_RADIUS 170.0f
#define JAM_BULLETS_PER_CHARGE 12
#define JAM_BULLET_DAMAGE 999
#define JAM_CHARGE_DURATION 18.0f
#define SPRINT_COOLDOWN 9.5f
#define SPRINT_DURATION 1.0f
#define SPRINT_SPEED_MULTIPLIER 2.0f
#define HEAL_ORB_MIN_SPAWN_INTERVAL 8.0f
#define HEAL_ORB_MAX_SPAWN_INTERVAL 12.0f
#define HEAL_ORB_RADIUS 16.0f
#define HEAL_ORB_HEAL_AMOUNT 2
#define HEAL_ORB_MIN_PLAYER_DISTANCE 130.0f
#define HEAL_ORB_PICKUP_EXTRA_RADIUS 10.0f
#define HEAL_ORB_MAGNET_RADIUS 150.0f
#define HEAL_ORB_MAGNET_SPEED 240.0f
#define COMBO_WINDOW 1.5f
#define COMBO_MAX_MULTIPLIER 2.5f
#define SCREEN_SHAKE_DAMAGE 6.0f
#define SCREEN_SHAKE_DURATION 0.15f

static int game_load_highscore(void)
{
    FILE *file = fopen(GAME_HIGHSCORE_FILE, "rb");
    if (file == NULL) {
        return 0;
    }

    int highscore = 0;
    const size_t read_count = fread(&highscore, sizeof(highscore), 1U, file);
    fclose(file);

    if (read_count != 1U || highscore < 0) {
        return 0;
    }

    return highscore;
}

static void game_save_highscore(int highscore)
{
    if (highscore < 0) {
        highscore = 0;
    }

    FILE *file = fopen(GAME_HIGHSCORE_FILE, "wb");
    if (file == NULL) {
        return;
    }

    (void)fwrite(&highscore, sizeof(highscore), 1U, file);
    fclose(file);
}

static int game_scale_points(int base_points, float multiplier)
{
    if (base_points <= 0) {
        return 0;
    }

    int scaled_points = (int)((float)base_points * multiplier + 0.5f);
    if (scaled_points < 1) {
        scaled_points = 1;
    }

    return scaled_points;
}

static float game_compute_score_multiplier(float elapsed_time)
{
    if (elapsed_time <= 0.0f) {
        return 1.0f;
    }

    const int steps = (int)(elapsed_time / SCORE_MULTIPLIER_STEP_TIME);
    float multiplier = 1.0f + (float)steps * SCORE_MULTIPLIER_STEP_VALUE;

    if (multiplier > SCORE_MULTIPLIER_MAX) {
        multiplier = SCORE_MULTIPLIER_MAX;
    }

    return multiplier;
}

static float game_roll_heal_orb_interval(void)
{
    return utils_random_range(HEAL_ORB_MIN_SPAWN_INTERVAL, HEAL_ORB_MAX_SPAWN_INTERVAL);
}

static void game_spawn_heal_orb(Game *game)
{
    if (game == NULL) {
        return;
    }

    Vector2 selected_position = {0.0f, 0.0f};
    bool found_safe_position = false;
    const float min_distance_sq =
        HEAL_ORB_MIN_PLAYER_DISTANCE * HEAL_ORB_MIN_PLAYER_DISTANCE;

    for (int attempt = 0; attempt < 16; ++attempt) {
        const Vector2 candidate = {
            utils_random_range(40.0f, (float)game->screen_width - 40.0f),
            utils_random_range(50.0f, (float)game->screen_height - 40.0f)};

        const float dx = candidate.x - game->player.position.x;
        const float dy = candidate.y - game->player.position.y;
        const float distance_sq = dx * dx + dy * dy;

        selected_position = candidate;
        if (distance_sq >= min_distance_sq) {
            found_safe_position = true;
            break;
        }
    }

    if (!found_safe_position) {
        selected_position = (Vector2){utils_random_range(40.0f, (float)game->screen_width - 40.0f),
                                      utils_random_range(50.0f,
                                                         (float)game->screen_height - 40.0f)};
    }

    game->heal_orb.position = selected_position;
    game->heal_orb.active = true;
}

static void game_update_heal_orb(Game *game, float dt)
{
    if (game == NULL) {
        return;
    }

    if (!game->heal_orb.active) {
        game->heal_orb.spawn_timer += dt;
        if (game->heal_orb.spawn_timer >= game->heal_orb.spawn_interval) {
            game->heal_orb.spawn_timer = 0.0f;
            game_spawn_heal_orb(game);
        }
        return;
    }

    game->heal_orb.pulse_time += dt;

    const Vector2 to_player = {
        game->player.position.x - game->heal_orb.position.x,
        game->player.position.y - game->heal_orb.position.y};
    const float distance_sq = to_player.x * to_player.x + to_player.y * to_player.y;

    if (distance_sq <= HEAL_ORB_MAGNET_RADIUS * HEAL_ORB_MAGNET_RADIUS &&
        distance_sq > 0.0001f) {
        const Vector2 direction = utils_safe_normalize(to_player);
        game->heal_orb.position.x += direction.x * HEAL_ORB_MAGNET_SPEED * dt;
        game->heal_orb.position.y += direction.y * HEAL_ORB_MAGNET_SPEED * dt;

        game->heal_orb.position.x =
            utils_clampf(game->heal_orb.position.x,
                         game->heal_orb.radius,
                         (float)game->screen_width - game->heal_orb.radius);
        game->heal_orb.position.y =
            utils_clampf(game->heal_orb.position.y,
                         game->heal_orb.radius,
                         (float)game->screen_height - game->heal_orb.radius);
    }

    if (collision_check_circles(game->player.position,
                                game->player.radius,
                                game->heal_orb.position,
                                game->heal_orb.radius + HEAL_ORB_PICKUP_EXTRA_RADIUS)) {
        if (game->player.hp < game->player.max_hp) {
            game->player.hp += game->heal_orb.heal_amount;
            particle_spawn_heal(&game->particles, game->heal_orb.position, 8);
        }

        if (game->player.hp > game->player.max_hp) {
            game->player.hp = game->player.max_hp;
        }

        game->heal_orb.active = false;
        game->heal_orb.pulse_time = 0.0f;
        game->heal_orb.spawn_timer = 0.0f;
        game->heal_orb.spawn_interval = game_roll_heal_orb_interval();
    }
}

static EnemyType game_pick_enemy_type(int difficulty_level)
{
    const int roll = utils_random_int(0, 99);

    int tank_weight = 4 + difficulty_level * 2;
    if (tank_weight > 28) {
        tank_weight = 28;
    }

    int fast_weight = 20 + difficulty_level * 2;
    if (fast_weight > 48) {
        fast_weight = 48;
    }

    if (roll < tank_weight) {
        return ENEMY_TYPE_TANK;
    }

    if (roll < tank_weight + fast_weight) {
        return ENEMY_TYPE_FAST;
    }

    return ENEMY_TYPE_CHASER;
}

static bool game_start_requested(void)
{
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
           IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
           IsKeyDown(KEY_ENTER) || IsKeyDown(KEY_KP_ENTER) || IsKeyDown(KEY_SPACE);
}

static void game_toggle_fullscreen_safely(Game *game)
{
    static int windowed_width = 1280;
    static int windowed_height = 720;
    static int windowed_pos_x = 80;
    static int windowed_pos_y = 60;

    if (game == NULL) {
        return;
    }

    if (!IsWindowFullscreen()) {
        windowed_width = GetScreenWidth();
        windowed_height = GetScreenHeight();

        const Vector2 window_pos = GetWindowPosition();
        windowed_pos_x = (int)window_pos.x;
        windowed_pos_y = (int)window_pos.y;

        const int monitor = GetCurrentMonitor();
        const int monitor_width = GetMonitorWidth(monitor);
        const int monitor_height = GetMonitorHeight(monitor);

        SetWindowSize(monitor_width, monitor_height);
        ToggleFullscreen();
    } else {
        ToggleFullscreen();
        SetWindowSize(windowed_width, windowed_height);
        SetWindowPosition(windowed_pos_x, windowed_pos_y);
    }

    game->screen_width = GetScreenWidth();
    game->screen_height = GetScreenHeight();
}

static int game_execute_purge(Game *game)
{
    if (game == NULL) {
        return 0;
    }

    const float radius_sq = game->abilities.purge_radius * game->abilities.purge_radius;
    int removed_count = 0;

    size_t index = 0U;
    while (index < game->enemies.count) {
        const Enemy *enemy = &game->enemies.items[index];
        const float dx = enemy->position.x - game->player.position.x;
        const float dy = enemy->position.y - game->player.position.y;
        const float distance_sq = dx * dx + dy * dy;

        if (distance_sq > radius_sq) {
            index++;
            continue;
        }

        particle_spawn_explosion(&game->particles, enemy->position, 
                                 enemy_get_color(enemy->type), 12);
        enemy_remove_at(&game->enemies, index);
        removed_count++;
    }

    if (removed_count > 0) {
        effects_shake(&game->effects, 8.0f, 0.25f);
        effects_flash(&game->effects, (Color){130, 226, 255, 255}, 0.3f, 0.15f);
    }

    return removed_count;
}

static void game_spawn_wave(Game *game, int count)
{
    if (game == NULL || count <= 0) {
        return;
    }

    const float speed_multiplier = 1.0f + (float)(game->difficulty_level - 1) * 0.075f;

    for (int i = 0; i < count; ++i) {
        const EnemyType type = game_pick_enemy_type(game->difficulty_level);
        const Vector2 spawn_position =
            utils_random_spawn_position(game->screen_width, game->screen_height, 36.0f);

        if (!enemy_spawn(&game->enemies, type, spawn_position, speed_multiplier)) {
            break;
        }
    }
}

static void game_init_abilities(AbilityState *abilities)
{
    abilities->purge_cooldown = PURGE_COOLDOWN_TIME;
    abilities->purge_timer = 0.0f;
    abilities->purge_radius = PURGE_RADIUS;
    abilities->purge_flash_timer = 0.0f;
    abilities->purge_last_removed = 0;

    abilities->jam_cooldown = JAM_CHARGE_DURATION;
    abilities->jam_timer = 0.0f;
    abilities->jam_bullets = 0;

    abilities->sprint_cooldown = SPRINT_COOLDOWN;
    abilities->sprint_timer = 0.0f;
    abilities->sprint_duration = SPRINT_DURATION;
    abilities->sprint_active_timer = 0.0f;
}

static void game_init_heal_orb(HealOrb *orb)
{
    orb->active = false;
    orb->position = (Vector2){0.0f, 0.0f};
    orb->radius = HEAL_ORB_RADIUS;
    orb->heal_amount = HEAL_ORB_HEAL_AMOUNT;
    orb->spawn_timer = 0.0f;
    orb->spawn_interval = game_roll_heal_orb_interval();
    orb->pulse_time = 0.0f;
}

static void game_init_combo(ComboSystem *combo)
{
    combo->combo_count = 0;
    combo->combo_timer = 0.0f;
    combo->combo_window = COMBO_WINDOW;
    combo->combo_multiplier = 1.0f;
    combo->max_combo = 0;
}

static void game_prepare_run(Game *game)
{
    player_reset(&game->player, game->screen_width, game->screen_height);
    bullet_clear(&game->bullets);
    enemy_clear(&game->enemies);
    particle_clear(&game->particles);

    game->score = 0;
    game->enemies_killed = 0;
    game->score_from_kills = 0;
    game->score_from_survival = 0;
    game->elapsed_time = 0.0f;
    game->score_multiplier = 1.0f;
    game->survival_score_timer = 0.0f;
    game->spawn_timer = 0.0f;
    game->spawn_interval = 1.25f;
    game->difficulty_timer = 0.0f;
    game->difficulty_level = 1;

    game_init_abilities(&game->abilities);
    game_init_heal_orb(&game->heal_orb);
    game_init_combo(&game->combo);

    effects_fade_in(&game->effects, BLACK, 0.4f);

    game_spawn_wave(game, 4);
}

bool game_init(Game *game, int screen_width, int screen_height)
{
    if (game == NULL) {
        return false;
    }

    *game = (Game){0};

    game->screen_width = screen_width;
    game->screen_height = screen_height;
    game->state = GAME_STATE_MENU;
    game->best_score = game_load_highscore();
    game->highscore_dirty = false;

    if (!memory_init(&game->memory)) {
        return false;
    }

    if (!bullet_init(&game->bullets, &game->memory)) {
        memory_destroy(&game->memory);
        return false;
    }

    if (!enemy_init(&game->enemies, &game->memory)) {
        bullet_destroy(&game->bullets);
        memory_destroy(&game->memory);
        return false;
    }

    if (!particle_init(&game->particles, &game->memory)) {
        enemy_destroy(&game->enemies);
        bullet_destroy(&game->bullets);
        memory_destroy(&game->memory);
        return false;
    }

    player_init(&game->player, screen_width, screen_height);
    effects_init(&game->effects);
    game_init_abilities(&game->abilities);
    game_init_heal_orb(&game->heal_orb);
    game_init_combo(&game->combo);

    utils_init();
    ai_init();
    collision_init();
    ui_init(screen_width, screen_height);

    effects_fade_in(&game->effects, BLACK, 0.6f);

    return true;
}

static void game_update_abilities(Game *game, float dt)
{
    AbilityState *ab = &game->abilities;

    if (ab->jam_timer < ab->jam_cooldown) {
        ab->jam_timer += dt;
        if (ab->jam_timer > ab->jam_cooldown) {
            ab->jam_timer = ab->jam_cooldown;
        }
    }

    if ((IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) &&
        ab->jam_timer >= ab->jam_cooldown) {
        ab->jam_bullets = JAM_BULLETS_PER_CHARGE;
        ab->jam_timer = 0.0f;
    }

    ab->purge_timer += dt;
    if (ab->purge_timer > ab->purge_cooldown) {
        ab->purge_timer = ab->purge_cooldown;
    }

    if (ab->purge_flash_timer > 0.0f) {
        ab->purge_flash_timer -= dt;
        if (ab->purge_flash_timer < 0.0f) {
            ab->purge_flash_timer = 0.0f;
        }
    }

    if (IsKeyPressed(KEY_Q) && ab->purge_timer >= ab->purge_cooldown) {
        ab->purge_last_removed = game_execute_purge(game);
        if (ab->purge_last_removed > 0) {
            game->enemies_killed += ab->purge_last_removed;
            const int base_purge_points = ab->purge_last_removed * KILL_SCORE_BASE;
            const float combo_mult = game->combo.combo_multiplier;
            game->score_from_kills += game_scale_points(base_purge_points, 
                                                        game->score_multiplier * combo_mult);
        }
        ab->purge_timer = 0.0f;
        ab->purge_flash_timer = PURGE_FLASH_DURATION;
    }
}

static void game_update_sprint(Game *game, float dt)
{
    AbilityState *ab = &game->abilities;

    if (ab->sprint_timer < ab->sprint_cooldown) {
        ab->sprint_timer += dt;
        if (ab->sprint_timer > ab->sprint_cooldown) {
            ab->sprint_timer = ab->sprint_cooldown;
        }
    }

    const bool sprint_requested = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT);
    if (sprint_requested && ab->sprint_timer >= ab->sprint_cooldown &&
        ab->sprint_active_timer <= 0.0f) {
        ab->sprint_active_timer = ab->sprint_duration;
        ab->sprint_timer = 0.0f;
    }
}

static void game_update_player(Game *game, float dt)
{
    const float base_speed = game->player.speed;

    if (game->abilities.sprint_active_timer > 0.0f) {
        game->player.speed = base_speed * SPRINT_SPEED_MULTIPLIER;
    }

    player_update(&game->player, dt, game->screen_width, game->screen_height);
    game->player.speed = base_speed;

    if (game->abilities.sprint_active_timer > 0.0f) {
        game->abilities.sprint_active_timer -= dt;
        if (game->abilities.sprint_active_timer < 0.0f) {
            game->abilities.sprint_active_timer = 0.0f;
        }
    }
}

static void game_update_shooting(Game *game)
{
    if (!player_can_shoot(&game->player)) {
        return;
    }

    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !IsKeyDown(KEY_SPACE)) {
        return;
    }

    const Vector2 shoot_dir = player_get_shoot_direction(&game->player);
    const Vector2 muzzle = player_get_muzzle_position(&game->player);
    const bool use_jam = game->abilities.jam_bullets > 0;
    const int damage = use_jam ? JAM_BULLET_DAMAGE : 1;

    if (bullet_spawn(&game->bullets, muzzle, shoot_dir, 680.0f, damage, use_jam)) {
        player_register_shot(&game->player);
        particle_spawn_muzzle_flash(&game->particles, muzzle, shoot_dir);

        if (use_jam) {
            game->abilities.jam_bullets--;
        }
    }
}

static void game_update_combo(Game *game, float dt)
{
    ComboSystem *combo = &game->combo;

    if (combo->combo_timer > 0.0f) {
        combo->combo_timer -= dt;
        if (combo->combo_timer <= 0.0f) {
            combo->combo_timer = 0.0f;
            combo->combo_count = 0;
            combo->combo_multiplier = 1.0f;
        }
    }
}

static void game_register_kill(Game *game, Vector2 position, EnemyType type)
{
    ComboSystem *combo = &game->combo;

    combo->combo_count++;
    combo->combo_timer = combo->combo_window;

    if (combo->combo_count > combo->max_combo) {
        combo->max_combo = combo->combo_count;
    }

    combo->combo_multiplier = 1.0f + (float)(combo->combo_count - 1) * 0.15f;
    if (combo->combo_multiplier > COMBO_MAX_MULTIPLIER) {
        combo->combo_multiplier = COMBO_MAX_MULTIPLIER;
    }

    const int base_points = enemy_get_score_value(type);
    const int final_points = game_scale_points(base_points, 
                                               game->score_multiplier * combo->combo_multiplier);
    game->score_from_kills += final_points;
    game->enemies_killed++;

    particle_spawn_explosion(&game->particles, position, enemy_get_color(type), 8);
    particle_spawn_sparks(&game->particles, position, (Color){255, 200, 100, 255}, 5);
    particle_spawn_score(&game->particles, position, final_points);

    if (combo->combo_count >= 3) {
        effects_shake(&game->effects, 3.0f + (float)combo->combo_count * 0.5f, 0.08f);
    }
}

static void game_update_collisions(Game *game)
{
    size_t bullet_idx = 0;
    while (bullet_idx < game->bullets.count) {
        bool hit = false;
        size_t enemy_idx = 0;

        while (enemy_idx < game->enemies.count) {
            Enemy *enemy = &game->enemies.items[enemy_idx];
            Bullet *bullet = &game->bullets.items[bullet_idx];

            if (collision_check_circles(bullet->position, bullet->radius,
                                        enemy->position, enemy->radius)) {
                enemy->hp -= bullet->damage;

                particle_spawn_hit(&game->particles, bullet->position,
                    utils_safe_normalize((Vector2){
                        bullet->velocity.x, bullet->velocity.y
                    }));

                bullet_remove_at(&game->bullets, bullet_idx);
                hit = true;

                if (enemy->hp <= 0) {
                    game_register_kill(game, enemy->position, enemy->type);
                    enemy_remove_at(&game->enemies, enemy_idx);
                }
                break;
            }
            enemy_idx++;
        }

        if (!hit) {
            bullet_idx++;
        }
    }

    size_t enemy_idx = 0;
    while (enemy_idx < game->enemies.count) {
        Enemy *enemy = &game->enemies.items[enemy_idx];

        if (collision_check_circles(enemy->position, enemy->radius,
                                    game->player.position, game->player.radius)) {
            const int hp_before = game->player.hp;
            player_take_damage(&game->player, enemy->damage);

            if (game->player.hp < hp_before) {
                effects_shake(&game->effects, SCREEN_SHAKE_DAMAGE, SCREEN_SHAKE_DURATION);
                effects_flash(&game->effects, (Color){255, 80, 80, 255}, 0.25f, 0.1f);
            }

            enemy_remove_at(&game->enemies, enemy_idx);
            continue;
        }
        enemy_idx++;
    }
}

static void game_update_spawning(Game *game, float dt)
{
    game->spawn_timer += dt;
    game->difficulty_timer += dt;

    while (game->spawn_timer >= game->spawn_interval) {
        game->spawn_timer -= game->spawn_interval;
        game_spawn_wave(game, 1 + game->difficulty_level / 4);
    }

    while (game->difficulty_timer >= 9.0f) {
        game->difficulty_timer -= 9.0f;
        game->difficulty_level++;
        game->spawn_interval *= 0.92f;
        if (game->spawn_interval < 0.24f) {
            game->spawn_interval = 0.24f;
        }
    }
}

static void game_update_scoring(Game *game, float dt)
{
    game->elapsed_time += dt;
    game->score_multiplier = game_compute_score_multiplier(game->elapsed_time);

    game->survival_score_timer += dt;
    while (game->survival_score_timer >= SURVIVAL_SCORE_INTERVAL) {
        game->survival_score_timer -= SURVIVAL_SCORE_INTERVAL;
        game->score_from_survival += game_scale_points(SURVIVAL_SCORE_BASE, game->score_multiplier);
    }

    game->score = game->score_from_kills + game->score_from_survival;

    if (game->score > game->best_score) {
        game->best_score = game->score;
        game->highscore_dirty = true;
    }
}

void game_update(Game *game, float dt)
{
    if (game == NULL) {
        return;
    }

    if (dt < 0.0f) {
        dt = 0.0f;
    }

    if (IsKeyPressed(KEY_F)) {
        game_toggle_fullscreen_safely(game);
    }

    game->screen_width = GetScreenWidth();
    game->screen_height = GetScreenHeight();

    effects_update(&game->effects, dt);
    utils_update(dt);
    ui_update(dt);
    particle_update(&game->particles, dt);

    if (game->state == GAME_STATE_MENU) {
        if (game_start_requested()) {
            game_prepare_run(game);
            game->state = GAME_STATE_PLAYING;
        }
        return;
    }

    if (game->state == GAME_STATE_PAUSED) {
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
            game->state = GAME_STATE_PLAYING;
        }
        if (IsKeyPressed(KEY_M)) {
            game->state = GAME_STATE_MENU;
        }
        return;
    }

    if (game->state == GAME_STATE_GAME_OVER) {
        if (game_start_requested()) {
            game_prepare_run(game);
            game->state = GAME_STATE_PLAYING;
        } else if (IsKeyPressed(KEY_M)) {
            game->state = GAME_STATE_MENU;
        }
        return;
    }

    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
        game->state = GAME_STATE_PAUSED;
        return;
    }

    const float time_scale = effects_get_time_scale(&game->effects);
    const float scaled_dt = dt * time_scale;

    game_update_abilities(game, scaled_dt);
    game_update_sprint(game, scaled_dt);
    game_update_player(game, scaled_dt);
    game_update_shooting(game);
    game_update_heal_orb(game, scaled_dt);
    game_update_combo(game, scaled_dt);

    bullet_update(&game->bullets, scaled_dt, game->screen_width, game->screen_height);
    enemy_update(&game->enemies, &game->player, scaled_dt);

    game_update_collisions(game);
    game_update_spawning(game, scaled_dt);
    game_update_scoring(game, scaled_dt);

    if (game->player.hp <= 0) {
        if (game->highscore_dirty) {
            game_save_highscore(game->best_score);
            game->highscore_dirty = false;
        }
        effects_shake(&game->effects, 12.0f, 0.3f);
        effects_flash(&game->effects, RED, 0.4f, 0.3f);
        game->state = GAME_STATE_GAME_OVER;
    }
}

static void game_draw_hud(const Game *game)
{
    ui_draw_hud(&game->player,
                game->score,
                game->best_score,
                game->enemies_killed,
                game->score_from_kills,
                game->score_from_survival,
                game->elapsed_time,
                game->difficulty_level,
                game->score_multiplier,
                game->abilities.purge_timer,
                game->abilities.purge_cooldown,
                game->abilities.jam_timer,
                game->abilities.jam_cooldown,
                game->abilities.jam_bullets,
                game->abilities.sprint_timer,
                game->abilities.sprint_cooldown,
                game->abilities.sprint_active_timer,
                game->abilities.sprint_duration);
}

static void game_draw_combo(const Game *game)
{
    const ComboSystem *combo = &game->combo;
    
    char buf[32];
    snprintf(buf, sizeof(buf), "COMBO x%d", combo->combo_count);

    const int font_size = 28 + combo->combo_count;
    const int text_width = MeasureText(buf, font_size);
    const int x = (game->screen_width - text_width) / 2;
    const int y = 70;

    const float flash = 0.5f + 0.5f * sinf((float)GetTime() * 10.0f);
    const unsigned char r = (unsigned char)(255.0f);
    const unsigned char g = (unsigned char)(200.0f + flash * 55.0f);
    const unsigned char b = (unsigned char)(80.0f + flash * 40.0f);

    DrawText(buf, x + 2, y + 2, font_size, (Color){0, 0, 0, 150});
    DrawText(buf, x, y, font_size, (Color){r, g, b, 255});

    const float bar_width = 120.0f;
    const float bar_height = 6.0f;
    const float bar_x = (float)(game->screen_width - (int)bar_width) / 2.0f;
    const float bar_y = (float)y + (float)font_size + 8.0f;
    const float progress = combo->combo_timer / combo->combo_window;

    DrawRectangle((int)bar_x, (int)bar_y, (int)bar_width, (int)bar_height, (Color){40, 40, 50, 180});
    DrawRectangle((int)bar_x, (int)bar_y, (int)(bar_width * progress), (int)bar_height, 
                  (Color){255, 180, 80, 230});
}

void game_draw(const Game *game)
{
    if (game == NULL) {
        return;
    }

    const Vector2 shake = effects_get_shake_offset(&game->effects);

    BeginDrawing();

    rlPushMatrix();
    rlTranslatef(shake.x, shake.y, 0.0f);

    utils_draw_background(game->screen_width, game->screen_height);

    if (game->state == GAME_STATE_MENU) {
        ui_draw_menu();
        rlPopMatrix();
        effects_draw_post(&game->effects, game->screen_width, game->screen_height);
        EndDrawing();
        return;
    }

    bullet_draw(&game->bullets);
    enemy_draw(&game->enemies);
    particle_draw(&game->particles);

    if (game->heal_orb.active) {
        const float pulse = 0.5f + 0.5f * sinf(game->heal_orb.pulse_time * 4.3f);
        const float aura_radius = game->heal_orb.radius + 5.0f + pulse * 3.0f;

        DrawCircleV(game->heal_orb.position, aura_radius, (Color){88, 255, 134, 48});
        DrawCircleV(game->heal_orb.position, game->heal_orb.radius, (Color){56, 214, 98, 255});
        DrawCircleLines((int)game->heal_orb.position.x, (int)game->heal_orb.position.y,
                        game->heal_orb.radius, (Color){220, 255, 226, 200});
        DrawCircleV(game->heal_orb.position, game->heal_orb.radius * 0.32f, 
                    (Color){218, 255, 228, 255});
    }

    if (game->abilities.sprint_active_timer > 0.0f) {
        float sprint_alpha = game->abilities.sprint_active_timer / game->abilities.sprint_duration;
        if (sprint_alpha > 1.0f) sprint_alpha = 1.0f;

        const float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 16.0f);
        const float ring_radius = game->player.radius + 8.0f + pulse * 6.0f;

        DrawCircleV(game->player.position, ring_radius,
                    (Color){92, 182, 255, (unsigned char)(44.0f + sprint_alpha * 70.0f)});
        DrawCircleLines((int)game->player.position.x, (int)game->player.position.y,
                        ring_radius, (Color){196, 235, 255, (unsigned char)(120.0f + sprint_alpha * 120.0f)});
    }

    player_draw(&game->player);

    if (game->abilities.purge_flash_timer > 0.0f) {
        float flash_factor = game->abilities.purge_flash_timer / PURGE_FLASH_DURATION;
        if (flash_factor > 1.0f) flash_factor = 1.0f;

        const unsigned char outer_alpha = (unsigned char)(60.0f + flash_factor * 120.0f);
        const unsigned char inner_alpha = (unsigned char)(35.0f + flash_factor * 90.0f);

        DrawCircleLines((int)game->player.position.x, (int)game->player.position.y,
                        game->abilities.purge_radius, (Color){130, 226, 255, outer_alpha});
        DrawCircleLines((int)game->player.position.x, (int)game->player.position.y,
                        game->abilities.purge_radius - 16.0f, (Color){130, 226, 255, inner_alpha});
    }

    rlPopMatrix();

    game_draw_hud(game);

    if (game->combo.combo_count >= 2) {
        game_draw_combo(game);
    }

    if (game->state == GAME_STATE_PAUSED) {
        ui_draw_pause();
    }

    if (game->state == GAME_STATE_GAME_OVER) {
        ui_draw_game_over(game->score, game->best_score, game->elapsed_time);
    }

    effects_draw_post(&game->effects, game->screen_width, game->screen_height);

    EndDrawing();
}

void game_destroy(Game *game)
{
    if (game == NULL) {
        return;
    }

    if (game->highscore_dirty) {
        game_save_highscore(game->best_score);
        game->highscore_dirty = false;
    }

    ui_destroy();
    collision_destroy();
    ai_destroy();

    particle_destroy(&game->particles);
    enemy_destroy(&game->enemies);
    bullet_destroy(&game->bullets);
    player_destroy(&game->player);
    effects_destroy(&game->effects);

    memory_destroy(&game->memory);
    utils_destroy();

    *game = (Game){0};
}
