#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "raylib.h"
#include "animation.h"
#include "world.h"
#include "audio.h"

#define MAX_HEARTS 5
#define HP_PER_HEART 2
#define PLAYER_MAX_HP (MAX_HEARTS * HP_PER_HEART)
#define PLAYER_HIT_INVULN_SEC 2.2f
#define OUTFIT_COUNT 4

typedef struct Player {
    Vector2 pos;            /* Foot position in 640x480 map coordinates */
    float radius;
    float moveSpeed;
    bool facingRight;

    AnimState animState;
    float animTimer;
    int animFrame;

    int hp;                 /* Sub-heart health (0..10, 2 HP per heart) */
    int maxHp;
    int hearts;             /* Synced display hearts ceil(hp/2) (0..5) */
    int maxHearts;
    float invulnTimer;
    float hurtFlashTimer;

    float attackTimer;      /* Active swing timer (>0 while swinging) */
    float attackCooldown;
    bool attackHitChecked;  /* Ensures one hit check per sword swing */

    float stepTimer;
    bool isDead;
    float deathTimer;

    /* Persistent inventory / shop state */
    int coins;
    int potions;
    int selectedOutfit;     /* 0=Azure, 1=Crimson, 2=Golden, 3=Shadow */
    bool ownedOutfits[OUTFIT_COUNT];
} Player;

/* Initializes persistent shop & coin state for a brand-new run */
void InitPlayerPersistent(Player *p);

/* Resets player state for entering or respawning inside a traversal stage */
void ResetPlayerForStage(Player *p, Vector2 spawnPos, bool restoreFullHealth);

/* Returns tint color corresponding to the active shop armor outfit */
Color GetPlayerOutfitTint(const Player *p);

/* Updates movement, wall-sliding collision, animations, attack timing, and potion hotkey */
void UpdatePlayer(Player *p, const WorldMap *world, AudioSystem *audio, float dt, bool allowControl);

/* Triggers a sword swing if off cooldown */
void TriggerPlayerAttack(Player *p, AudioSystem *audio);

/* Applies damage if not invulnerable; returns true if damage was taken */
bool DamagePlayer(Player *p, int amount, AudioSystem *audio);

/* Draws animated Knight + weapon slash overlay in world space */
void DrawPlayerWorld(const Player *p, const GameAssets *assets);

#endif /* PLAYER_H */
