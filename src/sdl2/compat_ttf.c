#define TSW_SDL2_NO_MAP
#include "compat_ttf.h"

#include <string.h>

enum { MAX_FALLBACKS = 4 };

struct Tsw2Font {
    TTF_Font *ttf;
    Tsw2Font *fallback[MAX_FALLBACKS];
    int fallbacks;
};

bool tsw2_ttf_init(void)
{
    return TTF_Init() == 0;
}

Tsw2Font *tsw2_open_face(const char *path, int face, float size)
{
    Tsw2Font *font = SDL_calloc(1, sizeof(*font));
    if (!font)
        return NULL;
    font->ttf = TTF_OpenFontIndex(path, (int)(size + 0.5f), face);
    if (!font->ttf) {
        SDL_free(font);
        return NULL;
    }
    /* SDL3_ttf's defaults, whatever this SDL2_ttf's are. */
    TTF_SetFontHinting(font->ttf, TTF_HINTING_NORMAL);
    TTF_SetFontKerning(font->ttf, 1);
    return font;
}

Tsw2Font *tsw2_open_font(const char *path, float size)
{
    return tsw2_open_face(path, 0, size);
}

void tsw2_close_font(Tsw2Font *font)
{
    if (!font)
        return;
    TTF_CloseFont(font->ttf);
    SDL_free(font);
}

bool tsw2_add_fallback(Tsw2Font *font, Tsw2Font *fallback)
{
    if (font->fallbacks == MAX_FALLBACKS)
        return SDL_SetError("too many fallback fonts") == 0;
    font->fallback[font->fallbacks++] = fallback;
    return true;
}

void tsw2_set_font_style(Tsw2Font *font, int style)
{
    TTF_SetFontStyle(font->ttf, style);
}

/* The font that draws `ch`: the first that has it, else `font`. */
static Tsw2Font *font_for(Tsw2Font *font, Uint32 ch, bool *has)
{
    bool found = TTF_GlyphIsProvided32(font->ttf, ch) != 0;
    Tsw2Font *f = font;
    for (int i = 0; !found && i < font->fallbacks; i++)
        if (TTF_GlyphIsProvided32(font->fallback[i]->ttf, ch)) {
            f = font->fallback[i];
            found = true;
        }
    if (has)
        *has = found;
    return f;
}

bool tsw2_font_has_glyph(Tsw2Font *font, Uint32 ch)
{
    bool has;
    font_for(font, ch, &has);
    return has;
}

bool tsw2_glyph_metrics(Tsw2Font *font, Uint32 ch, int *minx, int *maxx,
                        int *miny, int *maxy, int *advance)
{
    return TTF_GlyphMetrics32(font_for(font, ch, NULL)->ttf, ch, minx, maxx,
                              miny, maxy, advance) == 0;
}

int tsw2_font_ascent(const Tsw2Font *font)
{
    return TTF_FontAscent(font->ttf);
}

int tsw2_font_height(const Tsw2Font *font)
{
    return TTF_FontHeight(font->ttf);
}

int tsw2_font_line_skip(const Tsw2Font *font)
{
    return TTF_FontLineSkip(font->ttf);
}

const char *tsw2_font_family(const Tsw2Font *font)
{
    return TTF_FontFaceFamilyName(font->ttf);
}

/* --- runs ---------------------------------------------------------------- */

typedef struct {
    Tsw2Font *font;
    char *text;                 /* NUL-terminated copy, for SDL_free */
    int w, h, ascent;
} Run;

/* The next run of `*text`, measured; false at the end or on an error
 * (`*failed`). */
static bool next_run(Tsw2Font *font, const char **text, size_t *left,
                     Run *run, bool *failed)
{
    const char *start = *text, *s = start;
    size_t n = *left;
    run->font = NULL;
    while (n > 0) {
        const char *before = s;
        size_t n_before = n;
        Uint32 ch = SDL_StepUTF8(&s, &n);
        if (ch == 0) {
            n = 0;
            break;
        }
        Tsw2Font *f = font_for(font, ch, NULL);
        if (run->font && f != run->font) {
            s = before;
            n = n_before;
            break;
        }
        run->font = f;
    }
    *text = s;
    *left = n;
    if (!run->font)
        return false;
    size_t len = (size_t)(s - start);
    run->text = SDL_malloc(len + 1);
    if (!run->text) {
        *failed = true;
        return false;
    }
    memcpy(run->text, start, len);
    run->text[len] = '\0';
    run->ascent = TTF_FontAscent(run->font->ttf);
    if (TTF_SizeUTF8(run->font->ttf, run->text, &run->w, &run->h) != 0) {
        SDL_free(run->text);
        *failed = true;
        return false;
    }
    return true;
}

/* The whole text's size, and the baseline the runs stand on. */
static bool measure(Tsw2Font *font, const char *text, size_t len,
                    int *w, int *ascent, int *h)
{
    int below = TTF_FontHeight(font->ttf) - TTF_FontAscent(font->ttf);
    *w = 0;
    *ascent = TTF_FontAscent(font->ttf);
    Run run;
    bool failed = false;
    while (next_run(font, &text, &len, &run, &failed)) {
        *w += run.w;
        if (run.ascent > *ascent)
            *ascent = run.ascent;
        if (run.h - run.ascent > below)
            below = run.h - run.ascent;
        SDL_free(run.text);
    }
    *h = *ascent + below;
    return !failed;
}

bool tsw2_string_size(Tsw2Font *font, const char *text, size_t len,
                      int *w, int *h)
{
    int tw = 0, ascent = 0, th = 0;
    bool ok = measure(font, text, len ? len : strlen(text), &tw, &ascent, &th);
    if (w) *w = tw;
    if (h) *h = th;
    return ok;
}

SDL_Surface *tsw2_render_blended(Tsw2Font *font, const char *text,
                                 size_t len, SDL_Color color)
{
    if (len == 0)
        len = strlen(text);
    int w, ascent, h;
    if (!measure(font, text, len, &w, &ascent, &h) || w <= 0 || h <= 0)
        return NULL;
    SDL_Surface *out = NULL;
    Run run;
    bool failed = false;
    int x = 0;
    while (!failed && next_run(font, &text, &len, &run, &failed)) {
        SDL_Surface *s = TTF_RenderUTF8_Blended(run.font->ttf, run.text,
                                                color);
        SDL_free(run.text);
        if (!s) {
            failed = true;
            break;
        }
        if (!out && len == 0 && s->h == h)
            return s;                       /* one run: as it is */
        if (!out)
            out = tsw2_create_surface(w, h, SDL_PIXELFORMAT_ARGB8888);
        if (out) {
            SDL_Rect at = { x, ascent - run.ascent, s->w, s->h };
            SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
            SDL_BlitSurface(s, NULL, out, &at);
        } else {
            failed = true;
        }
        SDL_FreeSurface(s);
        x += run.w;
    }
    if (failed) {
        SDL_FreeSurface(out);
        return NULL;
    }
    return out;
}
