#ifndef TSW_RENDER_H
#define TSW_RENDER_H

#include <SDL3/SDL.h>

#include "scaling.h"

#include <stdbool.h>
#include <stddef.h>

#define TSW_CANVAS_W 640
#define TSW_CANVAS_H 480
#define TSW_PLAYFIELD_H 400
#define TSW_CONSOLE_H 80
#define TSW_TILE_SIZE 32
#define TSW_MAP_X 144
#define TSW_MAP_Y 24

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    /* Every frame is drawn into `canvas` (640x480) and then presented in
     * `scaling` mode (scaling.h); `sharp` is the canvas enlarged
     * `sharp_k` times for SCALE_SHARP.  No canvas (no render targets):
     * SDL's integer logical presentation instead. */
    SDL_Texture *canvas;
    SDL_Texture *sharp;
    int sharp_k;
    ScaleMode scaling;
    /* openning9 dissolve: the last composed frame (key = image, mask and
     * backdrop) and the screen sub-dispatch 0xf captured (capture_seq =
     * the engine's screen_captures it belongs to). */
    SDL_Texture *dissolve_tex;
    int dissolve_key;
    SDL_Surface *capture;
    int capture_seq;
} Renderer;

struct App;

bool render_init(Renderer *renderer, const char *title,
                 char *err, size_t errsz);
void render_shutdown(Renderer *renderer);
/* Draw the frame into the canvas, which stays the render target (so
 * render_save_png reads 640x480) until render_present scales it into the
 * window. */
void render_draw(struct App *app);
void render_present(Renderer *renderer);
/* A canvas point in window coordinates (as SDL_SetTextInputArea wants). */
void render_canvas_to_window(Renderer *renderer, float x, float y,
                             float *wx, float *wy);
void render_frame(struct App *app);
/* One 32x32 panel picture as itemdisp paints it (render.c). */
void render_panel_icon(struct App *app, int sprite, float x, float y);
/* One 32x32 ImageList1 tile drawn solid, background and all, as the map
 * shows it (sprite < 0: the panel tile 0xa2). */
void render_tile_icon(struct App *app, int sprite, float x, float y);
bool render_save_png(Renderer *renderer, const char *path,
                     char *err, size_t errsz);

#endif
