#include "raylib.h"
#include "game.h"
#include <stdlib.h>
#include <time.h>

int main(void) {
    srand((unsigned int)time(NULL));
    SetRandomSeed((unsigned int)time(NULL));

    /* Ensure assets and local save file resolve from the executable's folder */
    ChangeDirectory(GetApplicationDirectory());

    SetConfigFlags(FLAG_FULLSCREEN_MODE | FLAG_VSYNC_HINT);
    InitWindow(0, 0, "Guess and Traverse");
    if (IsWindowReady() && !IsWindowFullscreen()) {
        int mon = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon));
        ToggleFullscreen();
    }
    SetExitKey(KEY_NULL); /* Prevent ESC from abruptly closing during menus */
    SetTargetFPS(60);

    GameState game;
    if (!InitGame(&game)) {
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose() && !game.shouldExit) {
        float dt = GetFrameTime();
        UpdateGame(&game, dt);
        DrawGame(&game);
    }

    ShutdownGame(&game);
    CloseWindow();
    return 0;
}
