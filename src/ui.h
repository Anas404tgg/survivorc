#ifndef UI_H
#define UI_H

#include "player.h"

void ui_init(int screen_width, int screen_height);
void ui_update(float dt);
void ui_draw_menu(void);
void ui_draw_pause(void);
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
				 float sprint_duration);
void ui_draw_game_over(int score, int best_score, float survival_time);
void ui_destroy(void);

#endif
