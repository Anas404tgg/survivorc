#ifndef EFFECTS_H
#define EFFECTS_H

#include <stdbool.h>

#include "raylib.h"

typedef struct ScreenEffects {
    float shake_intensity;
    float shake_duration;
    float shake_timer;
    Vector2 shake_offset;

    float flash_intensity;
    float flash_duration;
    float flash_timer;
    Color flash_color;

    float fade_progress;
    float fade_duration;
    bool fade_in;
    bool fade_active;
    Color fade_color;

    float slow_motion_factor;
    float slow_motion_timer;
    float slow_motion_duration;
} ScreenEffects;

void effects_init(ScreenEffects *effects);
void effects_update(ScreenEffects *effects, float dt);
void effects_draw_pre(const ScreenEffects *effects);
void effects_draw_post(const ScreenEffects *effects, int screen_width, int screen_height);
void effects_destroy(ScreenEffects *effects);

void effects_shake(ScreenEffects *effects, float intensity, float duration);
void effects_flash(ScreenEffects *effects, Color color, float intensity, float duration);
void effects_fade_in(ScreenEffects *effects, Color color, float duration);
void effects_fade_out(ScreenEffects *effects, Color color, float duration);
void effects_slow_motion(ScreenEffects *effects, float factor, float duration);

Vector2 effects_get_shake_offset(const ScreenEffects *effects);
float effects_get_time_scale(const ScreenEffects *effects);
bool effects_is_fading(const ScreenEffects *effects);
float effects_get_fade_alpha(const ScreenEffects *effects);

#endif
