#include "game.h"
#include "save.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Vector2 GetVirtualMousePos(void) {
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float scale = fminf(sw / VIRTUAL_W, sh / VIRTUAL_H);
    if (scale <= 0.0f) scale = 1.0f;
    float ox = (sw - VIRTUAL_W * scale) * 0.5f;
    float oy = (sh - VIRTUAL_H * scale) * 0.5f;
    Vector2 m = GetMousePosition();
    return (Vector2){ (m.x - ox) / scale, (m.y - oy) / scale };
}

static bool DrawMenuButton(Rectangle r, const char *label, int fontSize, Vector2 mouse, AudioSystem *audio) {
    bool hover = CheckCollisionPointRec(mouse, r);
    bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    Rectangle drawR = r;
    if (down) {
        drawR.y += 4.0f;
    }

    Color fill = hover ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 };
    Color border = hover ? (Color){ 178, 96, 22, 255 } : BLACK;
    DrawRectangleRounded(drawR, 0.36f, 6, fill);
    DrawRectangleRoundedLinesEx(drawR, 0.36f, 6, 6.0f, border);

    int tw = MeasureText(label, fontSize);
    DrawText(label, (int)(drawR.x + (drawR.width - tw) * 0.5f),
             (int)(drawR.y + (drawR.height - fontSize) * 0.5f), fontSize, BLACK);

    if (clicked) {
        PlayGameSfx(audio, SFX_CLICK);
    }
    return clicked;
}

static void SetToast(GameState *g, const char *msg, Color col, float duration) {
    snprintf(g->toastText, sizeof(g->toastText), "%s", msg);
    g->toastColor = col;
    g->toastTimer = duration;
}

static void RebuildGameBST(GameState *g, bool randomized) {
    if (g->bstRoot) {
        freeBST(g->bstRoot);
        g->bstRoot = NULL;
    }
    if (randomized) {
        g->bstRoot = buildRandomGameBST(&g->bstSignature, g->bstSignature);
    } else {
        g->bstRoot = buildFixedGameBST();
    }

    int idxPre = 0, idxIn = 0, idxPost = 0;
    preorderTraversal(g->bstRoot, g->preorderSeq, &idxPre, BST_NODE_COUNT);
    inorderTraversal(g->bstRoot, g->inorderSeq, &idxIn, BST_NODE_COUNT);
    postorderTraversal(g->bstRoot, g->postorderSeq, &idxPost, BST_NODE_COUNT);
}

static void SetupMission1(GameState *g, bool restoreHealth) {
    g->screen = SCREEN_MISSION1_PREORDER;
    InitWorldMap(&g->world, 1, "Map tiles/Key collection map tile.png");
    ResetPlayerForStage(&g->player, g->world.spawnPos, restoreHealth);
    memset(g->enemies, 0, sizeof(g->enemies));
    memset(g->projectiles, 0, sizeof(g->projectiles));
    g->enemyCount = 0;
    g->missionProgress = 0;
    g->missionIntroOpen = true;
    g->stageCompleteDelay = 0.0f;
    g->stageAwardedBonus = false;
    g->lastWrongNodeIdx = -1;
    g->cameraY = 0.0f;

    /*
     * Place the 7 generated Pre-order keys across Map 1 chambers so every
     * locked door (1, 2, 3, 5, 6) remains solvable for any BST topology,
     * while Entrance Hall and Lower Corridor both stay reachable to test order!
     */
    const Vector2 slots[7] = {
        { 148.0f, 206.0f }, /* 0: Entrance Hall */
        { 216.0f,  80.0f }, /* 1: Top-Left Room (behind Door 0) */
        { 216.0f, 332.0f }, /* 2: Lower Corridor */
        { 424.0f,  80.0f }, /* 3: Top-Right Room (behind Door 1) */
        { 424.0f, 206.0f }, /* 4: Mid-Right Room (behind Door 2) */
        { 388.0f, 332.0f }, /* 5: Bot-Mid Room (behind Door 3) */
        { 548.0f, 332.0f }  /* 6: Bot-Right Room (behind Door 4) */
    };
    bool swapEntry = ((g->bstSignature & 1u) != 0u);
    int orderAtSlot[7] = {
        swapEntry ? 4 : 0,
        1,
        swapEntry ? 0 : 4,
        2,
        3,
        5,
        6
    };
    for (int i = 0; i < BST_NODE_COUNT; i++) {
        TraversalItem node = g->preorderSeq[orderAtSlot[i]];
        g->items[i].active = true;
        g->items[i].collected = false;
        g->items[i].label = node.label;
        g->items[i].value = node.value;
        g->items[i].spriteIndex = i;
        g->items[i].pos = slots[i];
    }
}

static void SetupMission2(GameState *g, bool restoreHealth) {
    g->screen = SCREEN_MISSION2_INORDER;
    InitWorldMap(&g->world, 2, "assets/converted/Treasure collection map tile.png");
    ResetPlayerForStage(&g->player, g->world.spawnPos, restoreHealth);
    memset(g->enemies, 0, sizeof(g->enemies));
    memset(g->projectiles, 0, sizeof(g->projectiles));
    g->missionProgress = 0;
    g->missionIntroOpen = true;
    g->stageCompleteDelay = 0.0f;
    g->stageAwardedBonus = false;
    g->lastWrongNodeIdx = -1;
    g->cameraY = 0.0f;

    /* 7 Treasure Chests mapped dynamically to the generated BST's In-order nodes */
    const Vector2 pos[7] = {
        { 554.0f, 156.0f }, /* Far-Right Upper Room */
        {  80.0f, 320.0f }, /* Bottom-Left Corner */
        { 520.0f, 300.0f }, /* Bottom-Right Upper */
        { 260.0f,  74.0f }, /* Top-Mid-Left Room */
        { 408.0f,  74.0f }, /* Top-Mid-Right Room */
        { 294.0f, 396.0f }, /* Bottom-Middle Room */
        { 552.0f, 400.0f }  /* Bottom-Right Lower */
    };
    int offset = (int)(g->bstSignature % BST_NODE_COUNT);
    for (int i = 0; i < BST_NODE_COUNT; i++) {
        TraversalItem node = g->inorderSeq[(i + offset) % BST_NODE_COUNT];
        g->items[i].active = true;
        g->items[i].collected = false;
        g->items[i].label = node.label;
        g->items[i].value = node.value;
        g->items[i].spriteIndex = 0;
        g->items[i].pos = pos[i];
    }

    /* 5 Guards patrolling the treasure rooms */
    const Vector2 guardPos[5] = {
        { 216.0f, 162.0f },
        { 408.0f, 166.0f },
        { 492.0f, 166.0f },
        {  88.0f, 250.0f },
        { 544.0f, 344.0f }
    };
    g->enemyCount = 5;
    for (int i = 0; i < g->enemyCount; i++) {
        InitEnemy(&g->enemies[i], ENEMY_GUARD, guardPos[i], 0, 0, false);
    }
}

static void SetupMission3(GameState *g, bool restoreHealth) {
    g->screen = SCREEN_MISSION3_POSTORDER;
    InitWorldMap(&g->world, 3, "assets/converted/guardians-map (1).png");
    ResetPlayerForStage(&g->player, g->world.spawnPos, restoreHealth);
    g->player.facingRight = false;
    memset(g->items, 0, sizeof(g->items));
    memset(g->enemies, 0, sizeof(g->enemies));
    memset(g->projectiles, 0, sizeof(g->projectiles));
    g->missionProgress = 0;
    g->missionIntroOpen = true;
    g->stageCompleteDelay = 0.0f;
    g->stageAwardedBonus = false;
    g->lastWrongNodeIdx = -1;
    g->cameraY = 0.0f;

    /*
     * 7 Guardians mapped dynamically to the generated Post-order sequence.
     * Post-order always visits the Root last, so postorderSeq[6] is the Minotaur Boss!
     */
    const EnemyType types[6] = {
        ENEMY_SKELETON, ENEMY_SKELETON, ENEMY_GUARD,
        ENEMY_WITCH,    ENEMY_WITCH,    ENEMY_WITCH
    };
    const Vector2 locs[6] = {
        { 416.0f,  86.0f }, { 416.0f, 200.0f }, { 316.0f, 144.0f },
        { 236.0f, 108.0f }, {  96.0f, 108.0f }, { 104.0f, 212.0f }
    };
    int offset = (int)(g->bstSignature % 6u);
    g->enemyCount = BST_NODE_COUNT;
    for (int i = 0; i < 6; i++) {
        TraversalItem node = g->postorderSeq[(i + offset) % 6];
        InitEnemy(&g->enemies[i], types[i], locs[i], node.label, node.value, true);
    }
    TraversalItem bossNode = g->postorderSeq[6];
    InitEnemy(&g->enemies[6], ENEMY_MINOTAUR, (Vector2){ 416.0f, 368.0f }, bossNode.label, bossNode.value, true);
}

