#ifndef TSW_BACKEND_TTF_H
#define TSW_BACKEND_TTF_H

/* SDL_ttf (see backend.h). */

#include "backend.h"

#ifdef TSW_SDL2
#include "sdl2/compat_ttf.h"
#else
#include <SDL3_ttf/SDL_ttf.h>

/* Face number `face` of a font file or collection. */
static inline TTF_Font *open_face(const char *path, int face, float size)
{
    SDL_PropertiesID props = SDL_CreateProperties();
    if (!props)
        return NULL;
    SDL_SetStringProperty(props, TTF_PROP_FONT_CREATE_FILENAME_STRING, path);
    SDL_SetFloatProperty(props, TTF_PROP_FONT_CREATE_SIZE_FLOAT, size);
    SDL_SetNumberProperty(props, TTF_PROP_FONT_CREATE_FACE_NUMBER, face);
    TTF_Font *font = TTF_OpenFontWithProperties(props);
    SDL_DestroyProperties(props);
    return font;
}
#endif

#endif
