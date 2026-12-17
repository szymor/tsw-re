#define TSW_SDL2_NO_MAP
#include "compat.h"

#include <string.h>

bool tsw2_init(Uint32 flags)
{
#if SDL_VERSION_ATLEAST(2, 0, 22)
    /* The input method's whole composition, not its first 32 bytes. */
    SDL_SetHint(SDL_HINT_IME_SUPPORT_EXTENDED_TEXT, "1");
#endif
    return SDL_Init(flags) == 0;
}

bool tsw2_init_subsystem(Uint32 flags)
{
    return SDL_InitSubSystem(flags) == 0;
}

Uint64 tsw2_ticks_ns(void)
{
    Uint64 f = SDL_GetPerformanceFrequency(), c = SDL_GetPerformanceCounter();
    return c / f * 1000000000u + c % f * 1000000000u / f;
}

Tsw2Locale **tsw2_preferred_locales(int *count)
{
    if (count)
        *count = 0;
    SDL_Locale *list = SDL_GetPreferredLocales();
    if (!list)
        return NULL;
    size_t n = 0, chars = 0;
    for (; list[n].language; n++)
        chars += strlen(list[n].language) + 1 +
                 (list[n].country ? strlen(list[n].country) + 1 : 0);
    size_t head = (n + 1) * sizeof(Tsw2Locale *);
    Tsw2Locale **out = SDL_malloc(head + n * sizeof(Tsw2Locale) + chars);
    if (out) {
        Tsw2Locale *item = (Tsw2Locale *)(void *)((char *)out + head);
        char *s = (char *)(item + n);
        for (size_t i = 0; i < n; i++) {
            size_t len = strlen(list[i].language) + 1;
            item[i].language = memcpy(s, list[i].language, len);
            s += len;
            item[i].country = NULL;
            if (list[i].country) {
                len = strlen(list[i].country) + 1;
                item[i].country = memcpy(s, list[i].country, len);
                s += len;
            }
            out[i] = &item[i];
        }
        out[n] = NULL;
        if (count)
            *count = (int)n;
    }
    SDL_free(list);
    return out;
}

/* --- input --------------------------------------------------------------- */

/* SDL3's "latin_letters": on a layout without Latin letters (Russian,
 * Greek) the letter keys count as on a US keyboard, so that Y and N work. */
static SDL_Keycode latin_key(const SDL_Keysym *k)
{
    if (k->scancode < SDL_SCANCODE_A || k->scancode > SDL_SCANCODE_Z ||
        k->sym < 0x80)
        return k->sym;
    for (int sc = SDL_SCANCODE_A; sc <= SDL_SCANCODE_Z; sc++) {
        SDL_Keycode c = SDL_GetKeyFromScancode((SDL_Scancode)sc);
        if (c >= SDLK_a && c <= SDLK_z)
            return k->sym;              /* a Latin layout's own letter */
    }
    return SDLK_a + (k->scancode - SDL_SCANCODE_A);
}

bool tsw2_poll_event(Tsw2Event *event)
{
    static char text[SDL_TEXTINPUTEVENT_TEXT_SIZE];
    static char edit[SDL_TEXTEDITINGEVENT_TEXT_SIZE];
    static char *edit_ext;
    SDL_Event e;
    if (!SDL_PollEvent(&e))
        return false;
    memset(event, 0, sizeof(*event));
    event->type = e.type;
    switch (e.type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        event->key.key = latin_key(&e.key.keysym);
        event->key.mod = e.key.keysym.mod;
        event->key.repeat = e.key.repeat != 0;
        break;
    case SDL_TEXTINPUT:
        memcpy(text, e.text.text, sizeof(text));
        event->text.text = text;
        break;
    case SDL_TEXTEDITING:
        memcpy(edit, e.edit.text, sizeof(edit));
        event->edit.text = edit;
        break;
#if SDL_VERSION_ATLEAST(2, 0, 22)
    case SDL_TEXTEDITING_EXT:
        SDL_free(edit_ext);
        edit_ext = e.editExt.text;
        event->type = SDL_TEXTEDITING;
        event->edit.text = edit_ext ? edit_ext : "";
        break;
#endif
    default:
        break;
    }
    return true;
}

