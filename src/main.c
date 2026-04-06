#include "game.h"

#include "raylib.h"

int main(void)
{
    const int screen_width = 1280;
    const int screen_height = 720;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(screen_width, screen_height, "SurvivorC");
    SetWindowMinSize(960, 540);
    SetTargetFPS(60);

    Game game = {0};
    if (!game_init(&game, screen_width, screen_height)) {
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        game_update(&game, dt);
        game_draw(&game);
    }

    game_destroy(&game);
    CloseWindow();
    return 0;
}
