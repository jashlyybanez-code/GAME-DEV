#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "raylib.h"
#include "bst.h"
#include "audio.h"
#include "animation.h"
#include "world.h"
#include "player.h"
#include "enemy.h"
#include "battle.h"

typedef enum GameScreen {
    SCREEN_MAIN_MENU = 0,
    SCREEN_STORY_INTRO,
    SCREEN_ENTRANCE_DIALOGUE,
    SCREEN_GUESSING_CHALLENGE,
    SCREEN_MISSION1_PREORDER,
    SCREEN_MISSION2_INORDER,
    SCREEN_MISSION3_POSTORDER,
    SCREEN_VICTORY
} GameScreen;

typedef enum MenuOverlay {
    OVERLAY_NONE = 0,
    OVERLAY_SHOP,
    OVERLAY_SETTINGS,
    OVERLAY_HOWTO
} MenuOverlay;

typedef struct CollectibleNode {
    bool active;
    bool collected;
    char label;         /* 'A'..'G' */
    int value;          /* BST key value */
    int spriteIndex;    /* Key index 0..6 in Mission 1 */
    Vector2 pos;        /* Map position in 640x480 space */
} CollectibleNode;

typedef struct GameState {
    GameScreen screen;
    MenuOverlay menuOverlay;

    GameAssets assets;
    AudioSystem audio;
    RenderTexture2D virtualTarget;

    /* Real Binary Search Tree & recursive traversal sequences */
    BSTNode *bstRoot;
    unsigned int bstSignature;
    TraversalItem preorderSeq[BST_NODE_COUNT];
    TraversalItem inorderSeq[BST_NODE_COUNT];
    TraversalItem postorderSeq[BST_NODE_COUNT];

    Player player;
    GuessBattle battle;

    /* Story / Entrance cutscene state */
    int dialogueStep;
    bool introCoinsGranted;
    float coinPopupTimer;
    int coinPopupAmount;
    Vector2 coinPopupPos;
    float entranceWalkProgress;
    float idleAnimTimer;
    int knightIdleFrame;
    int kingIdleFrame;
    int guardIdleFrame;

    /* Active dungeon mission state */
    WorldMap world;
    CollectibleNode items[BST_NODE_COUNT];
    Enemy enemies[MAX_ENEMIES];
    int enemyCount;
    MagicProjectile projectiles[MAX_PROJECTILES];
    int missionProgress;    /* 0..7 along current traversal array */
    bool missionIntroOpen;
    bool showBstOverlay;
    float stageCompleteDelay;
    bool stageAwardedBonus;

    /* Feedback banner */
    char toastText[160];
    Color toastColor;
    float toastTimer;
    float wrongRejectCooldown;
    int lastWrongNodeIdx;

    /* Smooth vertical camera for 1920x1440 dungeon map */
    float cameraY;
    bool shouldExit;
} GameState;

/* Initializes all assets, audio, BST, traversal sequences, and initial menu */
bool InitGame(GameState *g);

/* Processes one frame of input and game logic */
void UpdateGame(GameState *g, float dt);

/* Renders the full game scaled cleanly to the desktop window */
void DrawGame(const GameState *g);

/* Frees BST memory, audio device, textures, and render target */
void ShutdownGame(GameState *g);

/* Sets up Mission 1, 2, or 3 cleanly */
void StartMissionStage(GameState *g, int missionIndex, bool restoreHealth);

#endif /* GAME_H */