static void StartNewAdventure(GameState *g) {
    /* Generate a brand-new valid 7-node BST for this playthrough */
    RebuildGameBST(g, true);
    /* Preserve saved coins, unlocked skins, and potions; reset temporary stage health */
    g->player.maxHearts = MAX_HEARTS;
    g->player.maxHp = PLAYER_MAX_HP;
    g->player.hp = g->player.maxHp;
    g->player.hearts = g->player.maxHearts;
    g->player.isDead = false;
    g->player.deathTimer = 0.0f;
    g->player.invulnTimer = 0.0f;

    g->dialogueStep = 0;
    g->introCoinsGranted = false;
    g->coinPopupTimer = 0.0f;
    g->entranceWalkProgress = 0.0f;
    g->lastWrongNodeIdx = -1;
    g->toastTimer = 0.0f;
    g->screen = SCREEN_STORY_INTRO;
}

void StartMissionStage(GameState *g, int missionIndex, bool restoreHealth) {
    g->coinPopupTimer = 0.0f;
    g->toastTimer = 0.0f;
    g->lastWrongNodeIdx = -1;
    if (missionIndex == 1) SetupMission1(g, restoreHealth);
    else if (missionIndex == 2) SetupMission2(g, restoreHealth);
    else SetupMission3(g, restoreHealth);
}

bool InitGame(GameState *g) {
    memset(g, 0, sizeof(*g));
    g->screen = SCREEN_MAIN_MENU;
    g->menuOverlay = OVERLAY_NONE;
    g->showBstOverlay = true;
    g->lastWrongNodeIdx = -1;

    if (!LoadGameAssets(&g->assets)) {
        return false;
    }
    InitAudioSystem(&g->audio);
    InitPlayerPersistent(&g->player);
    LoadGameProgress(&g->player, SAVE_FILE_DEFAULT);
    RebuildGameBST(g, true);

    g->virtualTarget = LoadRenderTexture(VIRTUAL_W, VIRTUAL_H);
    SetTextureFilter(g->virtualTarget.texture, TEXTURE_FILTER_BILINEAR);
    return true;
}

static void UpdateShopOverlay(GameState *g, Vector2 mouse) {
    Rectangle closeBtn = { 1365, 165, 115, 58 };
    if (DrawMenuButton(closeBtn, "BACK", 28, mouse, &g->audio) || IsKeyPressed(KEY_ESCAPE)) {
        g->menuOverlay = OVERLAY_NONE;
        return;
    }

    const int outfitPrices[OUTFIT_COUNT] = { 0, 10, 20, 30 };
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        Rectangle btn = { 490.0f + i * 245.0f, 545.0f, 205.0f, 62.0f };
        const char *label = (g->player.selectedOutfit == i) ? "EQUIPPED"
                            : (g->player.ownedOutfits[i] ? "EQUIP" : TextFormat("BUY (%d)", outfitPrices[i]));
        if (DrawMenuButton(btn, label, 24, mouse, &g->audio)) {
            if (g->player.ownedOutfits[i]) {
                g->player.selectedOutfit = i;
                SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
            } else if (g->player.coins >= outfitPrices[i]) {
                g->player.coins -= outfitPrices[i];
                g->player.ownedOutfits[i] = true;
                g->player.selectedOutfit = i;
                SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
                PlayGameSfx(&g->audio, SFX_COIN);
                SetToast(g, "Outfit unlocked and saved!", GREEN, 2.0f);
            } else {
                PlayGameSfx(&g->audio, SFX_PICKUP_BAD);
                SetToast(g, "Insufficient coins for this outfit!", RED, 2.0f);
            }
        }
    }

    Rectangle potBtn = { 765, 775, 390, 72 };
    if (DrawMenuButton(potBtn, "BUY HEALTH POTION (5 COINS)", 24, mouse, &g->audio)) {
        if (g->player.potions >= 5) {
            PlayGameSfx(&g->audio, SFX_PICKUP_BAD);
            SetToast(g, "Potion pouch full (max 5)!", GOLD, 2.0f);
        } else if (g->player.coins >= 5) {
            g->player.coins -= 5;
            g->player.potions++;
            SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
            PlayGameSfx(&g->audio, SFX_COIN);
            SetToast(g, "Purchased Health Potion! Press H in dungeons.", GREEN, 2.0f);
        } else {
            PlayGameSfx(&g->audio, SFX_PICKUP_BAD);
            SetToast(g, "Insufficient coins! Need 5 coins.", RED, 2.0f);
        }
    }
}

static void UpdateSettingsOverlay(GameState *g, Vector2 mouse) {
    Rectangle closeBtn = { 1310, 210, 115, 58 };
    if (DrawMenuButton(closeBtn, "BACK", 28, mouse, &g->audio) || IsKeyPressed(KEY_ESCAPE)) {
        g->menuOverlay = OVERLAY_NONE;
        return;
    }

    Rectangle musToggle = { 620, 360, 260, 66 };
    if (DrawMenuButton(musToggle, g->audio.musicEnabled ? "MUSIC: ON" : "MUSIC: OFF", 26, mouse, &g->audio)) {
        g->audio.musicEnabled = !g->audio.musicEnabled;
        ApplyAudioVolumes(&g->audio);
    }
    if (DrawMenuButton((Rectangle){ 920, 365, 70, 56 }, "-", 32, mouse, &g->audio)) {
        g->audio.musicVolume = fmaxf(0.0f, g->audio.musicVolume - 0.10f);
        ApplyAudioVolumes(&g->audio);
    }
    if (DrawMenuButton((Rectangle){ 1265, 365, 70, 56 }, "+", 32, mouse, &g->audio)) {
        g->audio.musicVolume = fminf(1.0f, g->audio.musicVolume + 0.10f);
        ApplyAudioVolumes(&g->audio);
    }

    Rectangle sfxToggle = { 620, 505, 260, 66 };
    if (DrawMenuButton(sfxToggle, g->audio.sfxEnabled ? "SFX: ON" : "SFX: OFF", 26, mouse, &g->audio)) {
        g->audio.sfxEnabled = !g->audio.sfxEnabled;
        ApplyAudioVolumes(&g->audio);
    }
    if (DrawMenuButton((Rectangle){ 920, 510, 70, 56 }, "-", 32, mouse, &g->audio)) {
        g->audio.sfxVolume = fmaxf(0.0f, g->audio.sfxVolume - 0.10f);
        ApplyAudioVolumes(&g->audio);
    }
    if (DrawMenuButton((Rectangle){ 1265, 510, 70, 56 }, "+", 32, mouse, &g->audio)) {
        g->audio.sfxVolume = fminf(1.0f, g->audio.sfxVolume + 0.10f);
        ApplyAudioVolumes(&g->audio);
    }

    if (DrawMenuButton((Rectangle){ 810, 675, 300, 70 }, "TEST SOUND", 28, mouse, &g->audio)) {
        PlayGameSfx(&g->audio, SFX_COIN);
    }
}

