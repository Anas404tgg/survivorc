#include "ui.h"

#include <math.h>
#include <stdio.h>

static int s_screen_width = 0;
static int s_screen_height = 0;
static float s_menu_blink_timer = 0.0f;

static float ui_clamp01(float value)
{
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

static void ui_draw_centered_text(const char *text, int y, int font_size, Color color)
{
    const int text_width = MeasureText(text, font_size);
    DrawText(text, (s_screen_width - text_width) / 2, y, font_size, color);
}

void ui_init(int screen_width, int screen_height)
{
    s_screen_width = screen_width;
    s_screen_height = screen_height;
    s_menu_blink_timer = 0.0f;
}

void ui_update(float dt)
{
    s_screen_width = GetScreenWidth();
    s_screen_height = GetScreenHeight();

    s_menu_blink_timer += dt;
    if (s_menu_blink_timer > 10000.0f) {
        s_menu_blink_timer = 0.0f;
    }
}

void ui_draw_menu(void)
{
    DrawRectangleGradientV(0,
                           0,
                           s_screen_width,
                           s_screen_height,
                           (Color){26, 10, 46, 210},
                           (Color){5, 8, 20, 230});

    DrawCircle((int)(s_screen_width * 0.18f),
               (int)(s_screen_height * 0.22f),
               170.0f,
               (Color){255, 120, 74, 34});
    DrawCircle((int)(s_screen_width * 0.82f),
               (int)(s_screen_height * 0.26f),
               155.0f,
               (Color){76, 180, 255, 30});

    ui_draw_centered_text("SurvivorC", s_screen_height / 5, 72, (Color){255, 214, 118, 255});
    ui_draw_centered_text("2D Top-Down Survival Shooter",
                          s_screen_height / 5 + 78,
                          26,
                          (Color){142, 221, 255, 255});

    const float blink = 0.5f + 0.5f * sinf(s_menu_blink_timer * 4.0f);
    const unsigned char alpha = (unsigned char)(120.0f + blink * 135.0f);
    ui_draw_centered_text("Press ENTER or SPACE to Start",
                          (int)((float)s_screen_height * 0.62f),
                          30,
                          (Color){255, 144, 110, alpha});

    ui_draw_centered_text("Move: WASD or Arrow Keys",
                          (int)((float)s_screen_height * 0.72f),
                          22,
                          (Color){214, 225, 248, 255});
    ui_draw_centered_text("Shoot: Left Mouse Button or SPACE",
                          (int)((float)s_screen_height * 0.77f),
                          22,
                          (Color){214, 225, 248, 255});
    ui_draw_centered_text("Pause: P or ESC",
                          (int)((float)s_screen_height * 0.82f),
                          21,
                          (Color){138, 232, 216, 255});
    ui_draw_centered_text("Fullscreen: F  |  Purge: Q  |  Jam: E/RMB  |  Sprint: SHIFT",
                          (int)((float)s_screen_height * 0.88f),
                          18,
                          (Color){135, 212, 255, 255});
}

void ui_draw_pause(void)
{
    DrawRectangle(0, 0, s_screen_width, s_screen_height, (Color){10, 12, 18, 180});

    ui_draw_centered_text("PAUSED", s_screen_height / 3, 64, (Color){255, 240, 180, 255});

    ui_draw_centered_text("Press P or ESC to Resume",
                          s_screen_height / 2,
                          28,
                          (Color){210, 225, 245, 255});
    ui_draw_centered_text("Press M for Menu",
                          s_screen_height / 2 + 40,
                          24,
                          (Color){180, 200, 220, 255});
}

void ui_draw_hud(const Player *player,
                 int score,
                 int highscore,
                 int enemies_killed,
                 int score_from_kills,
                 int score_from_survival,
                 float survival_time,
                 int difficulty_level,
                 float score_multiplier,
                 float purge_timer,
                 float purge_cooldown,
                 float jam_timer,
                 float jam_cooldown,
                 int jam_bullets,
                 float sprint_timer,
                 float sprint_cooldown,
                 float sprint_active_timer,
                 float sprint_duration)
{
    if (player == NULL) {
        return;
    }

    (void)score_from_kills;
    (void)score_from_survival;

    DrawRectangle(16, 16, 336, 224, (Color){9, 13, 18, 205});
    DrawRectangleLinesEx((Rectangle){16.0f, 16.0f, 336.0f, 224.0f},
                         2.0f,
                         (Color){100, 125, 150, 150});

    char buffer[96] = {0};

    snprintf(buffer, sizeof(buffer), "Score: %d", score);
    DrawText(buffer, 30, 30, 30, (Color){234, 247, 255, 255});

    snprintf(buffer, sizeof(buffer), "Highscore: %d", highscore);
    DrawText(buffer, 30, 66, 22, (Color){235, 225, 156, 255});

    snprintf(buffer, sizeof(buffer), "Enemies Killed: %d", enemies_killed);
    DrawText(buffer, 30, 90, 20, (Color){249, 188, 188, 255});

    snprintf(buffer, sizeof(buffer), "Survived Time: %.1f s", survival_time);
    DrawText(buffer, 30, 114, 20, (Color){156, 226, 176, 255});

    snprintf(buffer, sizeof(buffer), "Multiplier: x%.1f", score_multiplier);
    DrawText(buffer, 30, 138, 20, (Color){140, 225, 188, 255});

    snprintf(buffer, sizeof(buffer), "Threat Level: %d", difficulty_level);
    DrawText(buffer, 30, 162, 20, (Color){188, 215, 236, 255});

    const float hp_ratio =
        (player->max_hp > 0) ? ui_clamp01((float)player->hp / (float)player->max_hp) : 0.0f;
    const int hp_bar_width = 200;
    const int hp_bar_x = 30;
    const int hp_bar_y = 194;

    DrawRectangle(hp_bar_x, hp_bar_y, hp_bar_width, 12, (Color){55, 58, 63, 255});
    DrawRectangle(hp_bar_x,
                  hp_bar_y,
                  (int)(hp_bar_width * hp_ratio),
                  12,
                  (Color){102, 210, 146, 255});
    DrawRectangleLines(hp_bar_x, hp_bar_y, hp_bar_width, 12, (Color){220, 235, 240, 180});

    snprintf(buffer, sizeof(buffer), "HP: %d / %d", player->hp, player->max_hp);
    DrawText(buffer,
             hp_bar_x + hp_bar_width + 10,
             hp_bar_y - 6,
             18,
             (Color){220, 235, 245, 255});

    float purge_progress = 0.0f;
    if (purge_cooldown > 0.0f) {
        purge_progress = purge_timer / purge_cooldown;
    }
    purge_progress = ui_clamp01(purge_progress);
    const bool purge_ready = purge_progress >= 0.999f;

    const int purge_bar_width = 360;
    const int purge_bar_height = 16;
    const int purge_bar_x = (s_screen_width - purge_bar_width) / 2;
    const int purge_bar_y = 20;

    DrawRectangle(purge_bar_x,
                  purge_bar_y,
                  purge_bar_width,
                  purge_bar_height,
                  (Color){30, 40, 49, 210});
    DrawRectangle(purge_bar_x,
                  purge_bar_y,
                  (int)((float)purge_bar_width * purge_progress),
                  purge_bar_height,
                  purge_ready ? (Color){106, 235, 124, 230} : (Color){92, 169, 255, 230});
    DrawRectangleLines(purge_bar_x,
                       purge_bar_y,
                       purge_bar_width,
                       purge_bar_height,
                       (Color){210, 236, 255, 180});

    if (purge_ready) {
        snprintf(buffer, sizeof(buffer), "Purge READY - press Q");
    } else {
        float remaining_time = purge_cooldown - purge_timer;
        if (remaining_time < 0.0f) {
            remaining_time = 0.0f;
        }
        snprintf(buffer, sizeof(buffer), "Purge charging: %.1f s", remaining_time);
    }

    const int text_width = MeasureText(buffer, 20);
    DrawText(buffer,
             (s_screen_width - text_width) / 2,
             purge_bar_y + 22,
             20,
             (Color){222, 239, 251, 240});

    float jam_progress = 0.0f;
    if (jam_cooldown > 0.0f) {
        jam_progress = jam_timer / jam_cooldown;
    }
    jam_progress = ui_clamp01(jam_progress);
    const bool jam_ready = jam_progress >= 0.999f;

    const int jam_bar_width = 18;
    const int jam_bar_height = 180;
    const int jam_bar_x = 10;
    const int jam_bar_y = (s_screen_height - jam_bar_height) / 2;

    DrawRectangle(jam_bar_x,
                  jam_bar_y,
                  jam_bar_width,
                  jam_bar_height,
                  (Color){30, 40, 49, 220});

    const int jam_fill_height = (int)((float)jam_bar_height * jam_progress);
    DrawRectangle(jam_bar_x,
                  jam_bar_y + (jam_bar_height - jam_fill_height),
                  jam_bar_width,
                  jam_fill_height,
                  jam_ready ? (Color){103, 232, 124, 235} : (Color){88, 162, 255, 230});

    DrawRectangleLines(jam_bar_x,
                       jam_bar_y,
                       jam_bar_width,
                       jam_bar_height,
                       (Color){208, 236, 255, 180});

    DrawText("J",
             jam_bar_x + 3,
             jam_bar_y - 24,
             20,
             (Color){233, 245, 255, 255});

    DrawText("E/RMB",
             jam_bar_x - 2,
             jam_bar_y + jam_bar_height + 4,
             16,
             jam_ready ? (Color){103, 232, 124, 255} : (Color){120, 170, 232, 255});

    snprintf(buffer, sizeof(buffer), "x%d", jam_bullets);
    DrawText(buffer,
             jam_bar_x + jam_bar_width + 8,
             jam_bar_y + jam_bar_height / 2 - 10,
             20,
             (Color){255, 88, 88, 255});

    float sprint_progress = 0.0f;
    if (sprint_cooldown > 0.0f) {
        sprint_progress = sprint_timer / sprint_cooldown;
    }
    sprint_progress = ui_clamp01(sprint_progress);
    const bool sprint_ready = sprint_progress >= 0.999f;
    const bool sprint_active = sprint_active_timer > 0.0f;

    const int sprint_bar_width = 18;
    const int sprint_bar_height = 180;
    const int sprint_bar_x = jam_bar_x + jam_bar_width + 56;
    const int sprint_bar_y = jam_bar_y;

    DrawRectangle(sprint_bar_x,
                  sprint_bar_y,
                  sprint_bar_width,
                  sprint_bar_height,
                  (Color){30, 40, 49, 220});

    const int sprint_fill_height = (int)((float)sprint_bar_height * sprint_progress);
    const Color sprint_fill_color = sprint_ready ? (Color){105, 233, 123, 235}
                                                 : (Color){88, 162, 255, 230};
    DrawRectangle(sprint_bar_x,
                  sprint_bar_y + (sprint_bar_height - sprint_fill_height),
                  sprint_bar_width,
                  sprint_fill_height,
                  sprint_fill_color);

    DrawRectangleLines(sprint_bar_x,
                       sprint_bar_y,
                       sprint_bar_width,
                       sprint_bar_height,
                       sprint_active ? (Color){198, 246, 255, 235}
                                     : (Color){208, 236, 255, 180});

    DrawText("S",
             sprint_bar_x + 3,
             sprint_bar_y - 24,
             20,
             (Color){233, 245, 255, 255});

    DrawText("SHIFT",
             sprint_bar_x - 9,
             sprint_bar_y + sprint_bar_height + 4,
             14,
             sprint_ready ? (Color){103, 232, 124, 255} : (Color){120, 170, 232, 255});

    if (sprint_active) {
        float remaining = sprint_active_timer;
        if (remaining < 0.0f) {
            remaining = 0.0f;
        }
        if (remaining > sprint_duration) {
            remaining = sprint_duration;
        }

        snprintf(buffer, sizeof(buffer), "x2 %.1fs", remaining);
        DrawText(buffer,
                 sprint_bar_x + sprint_bar_width + 8,
                 sprint_bar_y + sprint_bar_height / 2 - 10,
                 18,
                 (Color){132, 215, 255, 255});
    }
}

void ui_draw_game_over(int score, int best_score, float survival_time)
{
    DrawRectangle(0, 0, s_screen_width, s_screen_height, (Color){5, 6, 9, 190});

    ui_draw_centered_text("GAME OVER", s_screen_height / 4 + 2, 68, (Color){58, 0, 0, 255});
    ui_draw_centered_text("GAME OVER", s_screen_height / 4, 68, (Color){255, 52, 52, 255});

    char buffer[96] = {0};

    snprintf(buffer, sizeof(buffer), "Final Score: %d", score);
    ui_draw_centered_text(buffer, s_screen_height / 2 - 22, 32, (Color){235, 245, 255, 255});

    snprintf(buffer, sizeof(buffer), "Best Score: %d", best_score);
    ui_draw_centered_text(buffer, s_screen_height / 2 + 18, 30, (Color){206, 225, 238, 255});

    snprintf(buffer, sizeof(buffer), "Survival Time: %.1f s", survival_time);
    ui_draw_centered_text(buffer, s_screen_height / 2 + 56, 28, (Color){192, 211, 230, 255});

    ui_draw_centered_text("Press ENTER to Restart", s_screen_height - 140, 30, (Color){237, 244, 250, 255});
    ui_draw_centered_text("Press M for Menu", s_screen_height - 100, 24, (Color){178, 200, 218, 255});
}

void ui_destroy(void)
{
    s_screen_width = 0;
    s_screen_height = 0;
    s_menu_blink_timer = 0.0f;
}
