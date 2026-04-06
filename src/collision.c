#include "collision.h"

static bool s_collision_initialized = false;

void collision_init(void)
{
    s_collision_initialized = true;
}

bool collision_check_circles(Vector2 center_a,
                             float radius_a,
                             Vector2 center_b,
                             float radius_b)
{
    const float dx = center_a.x - center_b.x;
    const float dy = center_a.y - center_b.y;
    const float distance_sq = dx * dx + dy * dy;
    const float radius_sum = radius_a + radius_b;

    return distance_sq <= radius_sum * radius_sum;
}

CollisionStats collision_update(BulletList *bullets, EnemyList *enemies, Player *player, int *score)
{
    CollisionStats stats = {0, 0};

    if (!s_collision_initialized || bullets == NULL || enemies == NULL || player == NULL) {
        return stats;
    }

    size_t bullet_index = 0U;
    while (bullet_index < bullets->count) {
        bool consumed_bullet = false;

        size_t enemy_index = 0U;
        while (enemy_index < enemies->count) {
            Enemy *enemy = &enemies->items[enemy_index];
            Bullet *bullet = &bullets->items[bullet_index];

            if (!collision_check_circles(bullet->position,
                                         bullet->radius,
                                         enemy->position,
                                         enemy->radius)) {
                enemy_index++;
                continue;
            }

            enemy->hp -= bullet->damage;
            bullet_remove_at(bullets, bullet_index);
            consumed_bullet = true;

            if (enemy->hp <= 0) {
                if (score != NULL) {
                    *score += enemy_get_score_value(enemy->type);
                }
                enemy_remove_at(enemies, enemy_index);
                stats.enemies_killed++;
            }

            break;
        }

        if (!consumed_bullet) {
            bullet_index++;
        }
    }

    size_t enemy_index = 0U;
    while (enemy_index < enemies->count) {
        Enemy *enemy = &enemies->items[enemy_index];

        if (!collision_check_circles(
                enemy->position, enemy->radius, player->position, player->radius)) {
            enemy_index++;
            continue;
        }

        const int hp_before_hit = player->hp;
        player_take_damage(player, enemy->damage);
        if (player->hp < hp_before_hit) {
            stats.player_hits++;
        }

        enemy_remove_at(enemies, enemy_index);
    }

    return stats;
}

void collision_draw(void)
{
}

void collision_destroy(void)
{
    s_collision_initialized = false;
}
