#ifndef ANIMATION_H
#define ANIMATION_H

#include <stdbool.h>
#include "raylib.h"

/* Unified logical resolution matching the 1920x1080 reference screenshots */
#define VIRTUAL_W 1920
#define VIRTUAL_H 1080

/* Dungeon map native dimensions (640x480) scaled 3x -> 1920x1440 */
#define MAP_TEX_W 640
#define MAP_TEX_H 480
#define WORLD_SCALE 3.0f

typedef enum AnimState {
    ANIM_IDLE = 0,
    ANIM_WALK,
    ANIM_ATTACK,
    ANIM_DEATH
} AnimState;

typedef struct GameAssets {
    /* Backgrounds */
    Texture2D bgMainMenu;
    Texture2D bgKingdom;
    Texture2D bgEntrance;
    Texture2D bgVictory;
    Texture2D titleBanner;

    /* Map textures */
    Texture2D mapKeys;
    Texture2D mapTreasures;
    Texture2D mapGuardians;
    Texture2D dungeonTileset;

    /* Characters */
    Texture2D texKnight;
    Texture2D texKing;
    Texture2D texGuard;
    Texture2D texSkeleton;
    Texture2D texWitch;
    Texture2D texMinotaur;

    /* Objects & UI */
    Texture2D texChest;
    Texture2D texCoins;
    Texture2D texHearts;
    Texture2D texKeys;
    Texture2D texLifeBar;
    Texture2D texPotion;
    Texture2D texDialogueBox;
    Texture2D texMapStyleTablet;

    /* Effects */
    Texture2D texWeaponFx;
    Texture2D texDeathFx;
    Texture2D texMinotaurFx;

    bool loaded;
} GameAssets;

/* Loads all textures with nearest-neighbor (POINT) filtering and cleans white border on title */
bool LoadGameAssets(GameAssets *assets);

/* Unloads all loaded textures cleanly */
void UnloadGameAssets(GameAssets *assets);

/* Draws a sprite frame anchored by bottom-center (footPos) without stretching */
void DrawSpriteFrame(Texture2D tex, Rectangle src, Vector2 footPos, float scale, bool flipX, Color tint);

/* Animation frame rectangle getters */
Rectangle GetKnightTurnaroundFrame(int poseIndex); /* 0=front, 1=back, 2=left, 3=right, 4=3/4 */
Rectangle GetKnightFrame(AnimState state, int frameIndex, int *outFrameCount);
Rectangle GetKingIdleFrame(int frameIndex, int *outFrameCount);
Rectangle GetGuardFrame(AnimState state, int frameIndex, int *outFrameCount);
Rectangle GetSkeletonFrame(AnimState state, int frameIndex, int *outFrameCount);
Rectangle GetWitchFrame(AnimState state, int frameIndex, int *outFrameCount);
Rectangle GetMinotaurFrame(AnimState state, int frameIndex, int *outFrameCount);

Rectangle GetChestFrame(int frameIndex); /* 0=closed .. 3=open sparkle */
Rectangle GetCoinFrame(int frameIndex);  /* 0..5 */
Rectangle GetKeyFrame(int keyIndex);     /* 0..6 (from 8-key sheet) */
Rectangle GetHeartFrame(bool full);
Rectangle GetRedLifeBarFrame(void);
Rectangle GetPotionFrame(int sizeIndex); /* 0=small, 1=medium, 2=large */
Rectangle GetDialogueBoxFrame(void);

Rectangle GetWeaponFxFrame(int frameIndex);
Rectangle GetDeathFxFrame(int frameIndex);
Rectangle GetMinotaurFxFrame(int frameIndex);

#endif /* ANIMATION_H */
