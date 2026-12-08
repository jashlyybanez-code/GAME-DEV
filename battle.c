#include "battle.h"
#include "save.h"
#include <stdio.h>
#include <string.h>

static void DrawPixelButton(Rectangle r, const char *text, int fontSize, bool hovered, bool enabled) {
    Color bg = enabled ? (hovered ? (Color){ 255, 244, 210, 255 } : (Color){ 244, 232, 212, 255 })
                       : (Color){ 170, 160, 148, 255 };
    Color border = hovered && enabled ? (Color){ 185, 110, 25, 255 } : BLACK;
    DrawRectangleRounded(r, 0.35f, 6, bg);
    DrawRectangleRoundedLinesEx(r, 0.35f, 6, 4.0f, border);
    int tw = MeasureText(text, fontSize);
    DrawText(text, (int)(r.x + (r.width - tw) * 0.5f), (int)(r.y + (r.height - fontSize) * 0.5f), fontSize, BLACK);
}

void InitGuessBattle(GuessBattle *b) {
    memset(b, 0, sizeof(*b));
    b->phase = BATTLE_CHOOSE_SECRET;
    b->knightSecret = 10; /* Default pre-selected number matching 10.png */
    b->guardSecret = GetRandomValue(GUESS_MIN, GUESS_MAX);
    b->knightAttempts = MAX_GUESS_ATTEMPTS;
    b->guardAttempts = MAX_GUESS_ATTEMPTS;
    b->kLow = GUESS_MIN;
    b->kHigh = GUESS_MAX;
    b->gLow = GUESS_MIN;
    b->gHigh = GUESS_MAX;
    snprintf(b->statusMsg, sizeof(b->statusMsg), "Select your secret number (1-50) and press READY!");
}

static void EliminateRange(bool *mask, int from, int to) {
    if (from < GUESS_MIN) from = GUESS_MIN;
    if (to > GUESS_MAX) to = GUESS_MAX;
    for (int i = from; i <= to; i++) {
        mask[i] = true;
    }
}

static void GetGridCellRect(int n, Rectangle *outCell) {
    const float gridX = 485.0f;
    const float gridY = 268.0f;
    const float cellW = 96.0f;
    const float cellH = 104.0f;
    int idx = n - 1;
    outCell->x = gridX + (idx % 10) * cellW;
    outCell->y = gridY + (idx / 10) * cellH;
    outCell->width = cellW;
    outCell->height = cellH;
}

