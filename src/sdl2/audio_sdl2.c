/* audio.h on SDL2_mixer: one channel per original MediaPlayer, the tune as
 * the mixer's music. */
#include "../audio.h"
#include "../audio_names.h"

#include <SDL.h>
#include <SDL_mixer.h>

#include <stdio.h>
#include <stdlib.h>

/* MediaPlayer1..4 and 6. */
enum { CHANNEL_WAV6 = 4, CHANNEL_COUNT };

struct Audio {
    Mix_Chunk *sounds[11];              /* by op 0x01 index */
    Mix_Music *bgm;                     /* MediaPlayer5 */
    char dir[1024];
};

Audio *audio_init(const char *data_dir)
{
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        return NULL;
    /* Vorbis may be a plugin; without it the tunes fail to load and the
     * sounds still play. */
    Mix_Init(MIX_INIT_OGG);
    if (Mix_OpenAudioDevice(44100, AUDIO_S16SYS, 2, 1024, NULL,
                            SDL_AUDIO_ALLOW_FREQUENCY_CHANGE) != 0) {
        Mix_Quit();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return NULL;
    }
    Audio *a = calloc(1, sizeof(*a));
    if (!a) {
        Mix_CloseAudio();
        Mix_Quit();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return NULL;
    }
    snprintf(a->dir, sizeof(a->dir), "%s/audio", data_dir);
    Mix_AllocateChannels(CHANNEL_COUNT);
    int loaded = 0;
    for (int i = 1; i <= 10; i++) {
        const char *name = audio_sound_name(i);
        if (!name)
            continue;
        char path[1200];
        snprintf(path, sizeof(path), "%s/%s", a->dir, name);
        a->sounds[i] = Mix_LoadWAV(path);
        if (a->sounds[i])
            loaded++;
    }
    if (loaded == 0)
        SDL_Log("audio: no sounds in %s (run tools/convert_assets.py)",
                a->dir);
    return a;
}

void audio_shutdown(Audio *a)
{
    if (!a)
        return;
    audio_stop_bgm(a);
    Mix_HaltChannel(-1);
    for (int i = 0; i < 11; i++)
        Mix_FreeChunk(a->sounds[i]);
    Mix_FreeMusic(a->bgm);
    free(a);
    Mix_CloseAudio();
    Mix_Quit();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void audio_play_sound(Audio *a, int index)
{
    if (!a || index < 1 || index > 10 || !a->sounds[index])
        return;
    /* Stops what the channel still plays. */
    Mix_PlayChannel(index <= 4 ? index - 1 : CHANNEL_WAV6, a->sounds[index],
                    0);
}

void audio_stop_bgm(Audio *a)
{
    if (a)
        Mix_HaltMusic();
}

void audio_play_bgm(Audio *a, int id)
{
    const char *name = audio_bgm_name(id);
    if (!a || !name)
        return;
    /* From its start, also when it is the same tune (audio.c). */
    Mix_HaltMusic();
    Mix_FreeMusic(a->bgm);
    char path[1200];
    snprintf(path, sizeof(path), "%s/%s.ogg", a->dir, name);
    a->bgm = Mix_LoadMUS(path);
    if (a->bgm)
        Mix_PlayMusic(a->bgm, -1);
}
