#include "enemy.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void SpawnMagicBolt(MagicProjectile *projs, int maxProjs, Vector2 from, Vector2 to, int damage) {
    for (int i = 0; i < maxProjs; i++) {
        if (!projs[i].active) {
            float dx = to.x - from.x;
            float dy = to.y - from.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist < 1.0f) dist = 1.0f;
            projs[i].active = true;
            projs[i].pos = (Vector2){ from.x, from.y - 12.0f };
            projs[i].vel = (Vector2){ (dx / dist) * 110.0f, (dy / dist) * 110.0f };
            projs[i].life = 2.4f;
            projs[i].damage = damage;
            return;
        }
    }
}

void InitEnemy(Enemy *e, EnemyType type, Vector2 pos, char label, int value, bool isObjective) {
    memset(e, 0, sizeof(*e));
    e->active = true;
    e->alive = true;
    e->type = type;
    e->bstLabel = label;
    e->bstValue = value;
    e->isMissionObjective = isObjective;
    e->pos = pos;
    e->spawnPos = pos;
    e->facingRight = false;
    e->animState = ANIM_IDLE;

    if (type == ENEMY_GUARD) {
        e->radius = 9.5f;
        e->maxHp = 2;
        e->damage = 1;
        e->detectRange = 100.0f;
        e->attackRange = 28.0f;
        e->moveSpeed = 44.0f;
    } else if (type == ENEMY_SKELETON) {
        e->radius = 9.0f;
        e->maxHp = 2;
        e->damage = 1;
        e->detectRange = 120.0f;
        e->attackRange = 25.0f;
        e->moveSpeed = 48.0f;
    } else if (type == ENEMY_WITCH) {
        e->radius = 9.0f;
        e->maxHp = 2;
        e->damage = 1;
        e->detectRange = 150.0f;
        e->attackRange = 85.0f; /* Ranged dark-magic caster */
        e->moveSpeed = 36.0f;
    } else {
        /* ENEMY_MINOTAUR Boss */
        e->radius = 13.0f;
        e->maxHp = 5;
        e->damage = 2; /* Deals 1 full heart (2 HP) */
        e->detectRange = 175.0f;
        e->attackRange = 36.0f;
        e->moveSpeed = 52.0f;
    }
    e->hp = e->maxHp;
}

bool DamageEnemy(Enemy *e, int amount, AudioSystem *audio) {
    if (!e->active || !e->alive || amount <= 0) return false;
    e->hp -= amount;
    e->hurtTimer = 0.22f;
    if (e->hp <= 0) {
        e->hp = 0;
        e->alive = false;
        e->animState = ANIM_DEATH;
        e->animFrame = 0;
        e->animTimer = 0.0f;
        e->deathTimer = 0.0f;
        PlayGameSfx(audio, SFX_GUARDIAN_DEFEAT);
        return true;
    }
    PlayGameSfx(audio, SFX_ENEMY_HIT);
    return false;
}

