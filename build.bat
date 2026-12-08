@echo off
setlocal
echo Building Guess and Traverse...
gcc -Wall -Wextra -std=c99 -O2 -I. -Isrc -IC:\raylib\include ^
    audio.c src\bst.c src\save.c src\animation.c src\world.c src\player.c src\enemy.c src\battle.c src\game.c src\main.c ^
    -o GuessAndTraverse.exe -LC:\raylib\lib -lraylib -lopengl32 -lgdi32 -lwinmm
if %errorlevel% neq 0 (
    echo Build FAILED!
    exit /b %errorlevel%
)
echo Build SUCCEEDED: GuessAndTraverse.exe
endlocal
