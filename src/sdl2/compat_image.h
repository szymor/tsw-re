#ifndef TSW_SDL2_COMPAT_IMAGE_H
#define TSW_SDL2_COMPAT_IMAGE_H

/* SDL3_image's calls on SDL2_image (see compat.h). */

#include <SDL_image.h>

#define IMG_SavePNG(surface, path) ((IMG_SavePNG)(surface, path) == 0)

#endif
