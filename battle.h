#ifndef BATTLE_H
#define BATTLE_H

#include <stdbool.h>
#include "raylib.h"
#include "animation.h"
#include "player.h"
#include "audio.h"

#define GUESS_MIN 1
#define GUESS_MAX 50
#define MAX_GUESS_ATTEMPTS 7
#define HINT_COST 2

typedef enum BattlePhase {
    BATTLE_CHOOSE_SECRET = 0,
    BATTLE_PLAYER_TURN,
    BATTLE_GUARD_TURN,
    BATTLE_WIN_SLASH,
    BATTLE_LOST
} BattlePhase;

typedef struct GuessBattle {
    BattlePhase phase;

    int knightSecret;       /* 1..50 chosen by player */
    int guardSecret;        /* 1..50 hidden secret generated for Guard */

    int knightAttempts;     /* Starts at 7 */
    int guardAttempts;      /* Starts at 7 */

    bool playerEliminated[GUESS_MAX + 1]; /* Eliminated candidates for Guard's secret */
    bool guardEliminated[GUESS_MAX + 1];  /* Eliminated candidates for Knight's secret */

    int kLow, kHigh;        /* Valid remaining range for Knight's guesses */
    int gLow, gHigh;        /* Guard's Binary Search bounds */

    int lastKnightGuess;
    int lastGuardGuess;
    char knightBubble[32];  /* e.g. "Higher!", "Lower!" */
    char guardBubble[32];
    char statusMsg[128];
    char hintMsg[128];

    float guardThinkTimer;
    float winAnimTimer;
    float knightAnimTimer;
    int knightAnimFrame;
    float guardAnimTimer;
    int guardAnimFrame;

    bool finishedWin;
} GuessBattle;

/* Resets the number guessing challenge to choosing a secret number */
void InitGuessBattle(GuessBattle *b);

/* Processes player clicks, hint purchases, and Guard's binary-search turn */
void UpdateGuessBattle(GuessBattle *b, Player *player, AudioSystem *audio, Vector2 mousePos, float dt);

/* Renders the number guessing stage matching screenshots 10.png - 14.png */
void DrawGuessBattle(const GuessBattle *b, const GameAssets *assets, const Player *player, Vector2 mousePos);

#endif /* BATTLE_H */
