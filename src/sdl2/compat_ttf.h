#ifndef TSW_SDL2_COMPAT_TTF_H
#define TSW_SDL2_COMPAT_TTF_H

/* SDL3_ttf's calls on SDL2_ttf (>= 2.20, the first with HarfBuzz text like
 * SDL3_ttf's; see compat.h).  A font here also holds its fallback fonts,
 * which SDL2_ttf does not have: text is split into runs by the first font
 * that has each character, and the runs share one baseline. */

#include "compat.h"

#include <SDL_ttf.h>

#if !SDL_TTF_VERSION_ATLEAST(2, 20, 0)
#error "the SDL 2 build needs SDL2_ttf 2.20 or newer"
#endif

typedef struct Tsw2Font Tsw2Font;

bool tsw2_ttf_init(void);
Tsw2Font *tsw2_open_font(const char *path, float size);
/* Face number `face` of a font file or collection. */
Tsw2Font *tsw2_open_face(const char *path, int face, float size);
void tsw2_close_font(Tsw2Font *font);   /* not its fallbacks */
bool tsw2_add_fallback(Tsw2Font *font, Tsw2Font *fallback);
void tsw2_set_font_style(Tsw2Font *font, int style);
bool tsw2_font_has_glyph(Tsw2Font *font, Uint32 ch);    /* or a fallback */
bool tsw2_glyph_metrics(Tsw2Font *font, Uint32 ch, int *minx, int *maxx,
                        int *miny, int *maxy, int *advance);
int tsw2_font_ascent(const Tsw2Font *font);
int tsw2_font_height(const Tsw2Font *font);
int tsw2_font_line_skip(const Tsw2Font *font);
const char *tsw2_font_family(const Tsw2Font *font);
/* `len` 0: up to the NUL. */
bool tsw2_string_size(Tsw2Font *font, const char *text, size_t len,
                      int *w, int *h);
SDL_Surface *tsw2_render_blended(Tsw2Font *font, const char *text,
                                 size_t len, SDL_Color color);

#ifndef TSW_SDL2_NO_MAP
#define TTF_Font Tsw2Font
#define TTF_Init tsw2_ttf_init
#define TTF_OpenFont tsw2_open_font
#define open_face tsw2_open_face
#define TTF_CloseFont tsw2_close_font
#define TTF_AddFallbackFont tsw2_add_fallback
#define TTF_SetFontStyle tsw2_set_font_style
#define TTF_FontHasGlyph tsw2_font_has_glyph
#define TTF_GetGlyphMetrics tsw2_glyph_metrics
#define TTF_GetFontAscent tsw2_font_ascent
#define TTF_GetFontHeight tsw2_font_height
#define TTF_GetFontLineSkip tsw2_font_line_skip
#define TTF_GetFontFamilyName tsw2_font_family
#define TTF_GetStringSize tsw2_string_size
#define TTF_RenderText_Blended tsw2_render_blended
#endif

#endif
