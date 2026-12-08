#include "player.h"
#include <math.h>
#include <string.h>

void InitPlayerPersistent(Player *p) {
    memset(p, 0, sizeof(*p));
    p->maxHearts = MAX_HEARTS;
    p->hearts = MAX_HEARTS;
    p->maxHp = PLAYER_MAX_HP;
    p->hp = PLAYER_MAX_HP;
    p->coins = 0;
    p->potions = 0;
    p->selectedOutfit = 0;
    p->ownedOutfits[0] = true;
    p->radius = 8.5f;
    p->moveSpeed = 95.0f;
}

void ResetPlayerForStage(Player *p, Vector2 spawnPos, bool restoreFullHealth) {
    p->pos = spawnPos;
    p->radius = 8.5f;
    p->moveSpeed = 95.0f;
    p->facingRight = true;
    p->animState = ANIM_IDLE;
    p->animTimer = 0.0f;
    p->animFrame = 0;
    p->invulnTimer = 0.0f;
    p->hurtFlashTimer = 0.0f;
    p->attackTimer = 0.0f;
    p->attackCooldown = 0.0f;
    p->attackHitChecked = false;
    p->stepTimer = 0.0f;
    p->isDead = false;
    p->deathTimer = 0.0f;
    p->maxHearts = MAX_HEARTS;
    p->maxHp = PLAYER_MAX_HP;
    if (restoreFullHealth || p->hp <= 0) {
        p->hp = p->maxHp;
    }
    p->hearts = (p->hp + HP_PER_HEART - 1) / HP_PER_HEART;
}

Color GetPlayerOutfitTint(const Player *p) {
    static const Color tints[OUTFIT_COUNT] = {
        { 255, 255, 255, 255 }, /* Royal Azure (default) */
        { 255, 155, 155, 255 }, /* Crimson Paladin */
        { 255, 232, 125, 255 }, /* Golden Champion */
        { 165, 175, 235, 255 }  /* Shadow Warden */
    };
    int idx = (p->selectedOutfit >= 0 && p->selectedOutfit < OUTFIT_COUNT) ? p->selectedOutfit : 0;
    return tints[idx];
}

void TriggerPlayerAttack(Player *p, AudioSystem *audio) {
    if (p->isDead || p->attackTimer > 0.0f || p->attackCooldown > 0.0f) {
        return;
    }
    p->attackTimer = 0.40f;
    p->attackCooldown = 0.45f;
    p->attackHitChecked = false;
    p->animState = ANIM_ATTACK;
    p->animFrame = 0;
    p->animTimer = 0.0f;
    PlayGameSfx(audio, SFX_SWORD);
}

bool DamagePlayer(Player *p, int amount, AudioSystem *audio) {
    if (p->isDead || p->invulnTimer > 0.0f || amount <= 0) {
        return false;
    }
    p->hp -= amount;
    if (p->hp < 0) p->hp = 0;
    p->hearts = (p->hp + HP_PER_HEART - 1) / HP_PER_HEART;
    p->invulnTimer = PLAYER_HIT_INVULN_SEC;
    p->hurtFlashTimer = 0.30f;

    if (p->hp == 0) {
        p->isDead = true;
        p->deathTimer = 0.0f;
        p->animState = ANIM_DEATH;
        p->animFrame = 0;
        p->animTimer = 0.0f;
        PlayGameSfx(audio, SFX_DEATH);
    } else {
        PlayGameSfx(audio, SFX_PLAYER_HIT);
    }
    return true;
}

