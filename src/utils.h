#ifndef UTILS_H
#define UTILS_H

#include "raylib.h"

void utils_init(void);
void utils_update(float dt);
void utils_draw_background(int screen_width, int screen_height);
void utils_destroy(void);

float utils_clampf(float value, float min_value, float max_value);
Vector2 utils_safe_normalize(Vector2 value);
Vector2 utils_random_spawn_position(int screen_width, int screen_height, float margin);
float utils_random_range(float min_value, float max_value);
int utils_random_int(int min_value, int max_value);

#endif