void UpdateGuessBattle(GuessBattle *b, Player *player, AudioSystem *audio, Vector2 mousePos, float dt) {
    b->knightAnimTimer += dt;
    if (b->knightAnimTimer >= 0.14f) {
        b->knightAnimTimer = 0.0f;
        b->knightAnimFrame = (b->knightAnimFrame + 1) % 6;
    }
    b->guardAnimTimer += dt;
    if (b->guardAnimTimer >= 0.16f) {
        b->guardAnimTimer = 0.0f;
        b->guardAnimFrame = (b->guardAnimFrame + 1) % 6;
    }

    if (b->phase == BATTLE_WIN_SLASH) {
        b->winAnimTimer += dt;
        if (b->winAnimTimer >= 2.35f) {
            b->finishedWin = true;
        }
        return;
    }

    if (b->phase == BATTLE_LOST) {
        Rectangle retryBtn = { 760, 770, 400, 84 };
        if (CheckCollisionPointRec(mousePos, retryBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            PlayGameSfx(audio, SFX_CLICK);
            InitGuessBattle(b);
        }
        return;
    }

    bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if (b->phase == BATTLE_CHOOSE_SECRET) {
        if (clicked) {
            for (int n = 1; n <= GUESS_MAX; n++) {
                Rectangle cell;
                GetGridCellRect(n, &cell);
                if (CheckCollisionPointRec(mousePos, cell)) {
                    b->knightSecret = n;
                    PlayGameSfx(audio, SFX_CLICK);
                    break;
                }
            }
        }
        Rectangle readyBtn = { 748, 922, 434, 88 };
        if ((CheckCollisionPointRec(mousePos, readyBtn) && clicked) || IsKeyPressed(KEY_ENTER)) {
            PlayGameSfx(audio, SFX_CLICK);
            b->phase = BATTLE_PLAYER_TURN;
            snprintf(b->statusMsg, sizeof(b->statusMsg), "Your turn! Pick a number between %d and %d.", b->kLow, b->kHigh);
        }
        return;
    }

    if (b->phase == BATTLE_PLAYER_TURN) {
        /* Hint purchase button */
        Rectangle hintBtn = { 771, 922, 388, 76 };
        if (CheckCollisionPointRec(mousePos, hintBtn) && clicked) {
            if (player->coins < HINT_COST) {
                PlayGameSfx(audio, SFX_PICKUP_BAD);
                snprintf(b->hintMsg, sizeof(b->hintMsg), "Insufficient coins! You need %d coins for a hint.", HINT_COST);
            } else {
                player->coins -= HINT_COST;
                SaveGameProgress(player, SAVE_FILE_DEFAULT);
                PlayGameSfx(audio, SFX_HINT);
                int mid = (b->kLow + b->kHigh) / 2;
                if (b->kLow == b->kHigh) {
                    snprintf(b->hintMsg, sizeof(b->hintMsg), "HINT: Only %d remains!", b->kLow);
                } else if (b->guardSecret <= mid) {
                    b->kHigh = mid;
                    EliminateRange(b->playerEliminated, mid + 1, GUESS_MAX);
                    snprintf(b->hintMsg, sizeof(b->hintMsg), "HINT (-2 coins): Secret is in [%d .. %d]!", b->kLow, b->kHigh);
                } else {
                    b->kLow = mid + 1;
                    EliminateRange(b->playerEliminated, GUESS_MIN, mid);
                    snprintf(b->hintMsg, sizeof(b->hintMsg), "HINT (-2 coins): Secret is in [%d .. %d]!", b->kLow, b->kHigh);
                }
            }
            return;
        }

        if (clicked) {
            for (int n = 1; n <= GUESS_MAX; n++) {
                if (b->playerEliminated[n]) continue;
                Rectangle cell;
                GetGridCellRect(n, &cell);
                if (CheckCollisionPointRec(mousePos, cell)) {
                    b->lastKnightGuess = n;
                    b->knightAttempts--;

                    if (n == b->guardSecret) {
                        PlayGameSfx(audio, SFX_VICTORY);
                        snprintf(b->guardBubble, sizeof(b->guardBubble), "Correct!");
                        snprintf(b->statusMsg, sizeof(b->statusMsg), "You guessed %d! The Guard is defeated!", n);
                        b->phase = BATTLE_WIN_SLASH;
                        b->winAnimTimer = 0.0f;
                        return;
                    } else if (n > b->guardSecret) {
                        PlayGameSfx(audio, SFX_PICKUP_BAD);
                        snprintf(b->guardBubble, sizeof(b->guardBubble), "Lower!");
                        EliminateRange(b->playerEliminated, n, GUESS_MAX);
                        if (n - 1 < b->kHigh) b->kHigh = n - 1;
                        snprintf(b->statusMsg, sizeof(b->statusMsg), "Too high! Remaining range: [%d .. %d].", b->kLow, b->kHigh);
                    } else {
                        PlayGameSfx(audio, SFX_PICKUP_BAD);
                        snprintf(b->guardBubble, sizeof(b->guardBubble), "Higher!");
                        EliminateRange(b->playerEliminated, GUESS_MIN, n);
                        if (n + 1 > b->kLow) b->kLow = n + 1;
                        snprintf(b->statusMsg, sizeof(b->statusMsg), "Too low! Remaining range: [%d .. %d].", b->kLow, b->kHigh);
                    }

                    if (b->knightAttempts <= 0) {
                        PlayGameSfx(audio, SFX_DEATH);
                        snprintf(b->statusMsg, sizeof(b->statusMsg), "Out of attempts! Guard's number was %d.", b->guardSecret);
                        b->phase = BATTLE_LOST;
                    } else {
                        b->phase = BATTLE_GUARD_TURN;
                        b->guardThinkTimer = 0.90f;
                    }
                    break;
                }
            }
        }
        return;
    }

    if (b->phase == BATTLE_GUARD_TURN) {
        b->guardThinkTimer -= dt;
        if (b->guardThinkTimer <= 0.0f) {
            /* Binary-search strategy: always guess the midpoint of [gLow .. gHigh] */
            int gGuess = (b->gLow + b->gHigh) / 2;
            b->lastGuardGuess = gGuess;
            b->guardAttempts--;

            if (gGuess == b->knightSecret) {
                PlayGameSfx(audio, SFX_DEATH);
                snprintf(b->knightBubble, sizeof(b->knightBubble), "Oh no!");
                snprintf(b->statusMsg, sizeof(b->statusMsg),
                         "Guard found your secret number (%d) via Binary Search!", b->knightSecret);
                b->phase = BATTLE_LOST;
            } else if (gGuess < b->knightSecret) {
                PlayGameSfx(audio, SFX_CLICK);
                snprintf(b->knightBubble, sizeof(b->knightBubble), "Higher!");
                EliminateRange(b->guardEliminated, GUESS_MIN, gGuess);
                b->gLow = gGuess + 1;
                b->phase = BATTLE_PLAYER_TURN;
                snprintf(b->statusMsg, sizeof(b->statusMsg),
                         "Guard guessed %d (Higher!). Your turn [%d .. %d].", gGuess, b->kLow, b->kHigh);
            } else {
                PlayGameSfx(audio, SFX_CLICK);
                snprintf(b->knightBubble, sizeof(b->knightBubble), "Lower!");
                EliminateRange(b->guardEliminated, gGuess, GUESS_MAX);
                b->gHigh = gGuess - 1;
                b->phase = BATTLE_PLAYER_TURN;
                snprintf(b->statusMsg, sizeof(b->statusMsg),
                         "Guard guessed %d (Lower!). Your turn [%d .. %d].", gGuess, b->kLow, b->kHigh);
            }
        }
    }
}

void DrawGuessBattle(const GuessBattle *b, const GameAssets *assets, const Player *player, Vector2 mousePos) {
    /* Entrance background stretched full 1920x1080 */
    DrawTexturePro(assets->bgEntrance,
                   (Rectangle){ 0, 0, (float)assets->bgEntrance.width, (float)assets->bgEntrance.height },
                   (Rectangle){ 0, 0, VIRTUAL_W, VIRTUAL_H },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);

    /* Win slash sequence matching 13.png and 14.png */
    if (b->phase == BATTLE_WIN_SLASH) {
        if (b->winAnimTimer < 1.15f) {
            float p = b->winAnimTimer / 1.15f;
            int kFrame = (int)(p * 7.0f);
            int gFrame = (int)(p * 7.0f);
            Rectangle kSrc = GetKnightFrame(ANIM_ATTACK, kFrame, NULL);
            Rectangle gSrc = GetGuardFrame(ANIM_DEATH, gFrame, NULL);
            DrawText("KNIGHT", 1070, 355, 28, GOLD);
            DrawText("GUARD", 1485, 390, 28, GOLD);
            DrawSpriteFrame(assets->texKnight, kSrc, (Vector2){ 1125, 645 }, 1.35f, false, GetPlayerOutfitTint(player));
            DrawSpriteFrame(assets->texGuard, gSrc, (Vector2){ 1525, 650 }, 1.32f, true, WHITE);

            Rectangle fxSrc = GetWeaponFxFrame((int)(p * 7.0f));
            DrawSpriteFrame(assets->texWeaponFx, fxSrc, (Vector2){ 1330, 675 }, 0.85f, false, WHITE);
        } else {
            /* Knight walks into the dungeon doorway using Back turnaround sprite (14.png) */
            float p = (b->winAnimTimer - 1.15f) / 1.20f;
            if (p > 1.0f) p = 1.0f;
            float kx = 1125.0f + (1325.0f - 1125.0f) * p;
            float ky = 645.0f - 50.0f * p;
            DrawText("KNIGHT", (int)kx - 52, (int)ky - 245, 28, GOLD);
            Rectangle backPose = GetKnightTurnaroundFrame(1);
            DrawSpriteFrame(assets->texKnight, backPose, (Vector2){ kx, ky }, 1.25f - 0.15f * p, false, GetPlayerOutfitTint(player));
        }
        return;
    }

    /* Knight and Guard sprites */
    Rectangle kSrc = GetKnightFrame(ANIM_IDLE, b->knightAnimFrame, NULL);
    DrawText("KNIGHT", 215, 452, 28, GOLD);
    DrawSpriteFrame(assets->texKnight, kSrc, (Vector2){ 268, 720 }, 1.35f, false, GetPlayerOutfitTint(player));

    /* Knight secret number box */
    Rectangle kBox = { 126, 868, 250, 74 };
    DrawRectangleRounded(kBox, 0.18f, 4, (Color){ 244, 232, 212, 255 });
    DrawRectangleRoundedLinesEx(kBox, 0.18f, 4, 4.0f, (Color){ 138, 76, 36, 255 });
    char kNumText[16];
    snprintf(kNumText, sizeof(kNumText), "%d", b->knightSecret);
    int kw = MeasureText(kNumText, 44);
    DrawText(kNumText, (int)(kBox.x + (kBox.width - kw) * 0.5f), (int)kBox.y + 15, 44, BLACK);

    if (b->phase != BATTLE_CHOOSE_SECRET) {
        Rectangle gSrc = GetGuardFrame(ANIM_IDLE, b->guardAnimFrame, NULL);
        DrawText("GUARD", 1605, 405, 28, GOLD);
        DrawSpriteFrame(assets->texGuard, gSrc, (Vector2){ 1665, 732 }, 1.32f, true, WHITE);

        Rectangle gBox = { 1544, 868, 250, 74 };
        DrawRectangleRounded(gBox, 0.18f, 4, (Color){ 244, 232, 212, 255 });
        DrawRectangleRoundedLinesEx(gBox, 0.18f, 4, 4.0f, (Color){ 138, 76, 36, 255 });
        const char *gTxt = (b->phase == BATTLE_LOST) ? TextFormat("%d", b->guardSecret) : "???";
        int gw = MeasureText(gTxt, 44);
        DrawText(gTxt, (int)(gBox.x + (gBox.width - gw) * 0.5f), (int)gBox.y + 15, 44, BLACK);

        if (b->lastKnightGuess > 0 && b->phase == BATTLE_PLAYER_TURN) {
            const char *kt = TextFormat("%d", b->lastKnightGuess);
            DrawText(kt, 250, 390, 44, WHITE);
        }
        if (b->knightBubble[0] && b->phase == BATTLE_GUARD_TURN) {
            DrawText(b->knightBubble, 200, 385, 40, WHITE);
        }
        if (b->lastGuardGuess > 0 && b->phase == BATTLE_GUARD_TURN) {
            const char *gt = TextFormat("%d", b->lastGuardGuess);
            DrawText(gt, 1645, 390, 44, WHITE);
        }
        if (b->guardBubble[0] && b->phase == BATTLE_PLAYER_TURN) {
            DrawText(b->guardBubble, 1590, 385, 40, WHITE);
        }
    }

    /* Header text */
    const char *header = "-Choose a secret number-";
    const char *sub = "Your number is hidden to the guard.";
    if (b->phase == BATTLE_PLAYER_TURN) {
        header = "-YOUR TURN TO GUESS-";
        sub = TextFormat("Attempts left: %d/7   |   Range: [%d .. %d]", b->knightAttempts, b->kLow, b->kHigh);
    } else if (b->phase == BATTLE_GUARD_TURN) {
        header = "-GUARDS TURN TO GUESS-";
        sub = TextFormat("Guard attempts left: %d/7   |   Binary Search [%d .. %d]", b->guardAttempts, b->gLow, b->gHigh);
    } else if (b->phase == BATTLE_LOST) {
        header = "-CHALLENGE FAILED-";
        sub = b->statusMsg;
    }
    int hw = MeasureText(header, 42);
    int sw = MeasureText(sub, 25);
    DrawRectangle(485, 134, 960, 108, (Color){ 15, 18, 28, 175 });
    DrawText(header, 965 - hw / 2, 142, 42, GOLD);
    DrawText(sub, 965 - sw / 2, 196, 25, RAYWHITE);

    /* 10x5 Number Grid centered cleanly between Knight and Guard */
    const float gridX = 485.0f;
    const float gridY = 268.0f;
    const float cellW = 96.0f;
    const float cellH = 104.0f;
    DrawRectangle((int)gridX - 10, (int)gridY - 10, (int)(cellW * 10) + 20, (int)(cellH * 5) + 20,
                  (Color){ 248, 224, 198, 255 });
    DrawRectangleLinesEx((Rectangle){ gridX - 10, gridY - 10, cellW * 10 + 20, cellH * 5 + 20 }, 4.0f,
                         (Color){ 138, 76, 36, 255 });

    for (int n = 1; n <= GUESS_MAX; n++) {
        Rectangle cell;
        GetGridCellRect(n, &cell);
        bool hovered = CheckCollisionPointRec(mousePos, cell);
        bool eliminated = false;
        bool isChosen = false;

        if (b->phase == BATTLE_CHOOSE_SECRET) {
            isChosen = (n == b->knightSecret);
        } else if (b->phase == BATTLE_GUARD_TURN) {
            eliminated = b->guardEliminated[n];
        } else {
            eliminated = b->playerEliminated[n];
        }

        Color fill = (hovered && !eliminated && b->phase != BATTLE_GUARD_TURN && b->phase != BATTLE_LOST)
                     ? (Color){ 255, 240, 185, 255 }
                     : (Color){ 248, 224, 198, 255 };
        if (eliminated) fill = (Color){ 216, 194, 172, 255 };

        DrawRectangleRec(cell, fill);
        DrawRectangleLinesEx(cell, 2.5f, BLACK);

        char numStr[8];
        snprintf(numStr, sizeof(numStr), "%d", n);
        int tw = MeasureText(numStr, 40);
        Color numCol = eliminated ? (Color){ 135, 118, 104, 255 } : BLACK;
        DrawText(numStr, (int)(cell.x + (cell.width - tw) * 0.5f), (int)(cell.y + 32), 40, numCol);

        if (eliminated || isChosen) {
            DrawLineEx((Vector2){ cell.x + 18, cell.y + 18 },
                       (Vector2){ cell.x + cellW - 18, cell.y + cellH - 18 }, 10.0f, (Color){ 42, 34, 28, 235 });
            DrawLineEx((Vector2){ cell.x + cellW - 18, cell.y + 18 },
                       (Vector2){ cell.x + 18, cell.y + cellH - 18 }, 10.0f, (Color){ 42, 34, 28, 235 });
        }
    }

    /* Bottom Action Button */
    if (b->phase == BATTLE_CHOOSE_SECRET) {
        Rectangle readyBtn = { 748, 922, 434, 88 };
        DrawPixelButton(readyBtn, "READY", 38, CheckCollisionPointRec(mousePos, readyBtn), true);
    } else if (b->phase == BATTLE_LOST) {
        Rectangle modal = { 560, 410, 800, 480 };
        DrawRectangleRounded(modal, 0.08f, 6, (Color){ 22, 18, 28, 242 });
        DrawRectangleRoundedLinesEx(modal, 0.08f, 6, 5.0f, GOLD);
        DrawText("CHALLENGE FAILED!", 725, 455, 48, RED);
        int mw = MeasureText(b->statusMsg, 26);
        DrawText(b->statusMsg, 960 - mw / 2, 540, 26, RAYWHITE);
        DrawText("Defeat the Guard in the number contest to enter the dungeon.", 625, 610, 24, LIGHTGRAY);
        Rectangle retryBtn = { 760, 770, 400, 84 };
        DrawPixelButton(retryBtn, "TRY AGAIN", 36, CheckCollisionPointRec(mousePos, retryBtn), true);
    } else {
        Rectangle hintBtn = { 771, 922, 388, 76 };
        bool canClickHint = (b->phase == BATTLE_PLAYER_TURN);
        DrawPixelButton(hintBtn, "ASK FOR HINT?", 30,
                        canClickHint && CheckCollisionPointRec(mousePos, hintBtn), canClickHint);
        const char *costTxt = "Every hint costs 2 gold coins";
        int cw = MeasureText(costTxt, 24);
        DrawText(costTxt, 965 - cw / 2, 1008, 24, GOLD);

        if (b->hintMsg[0]) {
            int hmw = MeasureText(b->hintMsg, 26);
            DrawRectangle(965 - hmw / 2 - 18, 842, hmw + 36, 46, (Color){ 20, 24, 36, 225 });
            DrawText(b->hintMsg, 965 - hmw / 2, 852, 26, (Color){ 255, 232, 120, 255 });
        }
    }
}