void UpdatePlayer(Player *p, const WorldMap *world, AudioSystem *audio, float dt, bool allowControl) {
    if (p->invulnTimer > 0.0f) p->invulnTimer -= dt;
    if (p->hurtFlashTimer > 0.0f) p->hurtFlashTimer -= dt;
    if (p->attackCooldown > 0.0f) p->attackCooldown -= dt;

    if (p->isDead) {
        p->deathTimer += dt;
        p->animState = ANIM_DEATH;
        p->animTimer += dt;
        if (p->animTimer >= 0.11f && p->animFrame < 6) {
            p->animTimer = 0.0f;
            p->animFrame++;
        }
        return;
    }

    if (p->attackTimer > 0.0f) {
        p->attackTimer -= dt;
        p->animState = ANIM_ATTACK;
        p->animTimer += dt;
        if (p->animTimer >= 0.05f) {
            p->animTimer = 0.0f;
            if (p->animFrame < 7) p->animFrame++;
        }
        if (p->attackTimer <= 0.0f) {
            p->attackTimer = 0.0f;
            p->animState = ANIM_IDLE;
            p->animFrame = 0;
            p->animTimer = 0.0f;
        }
    }

    Vector2 move = { 0.0f, 0.0f };
    if (allowControl) {
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    move.y -= 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  move.y += 1.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  move.x -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1.0f;

        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_J)) {
            TriggerPlayerAttack(p, audio);
        }

        /* Healing potion hotkey (+2 full hearts = +4 HP) */
        if (IsKeyPressed(KEY_H) && p->potions > 0 && p->hp < p->maxHp) {
            p->potions--;
            p->hp += 2 * HP_PER_HEART;
            if (p->hp > p->maxHp) p->hp = p->maxHp;
            p->hearts = (p->hp + HP_PER_HEART - 1) / HP_PER_HEART;
            PlayGameSfx(audio, SFX_PICKUP_OK);
        }
    }

    float len = sqrtf(move.x * move.x + move.y * move.y);
    if (len > 0.001f) {
        /* Normalize so diagonal movement is never faster than cardinal movement */
        move.x /= len;
        move.y /= len;
        if (move.x < -0.05f) p->facingRight = false;
        else if (move.x > 0.05f) p->facingRight = true;

        float spd = (p->attackTimer > 0.0f) ? (p->moveSpeed * 0.45f) : p->moveSpeed;
        Vector2 delta = { move.x * spd * dt, move.y * spd * dt };
        ResolveMovement(world, &p->pos, delta, p->radius);

        p->stepTimer += dt;
        if (p->stepTimer >= 0.28f) {
            p->stepTimer = 0.0f;
            PlayGameSfx(audio, SFX_STEP);
        }

        if (p->attackTimer <= 0.0f) {
            if (p->animState != ANIM_WALK) {
                p->animState = ANIM_WALK;
                p->animFrame = 0;
                p->animTimer = 0.0f;
            }
            p->animTimer += dt;
            if (p->animTimer >= 0.09f) {
                p->animTimer = 0.0f;
                p->animFrame = (p->animFrame + 1) % 8;
            }
        }
    } else if (p->attackTimer <= 0.0f) {
        if (p->animState != ANIM_IDLE) {
            p->animState = ANIM_IDLE;
            p->animFrame = 0;
            p->animTimer = 0.0f;
        }
        p->animTimer += dt;
        if (p->animTimer >= 0.14f) {
            p->animTimer = 0.0f;
            p->animFrame = (p->animFrame + 1) % 6;
        }
    }
}

void DrawPlayerWorld(const Player *p, const GameAssets *assets) {
    int count = 1;
    Rectangle src = GetKnightFrame(p->animState, p->animFrame, &count);

    Color tint = GetPlayerOutfitTint(p);
    if (p->hurtFlashTimer > 0.0f) {
        tint = (Color){ 255, 90, 90, 255 };
    } else if (p->invulnTimer > 0.0f && ((int)(p->invulnTimer * 16.0f) % 2 == 0)) {
        tint.a = 150;
    }

    Vector2 screenFoot = { p->pos.x * WORLD_SCALE, p->pos.y * WORLD_SCALE };
    DrawSpriteFrame(assets->texKnight, src, screenFoot, 0.72f, !p->facingRight, tint);

    if (p->attackTimer > 0.0f) {
        float progress = 1.0f - (p->attackTimer / 0.40f);
        int fxIdx = (int)(progress * 7.0f);
        if (fxIdx < 0) fxIdx = 0;
        if (fxIdx > 7) fxIdx = 7;
        Rectangle fxSrc = GetWeaponFxFrame(fxIdx);
        float offsetX = p->facingRight ? 54.0f : -54.0f;
        Vector2 fxFoot = { screenFoot.x + offsetX, screenFoot.y + 18.0f };
        DrawSpriteFrame(assets->texWeaponFx, fxSrc, fxFoot, 0.56f, !p->facingRight, WHITE);
    }
}
