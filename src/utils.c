#include "utils.h"

#include "raymath.h"

#include <math.h>

static float s_background_phase = 0.0f;

void utils_init(void)
{
    s_background_phase = 0.0f;
}

void utils_update(float dt)
{
    s_background_phase += dt;
    if (s_background_phase > 10000.0f) {
        s_background_phase = 0.0f;
    }
}

void utils_draw_background(int screen_width, int screen_height)
{
    DrawRectangleGradientV(0,
                          0,
                          screen_width,
                          screen_height,
                          (Color){18, 24, 34, 255},
                          (Color){8, 10, 14, 255});

    const float step = 48.0f;
    const float offset = fmodf(s_background_phase * 35.0f, step);
    const Color grid_color = (Color){60, 82, 105, 36};

    for (float x = -offset; x <= (float)screen_width; x += step) {
        DrawLineV((Vector2){x, 0.0f}, (Vector2){x, (float)screen_height}, grid_color);
    }

    for (float y = -offset; y <= (float)screen_height; y += step) {
        DrawLineV((Vector2){0.0f, y}, (Vector2){(float)screen_width, y}, grid_color);
    }

    const float pulse = 0.5f + 0.5f * sinf(s_background_phase * 1.6f);
    DrawCircle((int)(screen_width * 0.82f),
               (int)(screen_height * 0.18f),
               110.0f + pulse * 16.0f,
               (Color){80, 140, 190, 24});
}

void utils_destroy(void)
{
    s_background_phase = 0.0f;
}

float utils_clampf(float value, float min_value, float max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {121
        return max_value;
    }
    return value;
}

Vector2 utils_safe_normalize(Vector2 value)
{
    const float length_sq = value.x * value.x + value.y * value.y;
    if (length_sq <= 0.000001f) {
        return (Vector2){0.0f, 0.0f};
    }

    const float inv_len = 1.0f / sqrtf(length_sq);
    return (Vector2){value.x * inv_len, value.y * inv_len};
}

Vector2 utils_random_spawn_position(int screen_width, int screen_height, float margin)
{
    const int side = GetRandomValue(0, 3);

    if (side == 0) {
        return (Vector2){utils_random_range(0.0f, (float)screen_width), -margin};
    }
    if (side == 1) {
        return (Vector2){(float)screen_width + margin,
                         utils_random_range(0.0f, (float)screen_height)};
    }
    if (side == 2) {
        return (Vector2){utils_random_range(0.0f, (float)screen_width),
                         (float)screen_height + margin};
    }

    return (Vector2){-margin, utils_random_range(0.0f, (float)screen_height)};
}

float utils_random_range(float min_value, float max_value)
{
    if (min_value > max_value) {
        const float temp = min_value;
        min_value = max_value;
        max_value = temp;
    }

    const float t = (float)GetRandomValue(0, 10000) / 10000.0f;
    return min_value + (max_value - min_value) * t;
}

int utils_random_int(int min_value, int max_value)
{
    if (min_value > max_value) {
        const int temp = min_value;
        min_value = max_value;
        max_value = temp;
    }

    return GetRandomValue(min_value, max_value);
}
