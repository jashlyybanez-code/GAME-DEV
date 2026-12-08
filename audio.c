#include "audio.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SAMPLE_RATE 44100

typedef struct SynthNote {
    float freqStart;
    float freqEnd;
    float duration;
    int waveType; /* 0=sine, 1=square, 2=triangle, 3=noise */
    float volume;
} SynthNote;

/* Generates a 16-bit mono PCM Wave from a short sequence of notes */
static Sound BuildSynthSound(const SynthNote *notes, int noteCount) {
    int totalFrames = 0;
    for (int i = 0; i < noteCount; i++) {
        totalFrames += (int)(notes[i].duration * SAMPLE_RATE);
    }
    if (totalFrames < 64) {
        totalFrames = 64;
    }

    short *samples = (short *)calloc((size_t)totalFrames, sizeof(short));
    if (!samples) {
        Sound empty = { 0 };
        return empty;
    }

    int cursor = 0;
    float phase = 0.0f;
    unsigned int noiseSeed = 0x12345678u;

    for (int n = 0; n < noteCount; n++) {
        int frames = (int)(notes[n].duration * SAMPLE_RATE);
        for (int i = 0; i < frames && cursor < totalFrames; i++, cursor++) {
            float t = (frames > 1) ? (float)i / (float)(frames - 1) : 0.0f;
            float freq = notes[n].freqStart + (notes[n].freqEnd - notes[n].freqStart) * t;
            phase += (2.0f * (float)M_PI * freq) / SAMPLE_RATE;
            if (phase > 2.0f * (float)M_PI) {
                phase -= 2.0f * (float)M_PI;
            }

            float raw = 0.0f;
            if (notes[n].waveType == 0) {
                raw = sinf(phase);
            } else if (notes[n].waveType == 1) {
                raw = (sinf(phase) >= 0.0f) ? 0.7f : -0.7f;
            } else if (notes[n].waveType == 2) {
                raw = (2.0f / (float)M_PI) * asinf(sinf(phase));
            } else {
                noiseSeed = noiseSeed * 1664525u + 1013904223u;
                raw = ((float)((noiseSeed >> 16) & 0xFFFF) / 32768.0f) - 1.0f;
            }

            /* Gentle attack and exponential decay envelope */
            float attack = (t < 0.08f) ? (t / 0.08f) : 1.0f;
            float decay = 1.0f - t;
            float env = attack * (decay * 0.85f + 0.15f);
            float val = raw * env * notes[n].volume * 26000.0f;

            if (val > 32000.0f) val = 32000.0f;
            if (val < -32000.0f) val = -32000.0f;
            samples[cursor] = (short)val;
        }
    }

    Wave w = {
        .frameCount = (unsigned int)totalFrames,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

/* Generates a pleasant looping 8-second fantasy chiptune melody loop */
static Sound BuildSynthLoopMusic(bool dungeonTheme) {
    /* 16-beat pattern at 0.45s per beat (~7.2s seamless loop) */
    static const float menuNotes[16] = {
        261.63f, 329.63f, 392.00f, 523.25f,
        440.00f, 392.00f, 329.63f, 293.66f,
        261.63f, 293.66f, 329.63f, 392.00f,
        349.23f, 329.63f, 293.66f, 261.63f
    };
    static const float dungeonNotes[16] = {
        196.00f, 233.08f, 261.63f, 233.08f,
        196.00f, 174.61f, 196.00f, 220.00f,
        233.08f, 261.63f, 293.66f, 261.63f,
        233.08f, 220.00f, 196.00f, 164.81f
    };

    const float *melody = dungeonTheme ? dungeonNotes : menuNotes;
    float beatDur = 0.45f;
    int beatFrames = (int)(beatDur * SAMPLE_RATE);
    int totalFrames = beatFrames * 16;

    short *samples = (short *)calloc((size_t)totalFrames, sizeof(short));
    if (!samples) {
        Sound empty = { 0 };
        return empty;
    }

    float phaseLead = 0.0f;
    float phaseBass = 0.0f;
    for (int b = 0; b < 16; b++) {
        float freqLead = melody[b];
        float freqBass = melody[(b / 2) * 2] * 0.5f;
        for (int i = 0; i < beatFrames; i++) {
            int idx = b * beatFrames + i;
            float t = (float)i / (float)beatFrames;
            phaseLead += (2.0f * (float)M_PI * freqLead) / SAMPLE_RATE;
            phaseBass += (2.0f * (float)M_PI * freqBass) / SAMPLE_RATE;
            if (phaseLead > 2.0f * (float)M_PI) phaseLead -= 2.0f * (float)M_PI;
            if (phaseBass > 2.0f * (float)M_PI) phaseBass -= 2.0f * (float)M_PI;

            float env = sinf((float)M_PI * t);
            float lead = (2.0f / (float)M_PI) * asinf(sinf(phaseLead)) * 0.30f;
            float bass = sinf(phaseBass) * 0.25f;
            float mix = (lead * (0.4f + 0.6f * env) + bass) * 16000.0f;
            if (mix > 30000.0f) mix = 30000.0f;
            if (mix < -30000.0f) mix = -30000.0f;
            samples[idx] = (short)mix;
        }
    }

    Wave w = {
        .frameCount = (unsigned int)totalFrames,
        .sampleRate = SAMPLE_RATE,
        .sampleSize = 16,
        .channels = 1,
        .data = samples
    };
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

static void LoadOptionalOrSynthSfx(AudioSystem *audio, SfxId id, const char *path, const SynthNote *notes, int count) {
    if (FileExists(path)) {
        audio->sfx[id] = LoadSound(path);
        audio->sfxLoaded[id] = (audio->sfx[id].frameCount > 0);
    }
    if (!audio->sfxLoaded[id]) {
        audio->sfx[id] = BuildSynthSound(notes, count);
        audio->sfxLoaded[id] = (audio->sfx[id].frameCount > 0);
    }
}

void InitAudioSystem(AudioSystem *audio) {
    memset(audio, 0, sizeof(*audio));
    audio->musicEnabled = true;
    audio->sfxEnabled = true;
    audio->musicVolume = 0.45f;
    audio->sfxVolume = 0.70f;
    audio->activeTrack = BGM_NONE;

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        audio->deviceReady = false;
        return;
    }
    audio->deviceReady = true;

    const SynthNote nClick[]   = {{ 780.0f, 980.0f, 0.055f, 2, 0.45f }};
    const SynthNote nStep[]    = {{ 140.0f,  90.0f, 0.045f, 3, 0.18f }};
    const SynthNote nOk[]      = {{ 523.25f, 523.25f, 0.07f, 2, 0.45f }, { 659.25f, 783.99f, 0.14f, 2, 0.55f }};
    const SynthNote nBad[]     = {{ 220.0f, 180.0f, 0.10f, 1, 0.40f }, { 150.0f, 110.0f, 0.18f, 1, 0.40f }};
    const SynthNote nCoin[]    = {{ 987.77f, 987.77f, 0.06f, 0, 0.50f }, { 1318.5f, 1318.5f, 0.16f, 0, 0.50f }};
    const SynthNote nHint[]    = {{ 587.33f, 880.00f, 0.18f, 0, 0.50f }};
    const SynthNote nSword[]   = {{ 480.0f, 140.0f, 0.09f, 3, 0.55f }};
    const SynthNote nEnHit[]   = {{ 260.0f, 120.0f, 0.10f, 1, 0.50f }};
    const SynthNote nPlHit[]   = {{ 190.0f,  85.0f, 0.18f, 1, 0.65f }};
    const SynthNote nDoor[]    = {{ 130.0f, 220.0f, 0.25f, 2, 0.55f }};
    const SynthNote nDefeat[]  = {{ 392.0f, 392.0f, 0.08f, 1, 0.45f }, { 523.25f, 659.25f, 0.20f, 1, 0.55f }};
    const SynthNote nVictory[] = {
        { 523.25f, 523.25f, 0.12f, 2, 0.50f },
        { 659.25f, 659.25f, 0.12f, 2, 0.50f },
        { 783.99f, 783.99f, 0.12f, 2, 0.55f },
        { 1046.5f, 1046.5f, 0.35f, 2, 0.65f }
    };
    const SynthNote nDeath[]   = {
        { 330.0f, 260.0f, 0.16f, 1, 0.55f },
        { 240.0f, 170.0f, 0.18f, 1, 0.55f },
        { 160.0f,  75.0f, 0.34f, 1, 0.60f }
    };

    LoadOptionalOrSynthSfx(audio, SFX_CLICK,           "assets/audio/click.wav",           nClick,   1);
    LoadOptionalOrSynthSfx(audio, SFX_STEP,            "assets/audio/step.wav",            nStep,    1);
    LoadOptionalOrSynthSfx(audio, SFX_PICKUP_OK,       "assets/audio/pickup_ok.wav",       nOk,      2);
    LoadOptionalOrSynthSfx(audio, SFX_PICKUP_BAD,      "assets/audio/pickup_bad.wav",      nBad,     2);
    LoadOptionalOrSynthSfx(audio, SFX_COIN,            "assets/audio/coin.wav",            nCoin,    2);
    LoadOptionalOrSynthSfx(audio, SFX_HINT,            "assets/audio/hint.wav",            nHint,    1);
    LoadOptionalOrSynthSfx(audio, SFX_SWORD,           "assets/audio/sword.wav",           nSword,   1);
    LoadOptionalOrSynthSfx(audio, SFX_ENEMY_HIT,       "assets/audio/enemy_hit.wav",       nEnHit,   1);
    LoadOptionalOrSynthSfx(audio, SFX_PLAYER_HIT,      "assets/audio/player_hit.wav",      nPlHit,   1);
    LoadOptionalOrSynthSfx(audio, SFX_DOOR_OPEN,       "assets/audio/door_open.wav",       nDoor,    1);
    LoadOptionalOrSynthSfx(audio, SFX_GUARDIAN_DEFEAT, "assets/audio/guardian_defeat.wav", nDefeat,  2);
    LoadOptionalOrSynthSfx(audio, SFX_VICTORY,         "assets/audio/victory.wav",         nVictory, 4);
    LoadOptionalOrSynthSfx(audio, SFX_DEATH,           "assets/audio/death.wav",           nDeath,   3);

    if (FileExists("assets/audio/bgm.ogg")) {
        audio->extMusic = LoadMusicStream("assets/audio/bgm.ogg");
        audio->extMusicLoaded = (audio->extMusic.frameCount > 0);
    } else if (FileExists("assets/audio/bgm.mp3")) {
        audio->extMusic = LoadMusicStream("assets/audio/bgm.mp3");
        audio->extMusicLoaded = (audio->extMusic.frameCount > 0);
    } else if (FileExists("assets/audio/bgm.wav")) {
        audio->extMusic = LoadMusicStream("assets/audio/bgm.wav");
        audio->extMusicLoaded = (audio->extMusic.frameCount > 0);
    }

    audio->bgmMenu = BuildSynthLoopMusic(false);
    audio->bgmMenuLoaded = (audio->bgmMenu.frameCount > 0);
    audio->bgmDungeon = BuildSynthLoopMusic(true);
    audio->bgmDungeonLoaded = (audio->bgmDungeon.frameCount > 0);

    ApplyAudioVolumes(audio);
}

void ApplyAudioVolumes(AudioSystem *audio) {
    if (!audio->deviceReady) return;

    float sVol = audio->sfxEnabled ? audio->sfxVolume : 0.0f;
    for (int i = 0; i < SFX_COUNT; i++) {
        if (audio->sfxLoaded[i]) {
            SetSoundVolume(audio->sfx[i], sVol);
        }
    }

    float mVol = audio->musicEnabled ? audio->musicVolume : 0.0f;
    if (audio->bgmMenuLoaded) SetSoundVolume(audio->bgmMenu, mVol);
    if (audio->bgmDungeonLoaded) SetSoundVolume(audio->bgmDungeon, mVol);
    if (audio->extMusicLoaded) SetMusicVolume(audio->extMusic, mVol);
}

void UpdateAudioSystem(AudioSystem *audio, BgmTrack desiredTrack) {
    if (!audio->deviceReady) return;

    if (audio->extMusicLoaded) {
        UpdateMusicStream(audio->extMusic);
        if (audio->musicEnabled && desiredTrack != BGM_NONE) {
            if (!IsMusicStreamPlaying(audio->extMusic)) {
                PlayMusicStream(audio->extMusic);
            }
        } else {
            if (IsMusicStreamPlaying(audio->extMusic)) {
                PauseMusicStream(audio->extMusic);
            }
        }
        return;
    }

    if (desiredTrack != audio->activeTrack || !audio->musicEnabled) {
        if (audio->bgmMenuLoaded && IsSoundPlaying(audio->bgmMenu)) StopSound(audio->bgmMenu);
        if (audio->bgmDungeonLoaded && IsSoundPlaying(audio->bgmDungeon)) StopSound(audio->bgmDungeon);
        audio->activeTrack = desiredTrack;
    }

    if (!audio->musicEnabled || desiredTrack == BGM_NONE) {
        return;
    }

    if (desiredTrack == BGM_MENU_PEACEFUL || desiredTrack == BGM_VICTORY_FANFARE) {
        if (audio->bgmMenuLoaded && !IsSoundPlaying(audio->bgmMenu)) {
            PlaySound(audio->bgmMenu);
        }
    } else if (desiredTrack == BGM_DUNGEON_TENSE) {
        if (audio->bgmDungeonLoaded && !IsSoundPlaying(audio->bgmDungeon)) {
            PlaySound(audio->bgmDungeon);
        }
    }
}

void PlayGameSfx(AudioSystem *audio, SfxId id) {
    if (!audio || !audio->deviceReady || !audio->sfxEnabled) return;
    if (id < 0 || id >= SFX_COUNT || !audio->sfxLoaded[id]) return;
    SetSoundVolume(audio->sfx[id], audio->sfxVolume);
    PlaySound(audio->sfx[id]);
}

void UnloadAudioSystem(AudioSystem *audio) {
    if (!audio->deviceReady) return;

    for (int i = 0; i < SFX_COUNT; i++) {
        if (audio->sfxLoaded[i]) {
            UnloadSound(audio->sfx[i]);
            audio->sfxLoaded[i] = false;
        }
    }
    if (audio->bgmMenuLoaded) {
        UnloadSound(audio->bgmMenu);
        audio->bgmMenuLoaded = false;
    }
    if (audio->bgmDungeonLoaded) {
        UnloadSound(audio->bgmDungeon);
        audio->bgmDungeonLoaded = false;
    }
    if (audio->extMusicLoaded) {
        UnloadMusicStream(audio->extMusic);
        audio->extMusicLoaded = false;
    }

    CloseAudioDevice();
    audio->deviceReady = false;
}
