#ifndef TSW_BACKEND_IMAGE_H
#define TSW_BACKEND_IMAGE_H

/* SDL_image (see backend.h). */

#include "backend.h"

#ifdef TSW_SDL2
#include "sdl2/compat_image.h"
#else
#include <SDL3_image/SDL_image.h>
#endif

#endif
