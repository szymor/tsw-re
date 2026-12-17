#ifndef TSW_BACKEND_H
#define TSW_BACKEND_H

/* SDL for the game.  The code is written against SDL3's API; the optional
 * SDL 2 build (cmake -DTSW_BACKEND=SDL2) gets the same names from
 * src/sdl2/.  Fonts and pictures: backend_ttf.h, backend_image.h. */

#ifdef TSW_SDL2
#include "sdl2/compat.h"
#else
#include <SDL3/SDL.h>
#endif

#endif
