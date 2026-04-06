#include "effects.h"

#include <math.h>
#include <stdlib.h>

static float effects_random_float(float min, float max)
{
    const float t = (float)(rand() % 10001) / 10000.0f;
    return min + (max - min) * t;
}

void effects_init(ScreenEffects *effects)
{
    if (effects == NULL) {
        return;
    }

    effects->shake_intensity = 0.0f;
    effects->shake_duration = 0.0f;
    effects->shake_timer = 0.0f;
    effects->shake_offset = (Vector2){0.0f, 0.0f};

    effects->flash_intensity = 0.0f;
    effects->flash_duration = 0.0f;
    effects->flash_timer = 0.0f;
    effects->flash_color = WHITE;

    effects->fade_progress = 0.0f;
    effects->fade_duration = 0.0f;
    effects->fade_in = false;
    effects->fade_active = false;
    effects->fade_color = BLACK;

    effects->slow_motion_factor = 1.0f;
    effects->slow_motion_timer = 0.0f;
    effects->slow_motion_duration = 0.0f;
}

void effects_update(ScreenEffects *effects, float dt)
{
    if (effects == NULL) {
        return;
    }

    if (effects->shake_timer > 0.0f) {
        effects->shake_timer -= dt;
        const float shake_progress = effects->shake_timer / effects->shake_duration;
        const float current_intensity = effects->shake_intensity * shake_progress;

        effects->shake_offset.x = effects_random_float(-current_intensity, current_intensity);
        effects->shake_offset.y = effects_random_float(-current_intensity, current_intensity);

        if (effects->shake_timer <= 0.0f) {
            effects->shake_timer = 0.0f;
            effects->shake_offset = (Vector2){0.0f, 0.0f};
        }
    }

    if (effects->flash_timer > 0.0f) {
        effects->flash_timer -= dt;
        if (effects->flash_timer < 0.0f) {
            effects->flash_timer = 0.0f;
        }
    }

    if (effects->fade_active) {
        effects->fade_progress += dt;
        if (effects->fade_progress >= effects->fade_duration) {
            effects->fade_progress = effects->fade_duration;
            effects->fade_active = false;
        }
    }

    if (effects->slow_motion_timer > 0.0f) {
        effects->slow_motion_timer -= dt;
        if (effects->slow_motion_timer < 0.0f) {
            effects->slow_motion_timer = 0.0f;
            effects->slow_motion_factor = 1.0f;
        }
    }
}

void effects_draw_pre(const ScreenEffects *effects)
{
    (void)effects;
}

void effects_draw_post(const ScreenEffects *effects, int screen_width, int screen_height)
{
    if (effects == NULL) {
        return;
    }

    if (effects->flash_timer > 0.0f && effects->flash_duration > 0.0f) {
        const float flash_ratio = effects->flash_timer / effects->flash_duration;
        const unsigned char alpha = (unsigned char)(effects->flash_intensity * flash_ratio * 255.0f);

        const Color flash = {
            effects->flash_color.r,
            effects->flash_color.g,
            effects->flash_color.b,
            alpha
        };

        DrawRectangle(0, 0, screen_width, screen_height, flash);
    }

    if (effects->fade_duration > 0.0f) {
        float alpha_ratio = effects->fade_progress / effects->fade_duration;
        if (alpha_ratio > 1.0f) alpha_ratio = 1.0f;

        if (effects->fade_in) {
            alpha_ratio = 1.0f - alpha_ratio;
        }

        const unsigned char alpha = (unsigned char)(alpha_ratio * 255.0f);
        const Color fade = {
            effects->fade_color.r,
            effects->fade_color.g,
            effects->fade_color.b,
            alpha
        };

        DrawRectangle(0, 0, screen_width, screen_height, fade);
    }
}

void effects_destroy(ScreenEffects *effects)
{
    if (effects != NULL) {
        effects_init(effects);
    }
}

void effects_shake(ScreenEffects *effects, float intensity, float duration)
{
    if (effects == NULL || intensity <= 0.0f || duration <= 0.0f) {
        return;
    }

    if (intensity > effects->shake_intensity * (effects->shake_timer / effects->shake_duration + 0.01f)) {
        effects->shake_intensity = intensity;
        effects->shake_duration = duration;
        effects->shake_timer = duration;
    }
}

void effects_flash(ScreenEffects *effects, Color color, float intensity, float duration)
{
    if (effects == NULL || intensity <= 0.0f || duration <= 0.0f) {
        return;
    }

    effects->flash_color = color;
    effects->flash_intensity = intensity;
    effects->flash_duration = duration;
    effects->flash_timer = duration;
}

void effects_fade_in(ScreenEffects *effects, Color color, float duration)
{
    if (effects == NULL || duration <= 0.0f) {
        return;
    }

    effects->fade_color = color;
    effects->fade_duration = duration;
    effects->fade_progress = 0.0f;
    effects->fade_in = true;
    effects->fade_active = true;
}

void effects_fade_out(ScreenEffects *effects, Color color, float duration)
{
    if (effects == NULL || duration <= 0.0f) {
        return;
    }

    effects->fade_color = color;
    effects->fade_duration = duration;
    effects->fade_progress = 0.0f;
    effects->fade_in = false;
    effects->fade_active = true;
}

void effects_slow_motion(ScreenEffects *effects, float factor, float duration)
{
    if (effects == NULL || factor <= 0.0f || duration <= 0.0f) {
        return;
    }

    effects->slow_motion_factor = factor;
    effects->slow_motion_duration = duration;
    effects->slow_motion_timer = duration;
}

Vector2 effects_get_shake_offset(const ScreenEffects *effects)
{
    if (effects == NULL) {
        return (Vector2){0.0f, 0.0f};
    }
    return effects->shake_offset;
}

float effects_get_time_scale(const ScreenEffects *effects)
{
    if (effects == NULL) {
        return 1.0f;
    }

    if (effects->slow_motion_timer > 0.0f) {
        return effects->slow_motion_factor;
    }

    return 1.0f;
}

bool effects_is_fading(const ScreenEffects *effects)
{
    if (effects == NULL) {
        return false;
    }
    return effects->fade_active;
}

float effects_get_fade_alpha(const ScreenEffects *effects)
{
    if (effects == NULL || effects->fade_duration <= 0.0f) {
        return 0.0f;
    }

    float alpha = effects->fade_progress / effects->fade_duration;
    if (alpha > 1.0f) alpha = 1.0f;

    return effects->fade_in ? (1.0f - alpha) : alpha;
}
