#include "ai.h"

#include "enemy.h"
#include "player.h"
#include "raymath.h"
#include "utils.h"

#include <math.h>

void ai_init(void)
{
}

Vector2 ai_direction_to_player(Vector2 from, Vector2 target)
{
    return utils_safe_normalize(Vector2Subtract(target, from));
}

void ai_update_enemy(Enemy *enemy, const Player *player, float dt)
{
    if (enemy == NULL || player == NULL) {
        return;
    }

    const Vector2 base_chase = ai_direction_to_player(enemy->position, player->position);
    Vector2 movement_direction = base_chase;

    if (enemy->type == ENEMY_TYPE_FAST) {
        const Vector2 side = (Vector2){-base_chase.y, base_chase.x};
        const float wave = sinf((float)GetTime() * 8.0f + enemy->position.y * 0.04f) * 0.45f;
        movement_direction =
            utils_safe_normalize((Vector2){base_chase.x + side.x * wave, base_chase.y + side.y * wave});
    } else if (enemy->type == ENEMY_TYPE_TANK) {
        const Vector2 predicted = Vector2Add(player->position, Vector2Scale(player->facing, 20.0f));
        movement_direction = utils_safe_normalize(Vector2Subtract(predicted, enemy->position));
    }

    enemy->position =
        Vector2Add(enemy->position, Vector2Scale(movement_direction, enemy->speed * dt));
}

void ai_draw(void)
{
}

void ai_destroy(void)
{
}
