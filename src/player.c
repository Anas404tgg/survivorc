#include "player.h"

#include "raymath.h"
#include "utils.h"

#include <stddef.h>

static Vector2 player_read_input_direction(void)
{
    float horizontal = 0.0f;
    float vertical = 0.0f;

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        horizontal -= 1.0f;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        horizontal += 1.0f;
    }
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
        vertical -= 1.0f;
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
        vertical += 1.0f;
    }

    return utils_safe_normalize((Vector2){horizontal, vertical});
}

void player_init(Player *player, int screen_width, int screen_height)
{
    if (player == NULL) {
        return;
    }

    player->speed = 260.0f;
    player->radius = 16.0f;
    player->max_hp = 10;
    player->shot_cooldown = 0.17f;
    player->hurt_cooldown = 0.35f;

    player_reset(player, screen_width, screen_height);
}

void player_reset(Player *player, int screen_width, int screen_height)
{
    if (player == NULL) {
        return;
    }

    player->position = (Vector2){(float)screen_width * 0.5f, (float)screen_height * 0.5f};
    player->facing = (Vector2){1.0f, 0.0f};
    player->hp = player->max_hp;
    player->shot_timer = 0.0f;
    player->hurt_timer = 0.0f;
}

void player_update(Player *player, float dt, int screen_width, int screen_height)
{
    if (player == NULL) {
        return;
    }

    const Vector2 movement = player_read_input_direction();
    player->position = Vector2Add(player->position, Vector2Scale(movement, player->speed * dt));

    player->position.x =
        utils_clampf(player->position.x, player->radius, (float)screen_width - player->radius);
    player->position.y =
        utils_clampf(player->position.y, player->radius, (float)screen_height - player->radius);

    if (movement.x != 0.0f || movement.y != 0.0f) {
        player->facing = movement;
    }

    const Vector2 mouse_direction = Vector2Subtract(GetMousePosition(), player->position);
    if (Vector2LengthSqr(mouse_direction) > 64.0f) {
        player->facing = utils_safe_normalize(mouse_direction);
    }

    if (player->shot_timer > 0.0f) {
        player->shot_timer -= dt;
        if (player->shot_timer < 0.0f) {
            player->shot_timer = 0.0f;
        }
    }

    if (player->hurt_timer > 0.0f) {
        player->hurt_timer -= dt;
        if (player->hurt_timer < 0.0f) {
            player->hurt_timer = 0.0f;
        }
    }
}

void player_draw(const Player *player)
{
    if (player == NULL) {
        return;
    }

    const Color body_color = (player->hurt_timer > 0.0f) ? ORANGE : SKYBLUE;
    const Vector2 barrel_tip =
        Vector2Add(player->position, Vector2Scale(player->facing, player->radius + 10.0f));

    DrawCircleV(player->position, player->radius, body_color);
    DrawLineEx(player->position, barrel_tip, 4.0f, (Color){25, 38, 68, 255});
    DrawCircleV(barrel_tip, 3.0f, WHITE);
}

void player_destroy(Player *player)
{
    if (player == NULL) {
        return;
    }

    *player = (Player){0};
}

bool player_can_shoot(const Player *player)
{
    if (player == NULL) {
        return false;
    }

    return player->hp > 0 && player->shot_timer <= 0.0f;
}

void player_register_shot(Player *player)
{
    if (player == NULL) {
        return;
    }

    player->shot_timer = player->shot_cooldown;
}

Vector2 player_get_shoot_direction(const Player *player)
{
    if (player == NULL) {
        return (Vector2){1.0f, 0.0f};
    }

    const Vector2 mouse_direction = Vector2Subtract(GetMousePosition(), player->position);
    if (Vector2LengthSqr(mouse_direction) > 9.0f) {
        return utils_safe_normalize(mouse_direction);
    }

    if (player->facing.x == 0.0f && player->facing.y == 0.0f) {
        return (Vector2){1.0f, 0.0f};
    }

    return player->facing;
}

Vector2 player_get_muzzle_position(const Player *player)
{
    if (player == NULL) {
        return (Vector2){0.0f, 0.0f};
    }

    const Vector2 direction = player_get_shoot_direction(player);
    return Vector2Add(player->position, Vector2Scale(direction, player->radius + 6.0f));
}

void player_take_damage(Player *player, int amount)
{
    if (player == NULL || amount <= 0 || player->hp <= 0) {
        return;
    }

    if (player->hurt_timer > 0.0f) {
        return;
    }

    player->hp -= amount;
    if (player->hp < 0) {
        player->hp = 0;
    }

    player->hurt_timer = player->hurt_cooldown;
}