const bool *tsw2_keyboard_state(int *count)
{
    static bool down[SDL_NUM_SCANCODES];
    int n = 0;
    const Uint8 *state = SDL_GetKeyboardState(&n);
    for (int i = 0; i < SDL_NUM_SCANCODES; i++)
        down[i] = state && i < n && state[i];
    if (count)
        *count = SDL_NUM_SCANCODES;
    return down;
}

Uint32 SDL_StepUTF8(const char **text, size_t *left)
{
    const Uint8 *s = (const Uint8 *)*text;
    size_t n = *left;
    if (n == 0 || *s == 0)
        return 0;
    Uint32 ch = s[0], min = 0;
    size_t len = 1;
    if (ch >= 0xF0 && ch < 0xF8) { len = 4; ch &= 0x07; min = 0x10000; }
    else if (ch >= 0xE0 && ch < 0xF0) { len = 3; ch &= 0x0F; min = 0x800; }
    else if (ch >= 0xC0 && ch < 0xE0) { len = 2; ch &= 0x1F; min = 0x80; }
    else if (ch >= 0x80) { min = 0xFFFFFFFFu; }
    size_t used = 1;
    for (; used < len; used++) {
        if (used >= n || (s[used] & 0xC0) != 0x80) {
            min = 0xFFFFFFFFu;              /* cut short */
            break;
        }
        ch = ch << 6 | (s[used] & 0x3F);
    }
    if (ch < min || ch > 0x10FFFF || (ch >= 0xD800 && ch < 0xE000)) {
        ch = SDL_INVALID_UNICODE_CODEPOINT;
        used = 1;
    }
    *text += used;
    *left -= used;
    return ch;
}

/* --- window and renderer ------------------------------------------------- */

SDL_Window *tsw2_create_window(const char *title, int w, int h, Uint32 flags)
{
    SDL_Window *window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, w, h, flags);
    /* SDL 2 starts with text input on, SDL3 with it off: an input method
     * would take the arrows and letters the game is played with. */
    if (window)
        SDL_StopTextInput();
    return window;
}

bool tsw2_set_window_fullscreen(SDL_Window *window, bool on)
{
    return SDL_SetWindowFullscreen(
               window, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) == 0;
}

bool tsw2_set_window_icon(SDL_Window *window, SDL_Surface *icon)
{
    SDL_SetWindowIcon(window, icon);
    return true;
}

float tsw2_window_pixel_density(SDL_Window *window)
{
    SDL_Renderer *r = SDL_GetRenderer(window);
    int ww = 0, wh = 0, rw = 0, rh = 0;
    SDL_GetWindowSize(window, &ww, &wh);
    if (!r || ww <= 0 || SDL_GetRendererOutputSize(r, &rw, &rh) != 0)
        return 1.0f;
    return (float)rw / (float)ww;
}

SDL_Renderer *tsw2_create_renderer(SDL_Window *window, const char *name)
{
    (void)name;
    return SDL_CreateRenderer(window, -1, 0);
}

bool tsw2_set_integer_presentation(SDL_Renderer *r, int w, int h)
{
    return SDL_RenderSetLogicalSize(r, w, h) == 0 &&
           SDL_RenderSetIntegerScale(r, SDL_TRUE) == 0;
}

bool tsw2_coordinates_to_window(SDL_Renderer *r, float x, float y,
                                float *wx, float *wy)
{
    int ix = 0, iy = 0;
    SDL_RenderLogicalToWindow(r, x, y, &ix, &iy);
    *wx = (float)ix;
    *wy = (float)iy;
    return true;
}

bool tsw2_render_texture(SDL_Renderer *r, SDL_Texture *texture,
                         const SDL_FRect *src, const SDL_FRect *dst)
{
    SDL_Rect from;
    if (src)
        from = (SDL_Rect){ (int)src->x, (int)src->y, (int)src->w,
                           (int)src->h };
    return SDL_RenderCopyF(r, texture, src ? &from : NULL, dst) == 0;
}

bool tsw2_texture_size(SDL_Texture *texture, float *w, float *h)
{
    int iw = 0, ih = 0;
    bool ok = SDL_QueryTexture(texture, NULL, NULL, &iw, &ih) == 0;
    if (w) *w = (float)iw;
    if (h) *h = (float)ih;
    return ok;
}

