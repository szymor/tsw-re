#ifndef TSW_SDL2_COMPAT_H
#define TSW_SDL2_COMPAT_H

/* The part of SDL3's API the game uses, on SDL 2 (>= 2.0.18).
 *
 * Calls that only changed their name are mapped with a macro; calls that
 * changed their meaning (mostly: SDL3 returns true where SDL 2 returns 0)
 * or that SDL 2 does not have are tsw2_* functions in compat.c.  Only what
 * the game calls is here: a new SDL3 call in the game needs its line.
 *
 * The macros come after SDL.h, so they never touch SDL's own headers;
 * compat*.c define TSW_SDL2_NO_MAP to call the real SDL 2. */

#include <SDL.h>

#include <stdbool.h>
#include <stddef.h>

#if !SDL_VERSION_ATLEAST(2, 0, 18)
#error "the SDL 2 build needs SDL 2.0.18 or newer"
#endif

/* --- types --------------------------------------------------------------- */

/* Events in SDL3's layout, with the fields the game reads. */
typedef struct {
    Uint32 type;
    struct {
        SDL_Keycode key;
        Uint16 mod;
        bool repeat;
    } key;
    struct {
        const char *text;       /* valid until the next SDL_PollEvent */
    } text, edit;
} Tsw2Event;

typedef struct { float r, g, b, a; } SDL_FColor;

typedef struct {
    SDL_FPoint position;
    SDL_FColor color;
    SDL_FPoint tex_coord;
} Tsw2Vertex;

typedef struct {
    const char *language;
    const char *country;
} Tsw2Locale;

typedef Sint64 SDL_Time;        /* nanoseconds since 1970 */

typedef struct {
    int year, month, day, hour, minute, second, nanosecond;
    int day_of_week;
    int utc_offset;
} SDL_DateTime;

typedef enum {
    SDL_DATE_FORMAT_YYYYMMDD,
    SDL_DATE_FORMAT_DDMMYYYY,
    SDL_DATE_FORMAT_MMDDYYYY
} SDL_DateFormat;

typedef enum { SDL_TIME_FORMAT_24HR, SDL_TIME_FORMAT_12HR } SDL_TimeFormat;

typedef enum {
    SDL_PATHTYPE_NONE,
    SDL_PATHTYPE_FILE,
    SDL_PATHTYPE_DIRECTORY,
    SDL_PATHTYPE_OTHER
} SDL_PathType;

typedef struct {
    SDL_PathType type;
    Uint64 size;
    SDL_Time modify_time;
} SDL_PathInfo;

typedef enum {
    SDL_ENUM_CONTINUE,
    SDL_ENUM_SUCCESS,
    SDL_ENUM_FAILURE
} SDL_EnumerationResult;

typedef SDL_EnumerationResult (SDLCALL *SDL_EnumerateDirectoryCallback)(
    void *user, const char *dir, const char *name);

typedef SDL_RWops SDL_IOStream;

/* --- functions (compat.c) ------------------------------------------------ */

bool tsw2_init(Uint32 flags);
bool tsw2_init_subsystem(Uint32 flags);
Uint64 tsw2_ticks_ns(void);
/* SDL3's array of pointers, in one block for SDL_free. */
Tsw2Locale **tsw2_preferred_locales(int *count);

bool tsw2_poll_event(Tsw2Event *event);
const bool *tsw2_keyboard_state(int *count);

SDL_Window *tsw2_create_window(const char *title, int w, int h, Uint32 flags);
bool tsw2_set_window_fullscreen(SDL_Window *window, bool on);
bool tsw2_set_window_icon(SDL_Window *window, SDL_Surface *icon);
float tsw2_window_pixel_density(SDL_Window *window);

SDL_Renderer *tsw2_create_renderer(SDL_Window *window, const char *name);
bool tsw2_set_integer_presentation(SDL_Renderer *r, int w, int h);
bool tsw2_coordinates_to_window(SDL_Renderer *r, float x, float y,
                                float *wx, float *wy);
/* The source in whole pixels, as all of the game's are. */
bool tsw2_render_texture(SDL_Renderer *r, SDL_Texture *texture,
                         const SDL_FRect *src, const SDL_FRect *dst);
bool tsw2_texture_size(SDL_Texture *texture, float *w, float *h);
SDL_Surface *tsw2_read_pixels(SDL_Renderer *r, const SDL_Rect *rect);
bool tsw2_render_geometry(SDL_Renderer *r, SDL_Texture *texture,
                          const Tsw2Vertex *vertices, int count,
                          const int *indices, int index_count);

SDL_Surface *tsw2_create_surface(int w, int h, Uint32 format);
SDL_Surface *tsw2_convert_surface(SDL_Surface *s, Uint32 format);
SDL_Surface *tsw2_scale_surface(SDL_Surface *s, int w, int h,
                                SDL_ScaleMode mode);
bool tsw2_blit_scaled(SDL_Surface *src, const SDL_Rect *srcrect,
                      SDL_Surface *dst, const SDL_Rect *dstrect,
                      SDL_ScaleMode mode);
bool tsw2_lock_surface(SDL_Surface *s);
Uint32 tsw2_map_rgba(SDL_Surface *s, Uint8 r, Uint8 g, Uint8 b, Uint8 a);

