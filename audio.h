#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>
#include "raylib.h"

/* Sound effects covering every gameplay and UI interaction */
typedef enum SfxId {
    SFX_CLICK = 0,
    SFX_STEP,
    SFX_PICKUP_OK,
    SFX_PICKUP_BAD,
    SFX_COIN,
    SFX_HINT,
    SFX_SWORD,
    SFX_ENEMY_HIT,
    SFX_PLAYER_HIT,
    SFX_DOOR_OPEN,
    SFX_GUARDIAN_DEFEAT,
    SFX_VICTORY,
    SFX_DEATH,
    SFX_COUNT
} SfxId;

/* Background music track selection */
typedef enum BgmTrack {
    BGM_NONE = 0,
    BGM_MENU_PEACEFUL,
    BGM_DUNGEON_TENSE,
    BGM_VICTORY_FANFARE
} BgmTrack;

typedef struct AudioSystem {
    bool deviceReady;
    bool musicEnabled;
    bool sfxEnabled;
    float musicVolume;
    float sfxVolume;

    Sound sfx[SFX_COUNT];
    bool sfxLoaded[SFX_COUNT];

    Sound bgmMenu;
    Sound bgmDungeon;
    bool bgmMenuLoaded;
    bool bgmDungeonLoaded;

    Music extMusic;
    bool extMusicLoaded;

    BgmTrack activeTrack;
} AudioSystem;

/* Initializes audio device, loads assets/audio files if present, or synthesizes PCM waves */
void InitAudioSystem(AudioSystem *audio);

/* Updates looping background music and applies volume/mute settings */
void UpdateAudioSystem(AudioSystem *audio, BgmTrack desiredTrack);

/* Plays a sound effect if audio device is ready and SFX are enabled */
void PlayGameSfx(AudioSystem *audio, SfxId id);

/* Updates volumes immediately after slider/toggle changes */
void ApplyAudioVolumes(AudioSystem *audio);

/* Unloads all sound/music resources and closes audio device */
void UnloadAudioSystem(AudioSystem *audio);

#endif /* AUDIO_H */
