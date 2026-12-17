#ifndef TSW_AUDIO_NAMES_H
#define TSW_AUDIO_NAMES_H

/* The WAV file op 0x01 plays for `index` (audio.h), or NULL.  With
 * audio_bgm_name, what audio.c and sdl2/audio_sdl2.c share. */
const char *audio_sound_name(int index);

#endif