SDL_Surface *tsw2_read_pixels(SDL_Renderer *r, const SDL_Rect *rect)
{
    SDL_Rect all = { 0, 0, 0, 0 };
    if (!rect) {
        if (SDL_GetRendererOutputSize(r, &all.w, &all.h) != 0)
            return NULL;
        rect = &all;
    }
    SDL_Surface *s = tsw2_create_surface(rect->w, rect->h,
                                         SDL_PIXELFORMAT_ARGB8888);
    if (s && SDL_RenderReadPixels(r, rect, SDL_PIXELFORMAT_ARGB8888,
                                  s->pixels, s->pitch) != 0) {
        SDL_FreeSurface(s);
        s = NULL;
    }
    return s;
}

static Uint8 channel(float v)
{
    return (Uint8)(v <= 0.0f ? 0.0f : v >= 1.0f ? 255.0f : v * 255.0f + 0.5f);
}

bool tsw2_render_geometry(SDL_Renderer *r, SDL_Texture *texture,
                          const Tsw2Vertex *vertices, int count,
                          const int *indices, int index_count)
{
    SDL_Vertex *v = SDL_malloc((size_t)count * sizeof(*v));
    if (!v)
        return false;
    for (int i = 0; i < count; i++) {
        const SDL_FColor *c = &vertices[i].color;
        v[i].position = vertices[i].position;
        v[i].color = (SDL_Color){ channel(c->r), channel(c->g),
                                  channel(c->b), channel(c->a) };
        v[i].tex_coord = vertices[i].tex_coord;
    }
    bool ok = SDL_RenderGeometry(r, texture, v, count, indices,
                                 index_count) == 0;
    SDL_free(v);
    return ok;
}

/* --- surfaces ------------------------------------------------------------ */

SDL_Surface *tsw2_create_surface(int w, int h, Uint32 format)
{
    return SDL_CreateRGBSurfaceWithFormat(0, w, h,
                                          (int)SDL_BITSPERPIXEL(format),
                                          format);
}

SDL_Surface *tsw2_convert_surface(SDL_Surface *s, Uint32 format)
{
    return SDL_ConvertSurfaceFormat(s, format, 0);
}

/* A stretched copy in the surface's own format.  SDL 2 stretches between
 * equal formats only, and with linear only 32-bit ones. */
static SDL_Surface *stretched(SDL_Surface *s, const SDL_Rect *srcrect,
                              int w, int h, SDL_ScaleMode mode)
{
    SDL_Surface *from = NULL;
    if (s->format->BytesPerPixel != 4) {
        from = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0);
        if (!from)
            return NULL;
        s = from;
    }
    SDL_Surface *out = tsw2_create_surface(w, h, s->format->format);
    if (out) {
        int bad = mode == SDL_ScaleModeNearest
                      ? SDL_SoftStretch(s, srcrect, out, NULL)
                      : SDL_SoftStretchLinear(s, srcrect, out, NULL);
        if (bad) {
            SDL_FreeSurface(out);
            out = NULL;
        }
    }
    if (out) {
        SDL_BlendMode blend = SDL_BLENDMODE_NONE;
        SDL_GetSurfaceBlendMode(s, &blend);
        SDL_SetSurfaceBlendMode(out, blend);
    }
    SDL_FreeSurface(from);
    return out;
}

SDL_Surface *tsw2_scale_surface(SDL_Surface *s, int w, int h,
                                SDL_ScaleMode mode)
{
    return stretched(s, NULL, w, h, mode);
}

bool tsw2_blit_scaled(SDL_Surface *src, const SDL_Rect *srcrect,
                      SDL_Surface *dst, const SDL_Rect *dstrect,
                      SDL_ScaleMode mode)
{
    SDL_Rect at = dstrect ? *dstrect : (SDL_Rect){ 0, 0, dst->w, dst->h };
    int sw = srcrect ? srcrect->w : src->w, sh = srcrect ? srcrect->h : src->h;
    if (at.w <= 0 || at.h <= 0)
        return true;
    if (sw == at.w && sh == at.h)
        return SDL_BlitSurface(src, srcrect, dst, &at) == 0;
    SDL_Surface *s = stretched(src, srcrect, at.w, at.h, mode);
    if (!s)
        return false;
    bool ok = SDL_BlitSurface(s, NULL, dst, &at) == 0;
    SDL_FreeSurface(s);
    return ok;
}

bool tsw2_lock_surface(SDL_Surface *s)
{
    return SDL_LockSurface(s) == 0;
}

Uint32 tsw2_map_rgba(SDL_Surface *s, Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
    return SDL_MapRGBA(s->format, r, g, b, a);
}