#define SDL_INVALID_UNICODE_CODEPOINT 0xFFFD
Uint32 SDL_StepUTF8(const char **text, size_t *left);

/* Files, folders and dates (compat_fs.c): POSIX. */
bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info);
bool SDL_CreateDirectory(const char *path);     /* and those above it */
bool SDL_RenamePath(const char *from, const char *to);
bool SDL_RemovePath(const char *path);
bool SDL_EnumerateDirectory(const char *path,
                            SDL_EnumerateDirectoryCallback callback,
                            void *user);
/* Every entry of `path` itself (SDL3 also looks into its folders); only
 * the pattern "*".  One block for SDL_free. */
char **SDL_GlobDirectory(const char *path, const char *pattern, Uint32 flags,
                         int *count);
const char *tsw2_base_path(void);
size_t SDL_WriteIO(SDL_IOStream *io, const void *data, size_t len);
bool SDL_CloseIO(SDL_IOStream *io);
bool SDL_GetCurrentTime(SDL_Time *ticks);
bool SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *dt, bool local);
bool SDL_GetDateTimeLocalePreferences(SDL_DateFormat *df, SDL_TimeFormat *tf);

/* --- names --------------------------------------------------------------- */

#ifndef TSW_SDL2_NO_MAP

#define SDL_Event Tsw2Event
#define SDL_Vertex Tsw2Vertex
#define SDL_Locale Tsw2Locale

#define SDL_Init tsw2_init
#define SDL_InitSubSystem tsw2_init_subsystem
#define SDL_GetTicks SDL_GetTicks64
#define SDL_GetTicksNS tsw2_ticks_ns
#define SDL_GetPreferredLocales tsw2_preferred_locales
#define SDL_GetBasePath tsw2_base_path
#define SDL_IOFromFile SDL_RWFromFile

#define SDL_EVENT_QUIT SDL_QUIT
#define SDL_EVENT_KEY_DOWN SDL_KEYDOWN
#define SDL_EVENT_KEY_UP SDL_KEYUP
#define SDL_EVENT_TEXT_INPUT SDL_TEXTINPUT
#define SDL_EVENT_TEXT_EDITING SDL_TEXTEDITING
#define SDL_PollEvent tsw2_poll_event
#define SDL_GetKeyboardState tsw2_keyboard_state
#define SDL_GetScancodeFromKey(key, mod) (SDL_GetScancodeFromKey)(key)
#define SDL_StartTextInput(window) ((void)(window), (SDL_StartTextInput)())
#define SDL_StopTextInput(window) ((void)(window), (SDL_StopTextInput)())
#define SDL_SetTextInputArea(window, rect, cursor) \
    ((void)(window), SDL_SetTextInputRect(rect))
#define SDL_KMOD_ALT KMOD_ALT
#define SDL_KMOD_LALT KMOD_LALT
#define SDL_KMOD_NUM KMOD_NUM
#define SDLK_A SDLK_a
#define SDLK_N SDLK_n
#define SDLK_T SDLK_t
#define SDLK_Y SDLK_y

#define SDL_WINDOW_HIGH_PIXEL_DENSITY SDL_WINDOW_ALLOW_HIGHDPI
#define SDL_CreateWindow tsw2_create_window
#define SDL_SetWindowFullscreen tsw2_set_window_fullscreen
#define SDL_SetWindowIcon tsw2_set_window_icon
#define SDL_GetWindowPixelDensity tsw2_window_pixel_density

#define SDL_CreateRenderer tsw2_create_renderer
#define SDL_SetRenderVSync SDL_RenderSetVSync
#define SDL_LOGICAL_PRESENTATION_INTEGER_SCALE 0
#define SDL_SetRenderLogicalPresentation(r, w, h, mode) \
    ((void)(mode), tsw2_set_integer_presentation(r, w, h))
#define SDL_RenderCoordinatesToWindow tsw2_coordinates_to_window
#define SDL_GetCurrentRenderOutputSize SDL_GetRendererOutputSize
#define SDL_RenderClipEnabled SDL_RenderIsClipEnabled
#define SDL_GetRenderClipRect SDL_RenderGetClipRect
#define SDL_SetRenderClipRect SDL_RenderSetClipRect
#define SDL_RenderTexture tsw2_render_texture
#define SDL_RenderFillRect SDL_RenderFillRectF
#define SDL_RenderRect SDL_RenderDrawRectF
#define SDL_RenderLine SDL_RenderDrawLineF
#define SDL_RenderGeometry tsw2_render_geometry
#define SDL_RenderReadPixels tsw2_read_pixels
#define SDL_GetTextureSize tsw2_texture_size
#define SDL_SCALEMODE_NEAREST SDL_ScaleModeNearest
#define SDL_SCALEMODE_LINEAR SDL_ScaleModeLinear

#define SDL_CreateSurface tsw2_create_surface
#define SDL_DestroySurface SDL_FreeSurface
#define SDL_ConvertSurface tsw2_convert_surface
#define SDL_ScaleSurface tsw2_scale_surface
#define SDL_BlitSurfaceScaled tsw2_blit_scaled
#define SDL_LockSurface tsw2_lock_surface
#define SDL_FillSurfaceRect SDL_FillRect
#define SDL_MapSurfaceRGBA tsw2_map_rgba
#define SDL_GetRectIntersection SDL_IntersectRect

#endif /* TSW_SDL2_NO_MAP */

#endif
