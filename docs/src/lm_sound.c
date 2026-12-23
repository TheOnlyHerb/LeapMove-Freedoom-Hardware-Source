#include "doomtype.h"
#include "i_sound.h"

int use_libsamplerate = 0;
float libsamplerate_scale = 1.0f;

static snddevice_t lm_sound_devices[] = { SNDDEVICE_SB };

static boolean LM_SoundInit(boolean prefix) { (void)prefix; return false; }
static void LM_SoundShutdown(void) {}
static int LM_GetSfxLumpNum(sfxinfo_t *s) { return s ? s->lumpnum : -1; }
static void LM_SoundUpdate(void) {}
static void LM_UpdateSoundParams(int c, int v, int s)
{ (void)c; (void)v; (void)s; }
static int LM_StartSound(sfxinfo_t *s, int c, int v, int p)
{ (void)s; (void)c; (void)v; (void)p; return -1; }
static void LM_StopSound(int c) { (void)c; }
static boolean LM_SoundIsPlaying(int c) { (void)c; return false; }
static void LM_CacheSounds(sfxinfo_t *s, int n) { (void)s; (void)n; }

sound_module_t DG_sound_module = {
    lm_sound_devices,
    sizeof(lm_sound_devices) / sizeof(lm_sound_devices[0]),
    LM_SoundInit,
    LM_SoundShutdown,
    LM_GetSfxLumpNum,
    LM_SoundUpdate,
    LM_UpdateSoundParams,
    LM_StartSound,
    LM_StopSound,
    LM_SoundIsPlaying,
    LM_CacheSounds
};

static boolean LM_MusicInit(void) { return false; }
static void LM_MusicShutdown(void) {}
static void LM_SetMusicVolume(int v) { (void)v; }
static void LM_PauseMusic(void) {}
static void LM_ResumeMusic(void) {}
static void *LM_RegisterSong(void *d, int n) { (void)d; (void)n; return 0; }
static void LM_UnRegisterSong(void *h) { (void)h; }
static void LM_PlaySong(void *h, boolean l) { (void)h; (void)l; }
static void LM_StopSong(void) {}
static boolean LM_MusicIsPlaying(void) { return false; }
static void LM_MusicPoll(void) {}

music_module_t DG_music_module = {
    lm_sound_devices,
    sizeof(lm_sound_devices) / sizeof(lm_sound_devices[0]),
    LM_MusicInit,
    LM_MusicShutdown,
    LM_SetMusicVolume,
    LM_PauseMusic,
    LM_ResumeMusic,
    LM_RegisterSong,
    LM_UnRegisterSong,
    LM_PlaySong,
    LM_StopSong,
    LM_MusicIsPlaying,
    LM_MusicPoll
};
