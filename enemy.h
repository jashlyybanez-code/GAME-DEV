#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>
#include "raylib.h"
#include "animation.h"
#include "world.h"
#include "player.h"
#include "audio.h"

#define MAX_ENEMIES 8
#define MAX_PROJECTILES 16

typedef enum EnemyType {
    ENEMY_GUARD = 0,
    ENEMY_SKELETON,
    ENEMY_WITCH,
    ENEMY_MINOTAUR
} EnemyType;

typedef struct Enemy {
    bool active;
    bool alive;
    EnemyType type;

    char bstLabel;          /* 'A'..'G' in Mission 3 (or 0 for patrol guard in Mission 2) */
    int bstValue;           /* Numerical BST node key in Mission 3 */
    bool isMissionObjective;

    Vector2 pos;            /* Foot position in 640x480 map space */
    Vector2 spawnPos;
    float radius;
    bool facingRight;

    int hp;
    int maxHp;
    int damage;
    float detectRange;
    float attackRange;
    float moveSpeed;

    AnimState animState;
    float animTimer;
    int animFrame;

    float attackTimer;
    float attackCooldown;
    bool attackHitApplied;
    float hurtTimer;
    float deathTimer;
    float shockwaveTimer;   /* Visual Minotaur smash effect */
} Enemy;

typedef struct MagicProjectile {
    bool active;
    Vector2 pos;
    Vector2 vel;
    float life;
    int damage;
} MagicProjectile;

/* Spawns an enemy at map coordinates */
void InitEnemy(Enemy *e, EnemyType type, Vector2 pos, char label, int value, bool isObjective);

/* Updates enemy AI, pathing, melee/magic attacks, and animations */
void UpdateEnemy(Enemy *e, const WorldMap *world, Player *player, MagicProjectile *projs,
                 int maxProjs, AudioSystem *audio, float dt);

/* Updates magic bolts fired by Witch Skeletons */
void UpdateProjectiles(MagicProjectile *projs, int maxProjs, const WorldMap *world,
                       Player *player, AudioSystem *audio, float dt);

/* Applies hit to enemy; returns true if enemy died from this blow */
bool DamageEnemy(Enemy *e, int amount, AudioSystem *audio);

/* Draws enemy sprite, BST label/HP indicator, and death/minotaur effects */
void DrawEnemyWorld(const Enemy *e, const GameAssets *assets, bool isNextTarget);

/* Draws active magic projectiles */
void DrawProjectilesWorld(const MagicProjectile *projs, int maxProjs);

#endif /* ENEMY_H */
