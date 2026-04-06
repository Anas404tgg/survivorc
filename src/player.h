#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

#include "raylib.h"

typedef struct Player {
    Vector2 position;
    Vector2 facing;
    float speed;
    float radius;
    int hp;
    int max_hp;
    float shot_cooldown;
    float shot_timer;
    float hurt_cooldown;
    float hurt_timer;
} Player;

void player_init(Player *player, int screen_width, int screen_height);
void player_reset(Player *player, int screen_width, int screen_height);
void player_update(Player *player, float dt, int screen_width, int screen_height);
void player_draw(const Player *player);
void player_destroy(Player *player);

bool player_can_shoot(const Player *player);
void player_register_shot(Player *player);
Vector2 player_get_shoot_direction(const Player *player);
Vector2 player_get_muzzle_position(const Player *player);
void player_take_damage(Player *player, int amount);

#endif
