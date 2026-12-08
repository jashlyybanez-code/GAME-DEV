#include "save.h"
#include <stdio.h>
#include <string.h>

#define SAVE_MAGIC   0x47545331u /* "GTS1" */
#define SAVE_VERSION 1u
#define MAX_VALID_COINS 999999
#define MAX_VALID_POTIONS 5

static unsigned int ComputeSaveChecksum(const PersistentSaveData *s) {
    unsigned int h = 2166136261u;
    h = (h ^ s->magic) * 16777619u;
    h = (h ^ s->version) * 16777619u;
    h = (h ^ (unsigned int)s->coins) * 16777619u;
    h = (h ^ (unsigned int)s->potions) * 16777619u;
    h = (h ^ (unsigned int)s->selectedOutfit) * 16777619u;
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        h = (h ^ (unsigned int)(s->ownedOutfits[i] ? (i + 11) : 3)) * 16777619u;
    }
    return h;
}

static bool ValidateSaveData(const PersistentSaveData *s) {
    if (s->magic != SAVE_MAGIC || s->version != SAVE_VERSION) return false;
    if (s->coins < 0 || s->coins > MAX_VALID_COINS) return false;
    if (s->potions < 0 || s->potions > MAX_VALID_POTIONS) return false;
    if (s->selectedOutfit < 0 || s->selectedOutfit >= OUTFIT_COUNT) return false;
    if (!s->ownedOutfits[0]) return false;
    if (!s->ownedOutfits[s->selectedOutfit]) return false;
    if (ComputeSaveChecksum(s) != s->checksum) return false;
    return true;
}

void ExtractSaveFromPlayer(const Player *p, PersistentSaveData *outSave) {
    memset(outSave, 0, sizeof(*outSave));
    outSave->magic = SAVE_MAGIC;
    outSave->version = SAVE_VERSION;
    outSave->coins = (p->coins < 0) ? 0 : ((p->coins > MAX_VALID_COINS) ? MAX_VALID_COINS : p->coins);
    outSave->potions = (p->potions < 0) ? 0 : ((p->potions > MAX_VALID_POTIONS) ? MAX_VALID_POTIONS : p->potions);
    outSave->selectedOutfit = (p->selectedOutfit >= 0 && p->selectedOutfit < OUTFIT_COUNT &&
                               p->ownedOutfits[p->selectedOutfit])
                                  ? p->selectedOutfit
                                  : 0;
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        outSave->ownedOutfits[i] = p->ownedOutfits[i];
    }
    outSave->ownedOutfits[0] = true;
    outSave->checksum = ComputeSaveChecksum(outSave);
}

void ApplySaveToPlayer(const PersistentSaveData *save, Player *p) {
    p->coins = save->coins;
    p->potions = save->potions;
    p->selectedOutfit = save->selectedOutfit;
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        p->ownedOutfits[i] = save->ownedOutfits[i];
    }
    p->ownedOutfits[0] = true;
}

bool SaveGameProgress(const Player *p, const char *path) {
    if (!p || !path) return false;
    PersistentSaveData data;
    ExtractSaveFromPlayer(p, &data);

    char tmpPath[512];
    snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);

    FILE *f = fopen(tmpPath, "w");
    if (!f) return false;
    int written = fprintf(f,
        "MAGIC=%u\nVERSION=%u\nCOINS=%d\nPOTIONS=%d\nOUTFIT=%d\nOWNED=%d,%d,%d,%d\nCHECKSUM=%u\n",
        data.magic, data.version, data.coins, data.potions, data.selectedOutfit,
        data.ownedOutfits[0] ? 1 : 0, data.ownedOutfits[1] ? 1 : 0,
        data.ownedOutfits[2] ? 1 : 0, data.ownedOutfits[3] ? 1 : 0,
        data.checksum);
    if (fclose(f) != 0 || written <= 0) {
        remove(tmpPath);
        return false;
    }

    remove(path);
    if (rename(tmpPath, path) != 0) {
        remove(tmpPath);
        return false;
    }
    return true;
}

bool LoadGameProgress(Player *p, const char *path) {
    if (!p || !path) return false;
    FILE *f = fopen(path, "r");
    if (!f) {
        return false;
    }

    PersistentSaveData data;
    memset(&data, 0, sizeof(data));
    int own[OUTFIT_COUNT] = { 0 };
    int matched = fscanf(f,
        "MAGIC=%u\nVERSION=%u\nCOINS=%d\nPOTIONS=%d\nOUTFIT=%d\nOWNED=%d,%d,%d,%d\nCHECKSUM=%u\n",
        &data.magic, &data.version, &data.coins, &data.potions, &data.selectedOutfit,
        &own[0], &own[1], &own[2], &own[3], &data.checksum);
    fclose(f);

    if (matched != 10) {
        return false;
    }
    for (int i = 0; i < OUTFIT_COUNT; i++) {
        data.ownedOutfits[i] = (own[i] != 0);
    }

    if (!ValidateSaveData(&data)) {
        return false;
    }

    ApplySaveToPlayer(&data, p);
    return true;
}
