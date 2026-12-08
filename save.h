#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>
#include "player.h"

#define SAVE_FILE_DEFAULT "guess_traverse_save.dat"

typedef struct PersistentSaveData {
    unsigned int magic;
    unsigned int version;
    int coins;
    int potions;
    int selectedOutfit;
    bool ownedOutfits[OUTFIT_COUNT];
    unsigned int checksum;
} PersistentSaveData;

/* Populates save struct from player's permanent progression fields */
void ExtractSaveFromPlayer(const Player *p, PersistentSaveData *outSave);

/* Applies validated save data onto player without touching temporary stage HP */
void ApplySaveToPlayer(const PersistentSaveData *save, Player *p);

/* Saves player's coins, skins, and potions atomically to local file */
bool SaveGameProgress(const Player *p, const char *path);

/* Loads and validates local save file; safely falls back to defaults if missing/corrupted */
bool LoadGameProgress(Player *p, const char *path);

#endif /* SAVE_H */