static void HandleDungeonCombatAndProgress(GameState *g, float dt, Vector2 mouse) {
    /* DEFEATED screen: pause gameplay, stop attacks/movement, handle Restart game / Quit */
    if (g->player.isDead) {
        UpdatePlayer(&g->player, &g->world, &g->audio, dt, false);
        if (g->player.deathTimer >= 0.65f) {
            Rectangle restartBtn = { 620, 625, 320, 86 };
            Rectangle quitBtn    = { 980, 625, 320, 86 };
            if ((CheckCollisionPointRec(mouse, restartBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                IsKeyPressed(KEY_ENTER)) {
                PlayGameSfx(&g->audio, SFX_CLICK);
                int stageIdx = (g->screen == SCREEN_MISSION1_PREORDER) ? 1
                             : ((g->screen == SCREEN_MISSION2_INORDER) ? 2 : 3);
                StartMissionStage(g, stageIdx, true);
                g->missionIntroOpen = false;
            } else if ((CheckCollisionPointRec(mouse, quitBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                       IsKeyPressed(KEY_ESCAPE)) {
                PlayGameSfx(&g->audio, SFX_CLICK);
                g->player.isDead = false;
                g->player.hp = g->player.maxHp;
                g->player.hearts = g->player.maxHearts;
                g->player.invulnTimer = 0.0f;
                g->screen = SCREEN_MAIN_MENU;
                g->menuOverlay = OVERLAY_NONE;
            }
        }
        return;
    }

    /* BST Diagram toggle */
    Rectangle bstBtn = { 1680, 410, 212, 38 };
    if (IsKeyPressed(KEY_TAB) ||
        (CheckCollisionPointRec(mouse, bstBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
        g->showBstOverlay = !g->showBstOverlay;
        PlayGameSfx(&g->audio, SFX_CLICK);
    }

    /* Mission intro dialogue */
    if (g->missionIntroOpen) {
        UpdatePlayer(&g->player, &g->world, &g->audio, dt, false);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
            PlayGameSfx(&g->audio, SFX_CLICK);
            g->missionIntroOpen = false;
        }
        return;
    }

    /* Allow left click anywhere inside arena (excluding HUD toggle) to swing sword */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(mouse, bstBtn)) {
        TriggerPlayerAttack(&g->player, &g->audio);
    }

    int prevPotions = g->player.potions;
    UpdatePlayer(&g->player, &g->world, &g->audio, dt, true);
    if (g->player.potions != prevPotions) {
        SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
    }

    /* Update camera vertically to follow player smoothly across 1920x1440 map */
    float targetCamY = g->player.pos.y * WORLD_SCALE - VIRTUAL_H * 0.52f;
    float maxCamY = (float)MAP_TEX_H * WORLD_SCALE - (float)VIRTUAL_H;
    if (targetCamY < 0.0f) targetCamY = 0.0f;
    if (targetCamY > maxCamY) targetCamY = maxCamY;
    g->cameraY += (targetCamY - g->cameraY) * fminf(1.0f, dt * 8.0f);

    /* Update enemies & magic bolts */
    for (int i = 0; i < g->enemyCount; i++) {
        UpdateEnemy(&g->enemies[i], &g->world, &g->player, g->projectiles, MAX_PROJECTILES, &g->audio, dt);
    }
    UpdateProjectiles(g->projectiles, MAX_PROJECTILES, &g->world, &g->player, &g->audio, dt);

    /* Player sword attack hit detection (once per swing around mid-swing) */
    if (g->player.attackTimer > 0.0f && !g->player.attackHitChecked && g->player.animFrame >= 2) {
        g->player.attackHitChecked = true;
        for (int i = 0; i < g->enemyCount; i++) {
            Enemy *e = &g->enemies[i];
            if (!e->active || !e->alive) continue;

            float dx = e->pos.x - g->player.pos.x;
            float dy = e->pos.y - g->player.pos.y;
            float dist = sqrtf(dx * dx + dy * dy);
            float dir = g->player.facingRight ? 1.0f : -1.0f;
            float hitRange = (e->type == ENEMY_MINOTAUR) ? 46.0f : 40.0f;

            if (dist <= hitRange && (dx * dir) >= -14.0f && HasLineOfSight(&g->world, g->player.pos, e->pos)) {
                if (g->screen == SCREEN_MISSION3_POSTORDER && e->isMissionObjective) {
                    TraversalItem expected = g->postorderSeq[g->missionProgress];
                    if (e->bstValue != expected.value) {
                        PlayGameSfx(&g->audio, SFX_PICKUP_BAD);
                        DamagePlayer(&g->player, HP_PER_HEART, &g->audio);
                        SetToast(g, TextFormat("Wrong Post-order! Defeat %c:%d before %c:%d (-1 Heart)!",
                                               expected.label, expected.value, e->bstLabel, e->bstValue),
                                 RED, 2.2f);
                        continue;
                    }
                }
                bool killed = DamageEnemy(e, 1, &g->audio);
                if (killed && g->screen == SCREEN_MISSION3_POSTORDER && e->isMissionObjective) {
                    g->missionProgress++;
                    SetToast(g, TextFormat("Defeated %c:%d! (%d/7)", e->bstLabel, e->bstValue, g->missionProgress),
                             GREEN, 2.0f);
                    if (UpdateWorldDoors(&g->world, g->missionProgress)) {
                        PlayGameSfx(&g->audio, SFX_DOOR_OPEN);
                    }
                } else if (killed && g->screen == SCREEN_MISSION2_INORDER) {
                    g->player.coins += 2;
                    SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
                    PlayGameSfx(&g->audio, SFX_COIN);
                }
            }
        }
    }

    /* Mission 1 (Pre-order Keys) & Mission 2 (In-order Chests) collectible pickup checks */
    if (g->screen == SCREEN_MISSION1_PREORDER || g->screen == SCREEN_MISSION2_INORDER) {
        const TraversalItem *seq = (g->screen == SCREEN_MISSION1_PREORDER) ? g->preorderSeq : g->inorderSeq;

        /* Clear single-touch guard once knight moves away from the previous wrong item */
        if (g->lastWrongNodeIdx >= 0 && g->lastWrongNodeIdx < BST_NODE_COUNT) {
            float wx = g->player.pos.x - g->items[g->lastWrongNodeIdx].pos.x;
            float wy = (g->player.pos.y - 6.0f) - g->items[g->lastWrongNodeIdx].pos.y;
            if (wx * wx + wy * wy > 24.0f * 24.0f) {
                g->lastWrongNodeIdx = -1;
            }
        }

        for (int i = 0; i < BST_NODE_COUNT; i++) {
            CollectibleNode *it = &g->items[i];
            if (!it->active || it->collected) continue;
            float dx = g->player.pos.x - it->pos.x;
            float dy = (g->player.pos.y - 6.0f) - it->pos.y;
            if (dx * dx + dy * dy <= 18.0f * 18.0f) {
                if (g->missionProgress < BST_NODE_COUNT && it->value == seq[g->missionProgress].value) {
                    it->collected = true;
                    g->lastWrongNodeIdx = -1;
                    g->missionProgress++;
                    PlayGameSfx(&g->audio, SFX_PICKUP_OK);
                    SetToast(g, TextFormat("Collected %c:%d! (%d/7)", it->label, it->value, g->missionProgress),
                             GREEN, 2.0f);
                    if (UpdateWorldDoors(&g->world, g->missionProgress)) {
                        PlayGameSfx(&g->audio, SFX_DOOR_OPEN);
                    }
                } else if (g->lastWrongNodeIdx != i && g->wrongRejectCooldown <= 0.0f &&
                           g->missionProgress < BST_NODE_COUNT) {
                    g->lastWrongNodeIdx = i;
                    g->wrongRejectCooldown = 0.75f;
                    PlayGameSfx(&g->audio, SFX_PICKUP_BAD);
                    DamagePlayer(&g->player, HP_PER_HEART, &g->audio);
                    const char *ordName = (g->screen == SCREEN_MISSION1_PREORDER) ? "Pre-order" : "In-order";
                    SetToast(g, TextFormat("Wrong %s! Node %c:%d is not next (need %c:%d) -1 Heart!",
                                           ordName, it->label, it->value,
                                           seq[g->missionProgress].label, seq[g->missionProgress].value),
                             RED, 2.2f);
                }
            }
        }
    }

    /* Completion bonus award */
    if (g->missionProgress >= BST_NODE_COUNT && !g->stageAwardedBonus) {
        g->stageAwardedBonus = true;
        int reward = (g->screen == SCREEN_MISSION3_POSTORDER) ? 50 : 20;
        g->player.coins += reward;
        SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
        g->coinPopupAmount = reward;
        g->coinPopupTimer = 2.0f;
        g->coinPopupPos = (Vector2){ g->player.pos.x * WORLD_SCALE, g->player.pos.y * WORLD_SCALE - 90.0f };
        PlayGameSfx(&g->audio, SFX_COIN);
        SetToast(g, TextFormat("Mission complete! +%d coins — head to the open exit!", reward), GOLD, 3.0f);
    }

    /* Exit portal transition once objective is complete */
    if (g->missionProgress >= BST_NODE_COUNT &&
        CheckCollisionPointRec(g->player.pos, g->world.exitZone)) {
        if (g->screen == SCREEN_MISSION1_PREORDER) {
            SetupMission2(g, false);
        } else if (g->screen == SCREEN_MISSION2_INORDER) {
            SetupMission3(g, false);
        } else if (g->screen == SCREEN_MISSION3_POSTORDER) {
            PlayGameSfx(&g->audio, SFX_VICTORY);
            g->screen = SCREEN_VICTORY;
        }
    }
}

void UpdateGame(GameState *g, float dt) {
    if (dt > 0.05f) dt = 0.05f;
    Vector2 mouse = GetVirtualMousePos();

    if (g->toastTimer > 0.0f) g->toastTimer -= dt;
    if (g->wrongRejectCooldown > 0.0f) g->wrongRejectCooldown -= dt;
    if (g->coinPopupTimer > 0.0f) g->coinPopupTimer -= dt;

    g->idleAnimTimer += dt;
    if (g->idleAnimTimer >= 0.14f) {
        g->idleAnimTimer = 0.0f;
        g->knightIdleFrame = (g->knightIdleFrame + 1) % 6;
        g->kingIdleFrame = (g->kingIdleFrame + 1) % 8;
        g->guardIdleFrame = (g->guardIdleFrame + 1) % 6;
    }

    BgmTrack desiredBgm = BGM_MENU_PEACEFUL;
    if (g->screen == SCREEN_MISSION1_PREORDER ||
        g->screen == SCREEN_MISSION2_INORDER ||
        g->screen == SCREEN_MISSION3_POSTORDER ||
        g->screen == SCREEN_GUESSING_CHALLENGE) {
        desiredBgm = BGM_DUNGEON_TENSE;
    } else if (g->screen == SCREEN_VICTORY) {
        desiredBgm = BGM_VICTORY_FANFARE;
    }
    UpdateAudioSystem(&g->audio, desiredBgm);

    switch (g->screen) {
        case SCREEN_MAIN_MENU: {
            if (g->menuOverlay == OVERLAY_SHOP) {
                UpdateShopOverlay(g, mouse);
            } else if (g->menuOverlay == OVERLAY_SETTINGS) {
                UpdateSettingsOverlay(g, mouse);
            } else if (g->menuOverlay == OVERLAY_HOWTO) {
                if (DrawMenuButton((Rectangle){ 1345, 175, 115, 58 }, "BACK", 28, mouse, &g->audio) ||
                    IsKeyPressed(KEY_ESCAPE)) {
                    g->menuOverlay = OVERLAY_NONE;
                }
            } else {
                if (DrawMenuButton((Rectangle){ 100, 488, 560, 118 }, "PLAY", 46, mouse, &g->audio)) {
                    StartNewAdventure(g);
                } else if (DrawMenuButton((Rectangle){ 100, 628, 560, 118 }, "SHOP", 46, mouse, &g->audio)) {
                    g->menuOverlay = OVERLAY_SHOP;
                } else if (DrawMenuButton((Rectangle){ 100, 768, 560, 118 }, "EXIT", 46, mouse, &g->audio)) {
                    g->shouldExit = true;
                } else if (CheckCollisionPointRec(mouse, (Rectangle){ 1632, 932, 92, 92 }) &&
                           IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    PlayGameSfx(&g->audio, SFX_CLICK);
                    g->menuOverlay = OVERLAY_SETTINGS;
                } else if (CheckCollisionPointRec(mouse, (Rectangle){ 1764, 932, 92, 92 }) &&
                           IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    PlayGameSfx(&g->audio, SFX_CLICK);
                    g->menuOverlay = OVERLAY_HOWTO;
                }
            }
        } break;

        case SCREEN_STORY_INTRO: {
            if (g->dialogueStep == 2 && !g->introCoinsGranted) {
                g->introCoinsGranted = true;
                g->player.coins += 10;
                SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
                g->coinPopupAmount = 10;
                g->coinPopupTimer = 2.0f;
                g->coinPopupPos = (Vector2){ 1190.0f, 445.0f };
                PlayGameSfx(&g->audio, SFX_COIN);
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
                PlayGameSfx(&g->audio, SFX_CLICK);
                g->dialogueStep++;
                if (g->dialogueStep >= 3) {
                    g->screen = SCREEN_ENTRANCE_DIALOGUE;
                    g->dialogueStep = 0;
                    g->entranceWalkProgress = 0.0f;
                }
            }
        } break;

        case SCREEN_ENTRANCE_DIALOGUE: {
            if (g->entranceWalkProgress < 1.0f) {
                g->entranceWalkProgress += dt * 0.75f;
                if (g->entranceWalkProgress > 1.0f) g->entranceWalkProgress = 1.0f;
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
                PlayGameSfx(&g->audio, SFX_CLICK);
                g->dialogueStep++;
                if (g->dialogueStep >= 4) {
                    InitGuessBattle(&g->battle);
                    g->screen = SCREEN_GUESSING_CHALLENGE;
                }
            }
        } break;

        case SCREEN_GUESSING_CHALLENGE: {
            UpdateGuessBattle(&g->battle, &g->player, &g->audio, mouse, dt);
            if (g->battle.finishedWin) {
                SetupMission1(g, true);
            }
        } break;

        case SCREEN_MISSION1_PREORDER:
        case SCREEN_MISSION2_INORDER:
        case SCREEN_MISSION3_POSTORDER:
            HandleDungeonCombatAndProgress(g, dt, mouse);
            break;

        case SCREEN_VICTORY: {
            if (DrawMenuButton((Rectangle){ 126, 496, 616, 126 }, "PLAY AGAIN", 44, mouse, &g->audio)) {
                StartNewAdventure(g);
            } else if (DrawMenuButton((Rectangle){ 126, 646, 616, 126 }, "MAIN MENU", 44, mouse, &g->audio)) {
                g->screen = SCREEN_MAIN_MENU;
                g->menuOverlay = OVERLAY_NONE;
            } else if (DrawMenuButton((Rectangle){ 126, 796, 616, 126 }, "EXIT", 44, mouse, &g->audio)) {
                g->shouldExit = true;
            }
        } break;
    }
}

static void DrawTopHUD(const GameState *g) {
    /* 5-heart health bar top-left matching 2.png - 24.png (supports half-heart steps) */
    for (int i = 0; i < g->player.maxHearts; i++) {
        Rectangle hDst = { 24.0f + i * 48.0f, 18.0f, 44.0f, 44.0f };
        int heartHp = g->player.hp - i * HP_PER_HEART;
        if (heartHp >= HP_PER_HEART) {
            DrawTexturePro(g->assets.texHearts, GetHeartFrame(true), hDst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        } else if (heartHp == 1) {
            Rectangle fullSrc = GetHeartFrame(true);
            Rectangle halfSrc = { fullSrc.x, fullSrc.y, fullSrc.width * 0.5f, fullSrc.height };
            Rectangle halfDst = { hDst.x, hDst.y, hDst.width * 0.5f, hDst.height };
            DrawTexturePro(g->assets.texHearts, GetHeartFrame(false), hDst, (Vector2){ 0, 0 }, 0.0f, WHITE);
            DrawTexturePro(g->assets.texHearts, halfSrc, halfDst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        } else {
            DrawTexturePro(g->assets.texHearts, GetHeartFrame(false), hDst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        }
    }

    Rectangle barSrc = GetRedLifeBarFrame();
    DrawRectangle(24, 68, 474, 24, (Color){ 20, 14, 18, 190 });
    float frac = (g->player.maxHp > 0) ? ((float)g->player.hp / (float)g->player.maxHp) : 0.0f;
    if (frac > 0.0f) {
        Rectangle barCrop = { barSrc.x, barSrc.y, barSrc.width * frac, barSrc.height };
        Rectangle barDst = { 24.0f, 68.0f, 474.0f * frac, 24.0f };
        DrawTexturePro(g->assets.texLifeBar, barCrop, barDst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    /* Potion counter badge if player owns potions */
    if (g->player.potions > 0 &&
        (g->screen == SCREEN_MISSION1_PREORDER ||
         g->screen == SCREEN_MISSION2_INORDER ||
         g->screen == SCREEN_MISSION3_POSTORDER)) {
        DrawRectangleRounded((Rectangle){ 24, 102, 235, 42 }, 0.25f, 4, (Color){ 20, 18, 28, 200 });
        Rectangle pSrc = GetPotionFrame(0);
        DrawTexturePro(g->assets.texPotion, pSrc, (Rectangle){ 32, 105, 24, 34 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
        DrawText(TextFormat("Potions: %d [H]", g->player.potions), 66, 112, 22, (Color){ 255, 190, 190, 255 });
    }

    /* Top-right coin balance */
    int coinFrame = (int)(GetTime() * 8.0) % 6;
    Rectangle cSrc = GetCoinFrame(coinFrame);
    float cAspect = cSrc.width / cSrc.height;
    float cH = 56.0f;
    float cW = cH * cAspect;
    DrawTexturePro(g->assets.texCoins, cSrc, (Rectangle){ 1775.0f - cW * 0.5f, 28.0f, cW, cH },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
    DrawText(TextFormat("%d", g->player.coins), 1825, 36, 44, GOLD);
}

static void DrawDialogueBox(const GameAssets *assets, const char *line1, const char *line2, bool showPrompt) {
    if (showPrompt) {
        const char *prompt = "-Click anywhere to continue-";
        int pw = MeasureText(prompt, 26);
        DrawRectangle(960 - pw / 2 - 14, 774, pw + 28, 36, (Color){ 15, 15, 20, 140 });
        DrawText(prompt, 960 - pw / 2, 778, 26, RAYWHITE);
    }

    Rectangle boxSrc = GetDialogueBoxFrame();
    Rectangle boxDst = { 315, 816, 1290, 264 };
    DrawTexturePro(assets->texDialogueBox, boxSrc, boxDst, (Vector2){ 0, 0 }, 0.0f, WHITE);

    if (line1 && line1[0]) {
        DrawText(line1, 382, 892, 25, BLACK);
    }
    if (line2 && line2[0]) {
        DrawText(line2, 382, 950, 25, BLACK);
    }
}

typedef struct TreeNodePos {
    const BSTNode *node;
    float x;
    float y;
} TreeNodePos;

static void CollectBstLayout(const BSTNode *node, int depth, int maxDepth, int *inorderSlot,
                               TreeNodePos *outNodes, int *outCount) {
    if (node == NULL || *outCount >= BST_NODE_COUNT) return;
    CollectBstLayout(node->left, depth + 1, maxDepth, inorderSlot, outNodes, outCount);

    int slot = *inorderSlot;
    (*inorderSlot)++;
    /* Inner parchment of texMapStyleTablet scaled to {1388,96,504,310}: x in [1484..1796], y in [172..322] */
    float x = 1488.0f + (float)slot * 51.0f;
    float stepY = (maxDepth <= 3) ? 62.0f : 48.0f;
    float startY = (maxDepth <= 3) ? 184.0f : 174.0f;
    outNodes[*outCount].node = node;
    outNodes[*outCount].x = x;
    outNodes[*outCount].y = startY + (float)depth * stepY;
    (*outCount)++;

    CollectBstLayout(node->right, depth + 1, maxDepth, inorderSlot, outNodes, outCount);
}

static const TreeNodePos *FindNodePos(const TreeNodePos *arr, int count, const BSTNode *target) {
    for (int i = 0; i < count; i++) {
        if (arr[i].node == target) return &arr[i];
    }
    return NULL;
}

static void DrawMapStyleArrow(Vector2 from, Vector2 to, float nodeRadius, Color col) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < nodeRadius * 2.0f + 4.0f) return;
    float ux = dx / len;
    float uy = dy / len;

    Vector2 p0 = { from.x + ux * (nodeRadius + 1.0f), from.y + uy * (nodeRadius + 1.0f) };
    Vector2 p1 = { to.x - ux * (nodeRadius + 1.0f), to.y - uy * (nodeRadius + 1.0f) };
    DrawLineEx(p0, p1, 3.2f, col);

    /* Small directional traversal arrow offset neatly alongside the edge matching map style.png */
    float px = -uy * 7.0f;
    float py = ux * 7.0f;
    Vector2 a0 = { from.x + ux * (nodeRadius + 7.0f) + px, from.y + uy * (nodeRadius + 7.0f) + py };
    Vector2 a1 = { to.x - ux * (nodeRadius + 7.0f) + px,   to.y - uy * (nodeRadius + 7.0f) + py };
    DrawLineEx(a0, a1, 1.8f, (Color){ 66, 46, 20, 190 });
    Vector2 tip = a1;
    Vector2 wing1 = { tip.x - ux * 6.0f - uy * 3.5f, tip.y - uy * 6.0f + ux * 3.5f };
    Vector2 wing2 = { tip.x - ux * 6.0f + uy * 3.5f, tip.y - uy * 6.0f - ux * 3.5f };
    DrawTriangle(tip, wing1, wing2, (Color){ 66, 46, 20, 210 });
}

static void DrawBstNodeCircleStyle(const BSTNode *node, float cx, float cy, float radius,
                                   const TraversalItem *seq, int progress) {
    bool visited = false;
    bool isNext = false;
    for (int i = 0; i < progress && i < BST_NODE_COUNT; i++) {
        if (seq[i].value == node->value) visited = true;
    }
    if (progress < BST_NODE_COUNT && seq[progress].value == node->value) {
        isNext = true;
    }

    /* Warm parchment tan node style matching Assets_Objects/map style.png */
    Color fill = visited ? (Color){ 126, 186, 114, 255 }
                         : (isNext ? (Color){ 246, 204, 82, 255 } : (Color){ 194, 170, 124, 255 });
    Color border = (Color){ 44, 28, 10, 255 };

    DrawCircle((int)cx, (int)cy, radius, fill);
    DrawCircleLines((int)cx, (int)cy, radius, border);
    DrawCircleLines((int)cx, (int)cy, radius - 1.5f, border);
    if (isNext) {
        DrawCircleLines((int)cx, (int)cy, radius + 3.0f, (Color){ 170, 42, 18, 255 });
    }

    const char *txt = TextFormat("%d", node->value);
    int tw = MeasureText(txt, 19);
    DrawText(txt, (int)cx - tw / 2, (int)cy - 9, 19, (Color){ 30, 18, 6, 255 });
}

static void DrawBstPanel(const GameState *g) {
    Rectangle toggleBtn = { 1680, 410, 212, 38 };
    DrawRectangleRounded(toggleBtn, 0.25f, 4, (Color){ 26, 22, 20, 230 });
    DrawRectangleRoundedLinesEx(toggleBtn, 0.25f, 4, 2.0f, GOLD);
    DrawText(g->showBstOverlay ? "HIDE MAP [TAB]" : "SHOW MAP [TAB]", 1698, 419, 20, GOLD);

    if (!g->showBstOverlay) return;

    const TraversalItem *seq = g->preorderSeq;
    const char *title = "PRE-ORDER (Root->L->R)";
    if (g->screen == SCREEN_MISSION2_INORDER) {
        seq = g->inorderSeq;
        title = "IN-ORDER (L->Root->R)";
    } else if (g->screen == SCREEN_MISSION3_POSTORDER) {
        seq = g->postorderSeq;
        title = "POST-ORDER (L->R->Root)";
    }

    Rectangle tabletDst = { 1388, 96, 504, 310 };
    if (g->assets.texMapStyleTablet.id > 0) {
        DrawTexturePro(g->assets.texMapStyleTablet,
                       (Rectangle){ 0, 0, (float)g->assets.texMapStyleTablet.width,
                                    (float)g->assets.texMapStyleTablet.height },
                       tabletDst, (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangleRounded(tabletDst, 0.08f, 6, (Color){ 172, 150, 110, 255 });
        DrawRectangleRoundedLinesEx(tabletDst, 0.08f, 6, 8.0f, (Color){ 64, 65, 60, 255 });
    }

    /* Compute dynamic node layout from the playthrough's generated BST */
    TreeNodePos nodes[BST_NODE_COUNT];
    int nodeCount = 0;
    int slot = 0;
    int maxDepth = getBSTHeight(g->bstRoot);
    CollectBstLayout(g->bstRoot, 0, maxDepth, &slot, nodes, &nodeCount);

    const float radius = 20.0f;
    const Color edgeCol = { 48, 30, 12, 255 };
    for (int i = 0; i < nodeCount; i++) {
        const BSTNode *n = nodes[i].node;
        Vector2 pFrom = { nodes[i].x, nodes[i].y };
        if (n->left) {
            const TreeNodePos *lc = FindNodePos(nodes, nodeCount, n->left);
            if (lc) DrawMapStyleArrow(pFrom, (Vector2){ lc->x, lc->y }, radius, edgeCol);
        }
        if (n->right) {
            const TreeNodePos *rc = FindNodePos(nodes, nodeCount, n->right);
            if (rc) DrawMapStyleArrow(pFrom, (Vector2){ rc->x, rc->y }, radius, edgeCol);
        }
    }

    for (int i = 0; i < nodeCount; i++) {
        DrawBstNodeCircleStyle(nodes[i].node, nodes[i].x, nodes[i].y, radius, seq, g->missionProgress);
    }

    /* Compact header bar left of toggle button */
    DrawRectangleRounded((Rectangle){ 1388, 410, 282, 38 }, 0.25f, 4, (Color){ 26, 22, 20, 230 });
    DrawRectangleRoundedLinesEx((Rectangle){ 1388, 410, 282, 38 }, 0.25f, 4, 2.0f, (Color){ 185, 145, 78, 255 });
    DrawText(title, 1400, 419, 19, GOLD);
}

static void DrawDungeonScreen(const GameState *g, Vector2 mouse) {
    Texture2D mapTex = g->assets.mapKeys;
    if (g->screen == SCREEN_MISSION2_INORDER) mapTex = g->assets.mapTreasures;
    else if (g->screen == SCREEN_MISSION3_POSTORDER) mapTex = g->assets.mapGuardians;

    Camera2D cam = { 0 };
    cam.offset = (Vector2){ 0.0f, -g->cameraY };
    cam.target = (Vector2){ 0.0f, 0.0f };
    cam.zoom = 1.0f;

    BeginMode2D(cam);

    DrawTexturePro(mapTex,
                   (Rectangle){ 0, 0, (float)mapTex.width, (float)mapTex.height },
                   (Rectangle){ 0, 0, MAP_TEX_W * WORLD_SCALE, MAP_TEX_H * WORLD_SCALE },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);

    DrawWorldDoors(&g->world, g->missionProgress);

    /* Draw Keys (Mission 1) or Chests (Mission 2) */
    const TraversalItem *seq = (g->screen == SCREEN_MISSION1_PREORDER) ? g->preorderSeq : g->inorderSeq;
    int nextVal = (g->missionProgress < BST_NODE_COUNT) ? seq[g->missionProgress].value : -1;

    if (g->screen == SCREEN_MISSION1_PREORDER) {
        for (int i = 0; i < BST_NODE_COUNT; i++) {
            const CollectibleNode *it = &g->items[i];
            if (!it->active || it->collected) continue;
            Vector2 wp = { it->pos.x * WORLD_SCALE, it->pos.y * WORLD_SCALE };
            float bob = sinf((float)GetTime() * 4.0f + (float)i) * 5.0f;
            bool isTarget = (it->value == nextVal);
            if (isTarget) {
                DrawCircleLines((int)wp.x, (int)(wp.y - 16), 34, GOLD);
            }
            Rectangle kSrc = GetKeyFrame(it->spriteIndex);
            DrawSpriteFrame(g->assets.texKeys, kSrc, (Vector2){ wp.x, wp.y + 12.0f + bob }, 0.22f, false, WHITE);

            const char *lbl = TextFormat("%c:%d", it->label, it->value);
            int tw = MeasureText(lbl, 22);
            DrawRectangle((int)wp.x - tw / 2 - 6, (int)wp.y + 16, tw + 12, 26, (Color){ 15, 15, 24, 210 });
            DrawText(lbl, (int)wp.x - tw / 2, (int)wp.y + 18, 22, isTarget ? GOLD : WHITE);
        }
    } else if (g->screen == SCREEN_MISSION2_INORDER) {
        for (int i = 0; i < BST_NODE_COUNT; i++) {
            const CollectibleNode *it = &g->items[i];
            if (!it->active) continue;
            Vector2 wp = { it->pos.x * WORLD_SCALE, it->pos.y * WORLD_SCALE };
            bool isTarget = (!it->collected && it->value == nextVal);
            if (isTarget) {
                DrawCircleLines((int)wp.x, (int)(wp.y - 12), 40, GOLD);
            }
            Rectangle cSrc = GetChestFrame(it->collected ? 3 : 0);
            DrawSpriteFrame(g->assets.texChest, cSrc, (Vector2){ wp.x, wp.y + 18.0f }, 0.28f, false, WHITE);

            const char *lbl = TextFormat("%c:%d", it->label, it->value);
            int tw = MeasureText(lbl, 22);
            DrawRectangle((int)wp.x - tw / 2 - 6, (int)wp.y + 20, tw + 12, 26, (Color){ 15, 15, 24, 210 });
            DrawText(lbl, (int)wp.x - tw / 2, (int)wp.y + 22, 22,
                     it->collected ? GREEN : (isTarget ? GOLD : WHITE));
        }
    }

    /* Draw Enemies & Projectiles */
    int nextPostVal = (g->screen == SCREEN_MISSION3_POSTORDER && g->missionProgress < BST_NODE_COUNT)
                      ? g->postorderSeq[g->missionProgress].value : -1;
    for (int i = 0; i < g->enemyCount; i++) {
        bool isNext = g->enemies[i].isMissionObjective && (g->enemies[i].bstValue == nextPostVal);
        DrawEnemyWorld(&g->enemies[i], &g->assets, isNext);
    }
    DrawProjectilesWorld(g->projectiles, MAX_PROJECTILES);

    /* Draw Player Knight */
    DrawPlayerWorld(&g->player, &g->assets);

    /* Floating coin reward popup */
    if (g->coinPopupTimer > 0.0f) {
        DrawText(TextFormat("+%d", g->coinPopupAmount),
                 (int)g->coinPopupPos.x, (int)(g->coinPopupPos.y - (2.0f - g->coinPopupTimer) * 28.0f),
                 30, GOLD);
    }

    EndMode2D();

    /* Fixed Screen HUD */
    DrawTopHUD(g);
    DrawBstPanel(g);

    /* Mission label + progress counter bottom-left */
    DrawRectangleRounded((Rectangle){ 24, 982, 460, 74 }, 0.22f, 4, (Color){ 18, 18, 28, 215 });
    DrawRectangleRoundedLinesEx((Rectangle){ 24, 982, 460, 74 }, 0.22f, 4, 2.0f, GOLD);

    if (g->screen == SCREEN_MISSION1_PREORDER) {
        DrawTexturePro(g->assets.texKeys, GetKeyFrame(0), (Rectangle){ 38, 992, 46, 56 },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        DrawText(TextFormat("PRE-ORDER KEYS: %d/7", g->missionProgress), 98, 1006, 28, GOLD);
    } else if (g->screen == SCREEN_MISSION2_INORDER) {
        DrawTexturePro(g->assets.texChest, GetChestFrame(0), (Rectangle){ 38, 994, 54, 52 },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        DrawText(TextFormat("IN-ORDER TREASURE: %d/7", g->missionProgress), 102, 1006, 28, GOLD);
    } else {
        DrawText(TextFormat("POST-ORDER GUARDIANS: %d/7", g->missionProgress), 42, 1006, 28, GOLD);
    }

    /* Controls hint pill bottom-right */
    DrawRectangleRounded((Rectangle){ 1365, 1014, 525, 42 }, 0.25f, 4, (Color){ 18, 18, 28, 195 });
    DrawText("Move: WASD/Arrows  |  Attack: SPACE / Click", 1384, 1025, 20, LIGHTGRAY);

    /* Stage Intro Dialogue */
    if (g->missionIntroOpen) {
        if (g->screen == SCREEN_MISSION1_PREORDER) {
            DrawDialogueBox(&g->assets,
                            "\"Collect all 7 keys in PRE-ORDER (Root -> Left -> Right)",
                            "to unlock every dungeon door. Wrong keys cost 1 heart!\"", true);
        } else if (g->screen == SCREEN_MISSION2_INORDER) {
            DrawDialogueBox(&g->assets,
                            "\"Here are the royal treasures! Fight past the guards and open",
                            "the 7 chests in IN-ORDER (lowest to highest)! Wrong chests cost 1 heart!\"", true);
        } else {
            TraversalItem bossItem = g->postorderSeq[6];
            DrawDialogueBox(&g->assets,
                            "\"The Dark Sanctum! Defeat all 7 guardians in POST-ORDER",
                            TextFormat("(Left -> Right -> Root). Defeat the Minotaur Boss (%d) last!\"", bossItem.value),
                            true);
        }
    }

    /* DEFEATED screen modal when all 5 hearts are lost */
    if (g->player.isDead && g->player.deathTimer >= 0.65f) {
        DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){ 8, 4, 10, 175 });
        Rectangle card = { 540, 320, 840, 450 };
        DrawRectangleRounded(card, 0.08f, 6, (Color){ 30, 22, 32, 250 });
        DrawRectangleRoundedLinesEx(card, 0.08f, 6, 6.0f, (Color){ 185, 138, 66, 255 });

        const char *title = "DEFEATED";
        int tw = MeasureText(title, 68);
        DrawText(title, 960 - tw / 2, 368, 68, (Color){ 228, 62, 62, 255 });

        const char *stageDesc = (g->screen == SCREEN_MISSION1_PREORDER)
                                    ? "You fell during Key Collection (Pre-Order). Retry this stage!"
                                    : ((g->screen == SCREEN_MISSION2_INORDER)
                                           ? "You fell during Treasure Collection (In-Order). Retry this stage!"
                                           : "You fell in the Dark Sanctum (Post-Order). Retry this stage!");
        int sw = MeasureText(stageDesc, 25);
        DrawText(stageDesc, 960 - sw / 2, 472, 25, RAYWHITE);
        DrawText("Saved coins, skins, potions, and the current BST remain preserved.",
                 612, 520, 22, (Color){ 210, 195, 150, 255 });

        Rectangle restartBtn = { 620, 625, 320, 86 };
        Rectangle quitBtn    = { 980, 625, 320, 86 };
        bool rHov = CheckCollisionPointRec(mouse, restartBtn);
        bool qHov = CheckCollisionPointRec(mouse, quitBtn);

        DrawRectangleRounded(restartBtn, 0.35f, 6, rHov ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
        DrawRectangleRoundedLinesEx(restartBtn, 0.35f, 6, 5.0f, rHov ? (Color){ 178, 96, 22, 255 } : BLACK);
        int rw = MeasureText("Restart game", 32);
        DrawText("Restart game", (int)(restartBtn.x + (restartBtn.width - rw) * 0.5f), 652, 32, BLACK);

        DrawRectangleRounded(quitBtn, 0.35f, 6, qHov ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
        DrawRectangleRoundedLinesEx(quitBtn, 0.35f, 6, 5.0f, qHov ? (Color){ 178, 96, 22, 255 } : BLACK);
        int qw = MeasureText("Quit", 32);
        DrawText("Quit", (int)(quitBtn.x + (quitBtn.width - qw) * 0.5f), 652, 32, BLACK);
    }
}

static void DrawMenuOverlays(const GameState *g, Vector2 mouse) {
    if (g->menuOverlay == OVERLAY_NONE) return;
    DrawRectangle(0, 0, VIRTUAL_W, VIRTUAL_H, (Color){ 0, 0, 0, 165 });

    if (g->menuOverlay == OVERLAY_SHOP) {
        Rectangle panel = { 390, 140, 1140, 790 };
        DrawRectangleRounded(panel, 0.06f, 6, (Color){ 32, 26, 38, 248 });
        DrawRectangleRoundedLinesEx(panel, 0.06f, 6, 5.0f, GOLD);

        DrawText("KNIGHT ARMORY & POTION SHOP", 450, 172, 40, GOLD);
        DrawText(TextFormat("Coins: %d   |   Potions Held: %d/5", g->player.coins, g->player.potions),
                 450, 224, 28, RAYWHITE);

        const char *names[OUTFIT_COUNT] = { "Royal Azure", "Crimson Paladin", "Golden Champion", "Shadow Warden" };
        const Color tints[OUTFIT_COUNT] = {
            WHITE, { 255, 155, 155, 255 }, { 255, 232, 125, 255 }, { 165, 175, 235, 255 }
        };
        const int prices[OUTFIT_COUNT] = { 0, 10, 20, 30 };

        for (int i = 0; i < OUTFIT_COUNT; i++) {
            float x = 475.0f + i * 245.0f;
            Rectangle card = { x, 285, 225, 340 };
            DrawRectangleRounded(card, 0.08f, 4, (Color){ 48, 40, 58, 255 });
            DrawRectangleRoundedLinesEx(card, 0.08f, 4, 3.0f,
                                        (g->player.selectedOutfit == i) ? GOLD : GRAY);

            Rectangle kSrc = GetKnightFrame(ANIM_IDLE, g->knightIdleFrame, NULL);
            DrawSpriteFrame(g->assets.texKnight, kSrc, (Vector2){ x + 112.0f, 470.0f }, 1.0f, false, tints[i]);

            int nw = MeasureText(names[i], 22);
            DrawText(names[i], (int)(x + (225 - nw) * 0.5f), 495, 22, WHITE);

            Rectangle btn = { x + 10.0f, 545.0f, 205.0f, 62.0f };
            bool hov = CheckCollisionPointRec(mouse, btn);
            DrawRectangleRounded(btn, 0.35f, 6, hov ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
            DrawRectangleRoundedLinesEx(btn, 0.35f, 6, 4.0f, BLACK);
            const char *bl = (g->player.selectedOutfit == i) ? "EQUIPPED"
                             : (g->player.ownedOutfits[i] ? "EQUIP" : TextFormat("BUY (%d)", prices[i]));
            int bw = MeasureText(bl, 22);
            DrawText(bl, (int)(btn.x + (btn.width - bw) * 0.5f), (int)btn.y + 20, 22, BLACK);
        }

        /* Potion purchase row */
        Rectangle potRow = { 475, 660, 970, 210 };
        DrawRectangleRounded(potRow, 0.08f, 4, (Color){ 48, 40, 58, 255 });
        DrawRectangleRoundedLinesEx(potRow, 0.08f, 4, 3.0f, (Color){ 200, 120, 120, 255 });
        DrawTexturePro(g->assets.texPotion, GetPotionFrame(1), (Rectangle){ 520, 686, 115, 160 },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        DrawText("Healing Elixir (+2 Hearts in Dungeons)", 675, 695, 30, GOLD);
        DrawText("Press [H] during any dungeon mission to heal.", 675, 735, 24, LIGHTGRAY);
        Rectangle pBtn = { 765, 775, 390, 72 };
        bool phov = CheckCollisionPointRec(mouse, pBtn);
        DrawRectangleRounded(pBtn, 0.35f, 6, phov ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
        DrawRectangleRoundedLinesEx(pBtn, 0.35f, 6, 4.0f, BLACK);
        DrawText("BUY HEALTH POTION (5 COINS)", 785, 799, 22, BLACK);

        Rectangle bBtn = { 1365, 165, 115, 58 };
        DrawRectangleRounded(bBtn, 0.35f, 6, CheckCollisionPointRec(mouse, bBtn) ? GOLD : LIGHTGRAY);
        DrawText("BACK", 1390, 180, 26, BLACK);
    } else if (g->menuOverlay == OVERLAY_SETTINGS) {
        Rectangle panel = { 480, 180, 960, 640 };
        DrawRectangleRounded(panel, 0.06f, 6, (Color){ 32, 26, 38, 248 });
        DrawRectangleRoundedLinesEx(panel, 0.06f, 6, 5.0f, GOLD);
        DrawText("AUDIO SETTINGS", 545, 218, 42, GOLD);

        DrawText(TextFormat("Music Volume: %d%%", (int)roundf(g->audio.musicVolume * 100.0f)), 1015, 330, 24, WHITE);
        DrawRectangle(1005, 380, 245, 24, DARKGRAY);
        DrawRectangle(1005, 380, (int)(245 * g->audio.musicVolume), 24, GOLD);

        DrawText(TextFormat("SFX Volume: %d%%", (int)roundf(g->audio.sfxVolume * 100.0f)), 1015, 475, 24, WHITE);
        DrawRectangle(1005, 525, 245, 24, DARKGRAY);
        DrawRectangle(1005, 525, (int)(245 * g->audio.sfxVolume), 24, SKYBLUE);

        /* Visual static buttons matching UpdateSettingsOverlay hitboxes */
        struct { Rectangle r; const char *t; int fs; } btns[] = {
            { { 1310, 210, 115, 58 }, "BACK", 28 },
            { { 620, 360, 260, 66 }, g->audio.musicEnabled ? "MUSIC: ON" : "MUSIC: OFF", 26 },
            { { 920, 365, 70, 56 }, "-", 32 },
            { { 1265, 365, 70, 56 }, "+", 32 },
            { { 620, 505, 260, 66 }, g->audio.sfxEnabled ? "SFX: ON" : "SFX: OFF", 26 },
            { { 920, 510, 70, 56 }, "-", 32 },
            { { 1265, 510, 70, 56 }, "+", 32 },
            { { 810, 675, 300, 70 }, "TEST SOUND", 28 }
        };
        for (int i = 0; i < 8; i++) {
            bool h = CheckCollisionPointRec(mouse, btns[i].r);
            DrawRectangleRounded(btns[i].r, 0.35f, 6, h ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
            DrawRectangleRoundedLinesEx(btns[i].r, 0.35f, 6, 4.0f, BLACK);
            int tw = MeasureText(btns[i].t, btns[i].fs);
            DrawText(btns[i].t, (int)(btns[i].r.x + (btns[i].r.width - tw) * 0.5f),
                     (int)(btns[i].r.y + (btns[i].r.height - btns[i].fs) * 0.5f), btns[i].fs, BLACK);
        }
    } else if (g->menuOverlay == OVERLAY_HOWTO) {
        Rectangle panel = { 410, 145, 1100, 760 };
        DrawRectangleRounded(panel, 0.06f, 6, (Color){ 32, 26, 38, 248 });
        DrawRectangleRoundedLinesEx(panel, 0.06f, 6, 5.0f, GOLD);
        DrawText("HOW TO PLAY - GUESS AND TRAVERSE", 470, 185, 38, GOLD);

        const char *lines[] = {
            "1. NUMBER GUESSING DUEL (Entrance Gate):",
            "   - Choose your secret number (1-50) for the Guard to guess.",
            "   - Take turns guessing in 7 tries! Guard uses Binary Search.",
            "   - Buy hints for 2 coins to cut the remaining range in half.",
            "",
            "2. THREE BINARY SEARCH TREE (BST) DUNGEONS:",
            "   A fresh 7-node BST is generated every new playthrough!",
            "   - Mission 1 (PRE-ORDER):  Root -> Left -> Right",
            "   - Mission 2 (IN-ORDER):   Left -> Root -> Right (ascending)",
            "   - Mission 3 (POST-ORDER): Left -> Right -> Root (Boss last!)",
            "",
            "3. CONTROLS:",
            "   - Move: WASD or Arrow Keys   |   Sword Attack: SPACE, J, or Click",
            "   - Healing Potion: H   |   Toggle Live BST Map: TAB"
        };
        for (int i = 0; i < 14; i++) {
            Color c = (i == 0 || i == 5 || i == 11) ? GOLD : RAYWHITE;
            DrawText(lines[i], 470, 260 + i * 42, 25, c);
        }
        Rectangle bBtn = { 1345, 175, 115, 58 };
        DrawRectangleRounded(bBtn, 0.35f, 6, CheckCollisionPointRec(mouse, bBtn) ? GOLD : LIGHTGRAY);
        DrawText("BACK", 1370, 190, 26, BLACK);
    }
}

void DrawGame(const GameState *g) {
    Vector2 mouse = GetVirtualMousePos();

    BeginTextureMode(g->virtualTarget);
    ClearBackground(BLACK);

    switch (g->screen) {
        case SCREEN_MAIN_MENU: {
            DrawTexturePro(g->assets.bgMainMenu,
                           (Rectangle){ 0, 0, (float)g->assets.bgMainMenu.width, (float)g->assets.bgMainMenu.height },
                           (Rectangle){ 0, 0, VIRTUAL_W, VIRTUAL_H }, (Vector2){ 0, 0 }, 0.0f, WHITE);

            if (g->assets.titleBanner.id > 0) {
                DrawTexturePro(g->assets.titleBanner,
                               (Rectangle){ 0, 0, (float)g->assets.titleBanner.width, (float)g->assets.titleBanner.height },
                               (Rectangle){ 78, 92, 825, 320 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
            }

            /* Render menu buttons visually */
            const char *bLabels[3] = { "PLAY", "SHOP", "EXIT" };
            for (int i = 0; i < 3; i++) {
                Rectangle r = { 100.0f, 488.0f + i * 140.0f, 560.0f, 118.0f };
                bool hov = (g->menuOverlay == OVERLAY_NONE) && CheckCollisionPointRec(mouse, r);
                DrawRectangleRounded(r, 0.36f, 6, hov ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
                DrawRectangleRoundedLinesEx(r, 0.36f, 6, 6.0f, hov ? (Color){ 178, 96, 22, 255 } : BLACK);
                int tw = MeasureText(bLabels[i], 46);
                DrawText(bLabels[i], (int)(r.x + (r.width - tw) * 0.5f), (int)(r.y + 36), 46, BLACK);
            }

            /* Gear (Settings) and ? (How To Play) bottom-right icons matching 1.png */
            Rectangle gearR = { 1632, 932, 92, 92 };
            Rectangle helpR = { 1764, 932, 92, 92 };
            bool gHov = (g->menuOverlay == OVERLAY_NONE) && CheckCollisionPointRec(mouse, gearR);
            bool hHov = (g->menuOverlay == OVERLAY_NONE) && CheckCollisionPointRec(mouse, helpR);

            DrawRectangleRounded(gearR, 0.25f, 4, gHov ? GOLD : (Color){ 194, 158, 108, 255 });
            DrawRectangleRoundedLinesEx(gearR, 0.25f, 4, 4.0f, BLACK);
            DrawCircle(1678, 978, 22, (Color){ 90, 70, 50, 255 });
            DrawCircle(1678, 978, 9, (Color){ 194, 158, 108, 255 });
            for (int k = 0; k < 8; k++) {
                float ang = k * (3.14159f / 4.0f);
                DrawRectangle((int)(1678 + cosf(ang) * 24) - 5, (int)(978 + sinf(ang) * 24) - 5, 10, 10,
                              (Color){ 90, 70, 50, 255 });
            }

            DrawRectangleRounded(helpR, 0.25f, 4, hHov ? GOLD : (Color){ 238, 218, 192, 255 });
            DrawRectangleRoundedLinesEx(helpR, 0.25f, 4, 4.0f, BLACK);
            DrawText("?", 1794, 946, 66, BLACK);

            DrawMenuOverlays(g, mouse);
        } break;

        case SCREEN_STORY_INTRO: {
            DrawTexturePro(g->assets.bgKingdom,
                           (Rectangle){ 0, 0, (float)g->assets.bgKingdom.width, (float)g->assets.bgKingdom.height },
                           (Rectangle){ 0, 0, VIRTUAL_W, VIRTUAL_H }, (Vector2){ 0, 0 }, 0.0f, WHITE);
            DrawTopHUD(g);

            DrawText("KING ZEUS", 435, 396, 28, GOLD);
            DrawSpriteFrame(g->assets.texKing, GetKingIdleFrame(g->kingIdleFrame, NULL),
                            (Vector2){ 512, 645 }, 1.85f, false, WHITE);

            DrawText("KNIGHT", 1152, 396, 28, GOLD);
            DrawSpriteFrame(g->assets.texKnight, GetKnightFrame(ANIM_IDLE, g->knightIdleFrame, NULL),
                            (Vector2){ 1215, 645 }, 1.35f, true, GetPlayerOutfitTint(&g->player));

            if (g->coinPopupTimer > 0.0f) {
                DrawText("+10", (int)g->coinPopupPos.x,
                         (int)(g->coinPopupPos.y - (2.0f - g->coinPopupTimer) * 22.0f), 28, GOLD);
            }

            if (g->dialogueStep == 0) {
                DrawDialogueBox(&g->assets,
                                "KNIGHT: Greetings your highness.",
                                "KING: Hail, brave knight! I have an important quest for you.", false);
            } else if (g->dialogueStep == 1) {
                DrawDialogueBox(&g->assets,
                                "KING: A cruel guardian took my royal treasures. Bring them back to me!",
                                "KNIGHT: Consider your treasures found. I'll defeat the guardian!", false);
            } else {
                DrawDialogueBox(&g->assets,
                                "KING: Take these 10 coins for your journey. You can use them along the way!",
                                "", false);
            }
        } break;

        case SCREEN_ENTRANCE_DIALOGUE: {
            DrawTexturePro(g->assets.bgEntrance,
                           (Rectangle){ 0, 0, (float)g->assets.bgEntrance.width, (float)g->assets.bgEntrance.height },
                           (Rectangle){ 0, 0, VIRTUAL_W, VIRTUAL_H }, (Vector2){ 0, 0 }, 0.0f, WHITE);
            DrawTopHUD(g);

            float kx = 415.0f + (1045.0f - 415.0f) * g->entranceWalkProgress;
            AnimState ks = (g->entranceWalkProgress < 1.0f) ? ANIM_WALK : ANIM_IDLE;
            int kfr = (g->entranceWalkProgress < 1.0f) ? ((int)(GetTime() * 10.0) % 8) : g->knightIdleFrame;

            DrawText("KNIGHT", (int)kx - 52, 415, 28, GOLD);
            DrawSpriteFrame(g->assets.texKnight, GetKnightFrame(ks, kfr, NULL),
                            (Vector2){ kx, 665 }, 1.35f, false, GetPlayerOutfitTint(&g->player));

            DrawText("GUARD", 1412, 390, 28, GOLD);
            DrawSpriteFrame(g->assets.texGuard, GetGuardFrame(ANIM_IDLE, g->guardIdleFrame, NULL),
                            (Vector2){ 1465, 682 }, 1.32f, true, WHITE);

            if (g->entranceWalkProgress >= 1.0f) {
                if (g->dialogueStep == 0) {
                    DrawDialogueBox(&g->assets,
                                    "GUARD: Not so fast, filthy knight! Where do you think you're going?",
                                    "GUARD: No way through! Don't try to get past me!", true);
                } else if (g->dialogueStep == 1) {
                    DrawDialogueBox(&g->assets,
                                    "KNIGHT: You took the kingdom's treasure! I'm taking it back!",
                                    "GUARD: You can only get past me if you beat me in a game!", true);
                } else if (g->dialogueStep == 2) {
                    DrawDialogueBox(&g->assets,
                                    "GUARD: Guess my secret number - if you're brave enough!",
                                    "GUARD: Fair trade! I'll guess your number too - 7 tries only!", true);
                } else {
                    DrawDialogueBox(&g->assets,
                                    "KNIGHT: Deal!",
                                    "GUARD: Deal! I'll beat you! You won't get home later! HAHAHA", true);
                }
            }
        } break;

        case SCREEN_GUESSING_CHALLENGE: {
            DrawGuessBattle(&g->battle, &g->assets, &g->player, mouse);
            DrawTopHUD(g);
        } break;

        case SCREEN_MISSION1_PREORDER:
        case SCREEN_MISSION2_INORDER:
        case SCREEN_MISSION3_POSTORDER:
            DrawDungeonScreen(g, mouse);
            break;

        case SCREEN_VICTORY: {
            DrawTexturePro(g->assets.bgVictory,
                           (Rectangle){ 0, 0, (float)g->assets.bgVictory.width, (float)g->assets.bgVictory.height },
                           (Rectangle){ 0, 0, VIRTUAL_W, VIRTUAL_H }, (Vector2){ 0, 0 }, 0.0f, WHITE);

            if (g->assets.titleBanner.id > 0) {
                DrawTexturePro(g->assets.titleBanner,
                               (Rectangle){ 0, 0, (float)g->assets.titleBanner.width, (float)g->assets.titleBanner.height },
                               (Rectangle){ 156, 98, 760, 320 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
            }

            DrawRectangleRounded((Rectangle){ 960, 120, 820, 185 }, 0.14f, 6, (Color){ 20, 18, 28, 215 });
            DrawRectangleRoundedLinesEx((Rectangle){ 960, 120, 820, 185 }, 0.14f, 6, 4.0f, GOLD);
            DrawText("VICTORY! ROYAL TREASURES RECLAIMED!", 995, 146, 32, GOLD);
            DrawText("Completed Pre-order, In-order & Post-order Traversals", 995, 198, 24, RAYWHITE);
            DrawText(TextFormat("Final Coin Balance: %d", g->player.coins), 995, 244, 28, (Color){ 255, 225, 90, 255 });

            const char *vLabels[3] = { "PLAY AGAIN", "MAIN MENU", "EXIT" };
            for (int i = 0; i < 3; i++) {
                Rectangle r = { 126.0f, 496.0f + i * 150.0f, 616.0f, 126.0f };
                bool hov = CheckCollisionPointRec(mouse, r);
                DrawRectangleRounded(r, 0.36f, 6, hov ? (Color){ 255, 245, 214, 255 } : (Color){ 244, 232, 214, 255 });
                DrawRectangleRoundedLinesEx(r, 0.36f, 6, 6.0f, hov ? (Color){ 178, 96, 22, 255 } : BLACK);
                int tw = MeasureText(vLabels[i], 44);
                DrawText(vLabels[i], (int)(r.x + (r.width - tw) * 0.5f), (int)(r.y + 40), 44, BLACK);
            }

            /* Proud animated knight bottom-right matching 25.png */
            DrawSpriteFrame(g->assets.texKnight, GetKnightFrame(ANIM_IDLE, g->knightIdleFrame, NULL),
                            (Vector2){ 1495, 920 }, 2.0f, true, GetPlayerOutfitTint(&g->player));
        } break;
    }

    /* Toast feedback banner */
    if (g->toastTimer > 0.0f && g->toastText[0]) {
        int tw = MeasureText(g->toastText, 28);
        DrawRectangleRounded((Rectangle){ 960.0f - tw * 0.5f - 28.0f, 22.0f, (float)tw + 56.0f, 52.0f },
                             0.25f, 4, (Color){ 14, 14, 22, 232 });
        DrawRectangleRoundedLinesEx((Rectangle){ 960.0f - tw * 0.5f - 28.0f, 22.0f, (float)tw + 56.0f, 52.0f },
                                    0.25f, 4, 2.5f, g->toastColor);
        DrawText(g->toastText, 960 - tw / 2, 34, 28, g->toastColor);
    }

    EndTextureMode();

    /* Present letterboxed virtual canvas centered at monitor aspect ratio */
    BeginDrawing();
    ClearBackground(BLACK);
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    if (sw > 0.0f && sh > 0.0f) {
        float scale = fminf(sw / VIRTUAL_W, sh / VIRTUAL_H);
        float dstW = VIRTUAL_W * scale;
        float dstH = VIRTUAL_H * scale;
        float ox = (sw - dstW) * 0.5f;
        float oy = (sh - dstH) * 0.5f;

        DrawTexturePro(g->virtualTarget.texture,
                       (Rectangle){ 0, 0, (float)VIRTUAL_W, -(float)VIRTUAL_H },
                       (Rectangle){ ox, oy, dstW, dstH },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
    EndDrawing();
}

void ShutdownGame(GameState *g) {
    if (!g) return;
    if (g->assets.loaded) {
        SaveGameProgress(&g->player, SAVE_FILE_DEFAULT);
    }
    if (g->bstRoot) {
        freeBST(g->bstRoot);
        g->bstRoot = NULL;
    }
    if (g->virtualTarget.id > 0) {
        UnloadRenderTexture(g->virtualTarget);
        g->virtualTarget.id = 0;
    }
    UnloadAudioSystem(&g->audio);
    UnloadGameAssets(&g->assets);
}