void UpdateEnemy(Enemy *e, const WorldMap *world, Player *player, MagicProjectile *projs,
                 int maxProjs, AudioSystem *audio, float dt) {
    if (!e->active) return;

    if (e->hurtTimer > 0.0f) e->hurtTimer -= dt;
    if (e->shockwaveTimer > 0.0f) e->shockwaveTimer -= dt;
    if (e->attackCooldown > 0.0f) e->attackCooldown -= dt;

    if (!e->alive) {
        e->deathTimer += dt;
        e->animState = ANIM_DEATH;
        e->animTimer += dt;
        int maxFrames = (e->type == ENEMY_MINOTAUR) ? 7 : 8;
        if (e->animTimer >= 0.10f && e->animFrame < maxFrames - 1) {
            e->animTimer = 0.0f;
            e->animFrame++;
        }
        return;
    }

    float dx = player->pos.x - e->pos.x;
    float dy = player->pos.y - e->pos.y;
    float dist = sqrtf(dx * dx + dy * dy);
    bool canSee = !player->isDead && (dist <= e->detectRange) && HasLineOfSight(world, e->pos, player->pos);

    if (e->attackTimer > 0.0f) {
        e->attackTimer -= dt;
        e->animState = ANIM_ATTACK;
        e->animTimer += dt;
        if (e->animTimer >= 0.10f) {
            e->animTimer = 0.0f;
            if (e->animFrame < 7) e->animFrame++;
        }

        /* Apply hit around swing apex (frame 5) so player has clear time to dodge or strike */
        if (!e->attackHitApplied && e->animFrame >= 5) {
            e->attackHitApplied = true;
            if (e->type == ENEMY_WITCH && projs != NULL) {
                SpawnMagicBolt(projs, maxProjs, e->pos, player->pos, e->damage);
            } else if (dist <= e->attackRange + 4.0f && HasLineOfSight(world, e->pos, player->pos)) {
                if (DamagePlayer(player, e->damage, audio) && dist > 0.1f) {
                    Vector2 push = { (-dx / dist) * 10.0f, (-dy / dist) * 10.0f };
                    ResolveMovement(world, &player->pos, push, player->radius);
                }
                if (e->type == ENEMY_MINOTAUR) {
                    e->shockwaveTimer = 0.45f;
                }
            } else if (e->type == ENEMY_MINOTAUR) {
                e->shockwaveTimer = 0.45f;
            }
        }

        if (e->attackTimer <= 0.0f) {
            e->attackTimer = 0.0f;
            e->animState = ANIM_IDLE;
            e->animFrame = 0;
            e->animTimer = 0.0f;
        }
        return;
    }

    if (canSee) {
        if (dx < -1.0f) e->facingRight = false;
        else if (dx > 1.0f) e->facingRight = true;

        if (dist <= e->attackRange) {
            if (e->attackCooldown <= 0.0f && player->invulnTimer <= 0.25f) {
                e->attackTimer = 0.80f;
                e->attackCooldown = (e->type == ENEMY_MINOTAUR) ? 2.20f : 2.40f;
                e->attackHitApplied = false;
                e->animState = ANIM_ATTACK;
                e->animFrame = 0;
                e->animTimer = 0.0f;
            } else {
                e->animState = ANIM_IDLE;
                e->animTimer += dt;
                if (e->animTimer >= 0.16f) {
                    e->animTimer = 0.0f;
                    e->animFrame = (e->animFrame + 1) % 6;
                }
            }
        } else {
            /* Move toward player with wall-sliding */
            float nx = dx / dist;
            float ny = dy / dist;
            ResolveMovement(world, &e->pos, (Vector2){ nx * e->moveSpeed * dt, ny * e->moveSpeed * dt }, e->radius);

            if (e->animState != ANIM_WALK) {
                e->animState = ANIM_WALK;
                e->animFrame = 0;
                e->animTimer = 0.0f;
            }
            e->animTimer += dt;
            if (e->animTimer >= 0.10f) {
                e->animTimer = 0.0f;
                e->animFrame = (e->animFrame + 1) % 8;
            }
        }
    } else {
        if (e->animState != ANIM_IDLE) {
            e->animState = ANIM_IDLE;
            e->animFrame = 0;
            e->animTimer = 0.0f;
        }
        e->animTimer += dt;
        if (e->animTimer >= 0.16f) {
            e->animTimer = 0.0f;
            e->animFrame = (e->animFrame + 1) % 6;
        }
    }
}

void UpdateProjectiles(MagicProjectile *projs, int maxProjs, const WorldMap *world,
                       Player *player, AudioSystem *audio, float dt) {
    for (int i = 0; i < maxProjs; i++) {
        if (!projs[i].active) continue;
        projs[i].pos.x += projs[i].vel.x * dt;
        projs[i].pos.y += projs[i].vel.y * dt;
        projs[i].life -= dt;

        if (projs[i].life <= 0.0f || !IsPositionWalkable(world, projs[i].pos, 2.0f)) {
            projs[i].active = false;
            continue;
        }

        float dx = projs[i].pos.x - player->pos.x;
        float dy = projs[i].pos.y - (player->pos.y - 10.0f);
        if (dx * dx + dy * dy <= 14.0f * 14.0f) {
            DamagePlayer(player, projs[i].damage, audio);
            projs[i].active = false;
        }
    }
}

void DrawEnemyWorld(const Enemy *e, const GameAssets *assets, bool isNextTarget) {
    if (!e->active) return;

    Vector2 screenFoot = { e->pos.x * WORLD_SCALE, e->pos.y * WORLD_SCALE };
    Texture2D tex = assets->texGuard;
    Rectangle src = { 0 };
    float scale = 0.56f;
    int count = 1;
    bool flipX = !e->facingRight;

    if (e->type == ENEMY_GUARD) {
        tex = assets->texGuard;
        src = GetGuardFrame(e->animState, e->animFrame, &count);
        /* Guard body is 152px inside a 211px frame (tall spear above helmet) */
        scale = 0.72f;
    } else if (e->type == ENEMY_SKELETON) {
        tex = assets->texSkeleton;
        src = GetSkeletonFrame(e->animState, e->animFrame, &count);
        scale = 0.82f;
    } else if (e->type == ENEMY_WITCH) {
        tex = assets->texWitch;
        src = GetWitchFrame(e->animState, e->animFrame, &count);
        scale = 0.82f;
    } else {
        tex = assets->texMinotaur;
        src = GetMinotaurFrame(e->animState, e->animFrame, &count);
        scale = 1.15f;
        /* Minotaur spritesheet poses face LEFT by default, so flip when facingRight */
        flipX = e->facingRight;
    }

    if (e->alive && isNextTarget) {
        float pulse = 36.0f + 5.0f * sinf((float)GetTime() * 6.0f);
        DrawEllipseLines((int)screenFoot.x, (int)screenFoot.y - 6, pulse, pulse * 0.45f, GOLD);
    }

    Color tint = (e->hurtTimer > 0.0f) ? (Color){ 255, 95, 95, 255 } : WHITE;
    DrawSpriteFrame(tex, src, screenFoot, scale, flipX, tint);

    if (e->shockwaveTimer > 0.0f) {
        float prog = 1.0f - (e->shockwaveTimer / 0.45f);
        int fxIdx = (int)(prog * 7.0f);
        if (fxIdx < 0) fxIdx = 0;
        if (fxIdx > 7) fxIdx = 7;
        Rectangle fx = GetMinotaurFxFrame(fxIdx);
        DrawSpriteFrame(assets->texMinotaurFx, fx, (Vector2){ screenFoot.x, screenFoot.y + 40.0f }, 1.1f, false, WHITE);
    }

    if (!e->alive && e->deathTimer < 0.72f) {
        int dfx = (int)((e->deathTimer / 0.72f) * 7.0f);
        if (dfx < 0) dfx = 0;
        if (dfx > 7) dfx = 7;
        Rectangle fx = GetDeathFxFrame(dfx);
        DrawSpriteFrame(assets->texDeathFx, fx, screenFoot, 0.55f, false, WHITE);
    }

    if (e->alive) {
        float visH = (e->type == ENEMY_GUARD) ? (152.0f * scale) : (src.height * scale);
        float topY = screenFoot.y - visH - 22.0f;
        /* HP bar */
        float barW = (e->type == ENEMY_MINOTAUR) ? 110.0f : 64.0f;
        float frac = (float)e->hp / (float)e->maxHp;
        DrawRectangle((int)(screenFoot.x - barW * 0.5f) - 2, (int)topY - 2, (int)barW + 4, 12, BLACK);
        DrawRectangle((int)(screenFoot.x - barW * 0.5f), (int)topY, (int)(barW * frac), 8,
                      (e->type == ENEMY_MINOTAUR) ? PURPLE : RED);

        if (e->isMissionObjective) {
            char tag[32];
            if (e->type == ENEMY_MINOTAUR) {
                snprintf(tag, sizeof(tag), "%c:%d BOSS", e->bstLabel, e->bstValue);
            } else {
                snprintf(tag, sizeof(tag), "%c:%d", e->bstLabel, e->bstValue);
            }
            int tw = MeasureText(tag, 22);
            DrawRectangle((int)(screenFoot.x - tw * 0.5f - 8), (int)topY - 32, tw + 16, 26, (Color){ 15, 15, 25, 210 });
            DrawText(tag, (int)(screenFoot.x - tw * 0.5f), (int)topY - 30, 22, isNextTarget ? GOLD : LIGHTGRAY);
        }
    }
}

void DrawProjectilesWorld(const MagicProjectile *projs, int maxProjs) {
    for (int i = 0; i < maxProjs; i++) {
        if (!projs[i].active) continue;
        Vector2 sc = { projs[i].pos.x * WORLD_SCALE, projs[i].pos.y * WORLD_SCALE };
        DrawCircleV(sc, 14.0f, (Color){ 240, 80, 220, 140 });
        DrawCircleV(sc, 8.0f, (Color){ 255, 210, 255, 255 });
    }
}
