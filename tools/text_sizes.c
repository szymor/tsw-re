/* Prints how wide and high the game's text is in its fonts, one line per
 * string and font, for tools/compare_backends.sh: the same list from the
 * SDL3 and the SDL 2 build shows where their SDL_ttf versions differ.
 *
 * Usage: text_sizes <data dir> <text file>... */
#include "backend_ttf.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    static const struct { const char *file; float size; bool bold; } FONTS[] = {
        { "LiberationSans-Regular.ttf", 12.0f, false },
        { "LiberationSans-Bold.ttf", 12.0f, true },
        { "LiberationSans-Regular.ttf", 13.0f, false },
        { "LiberationSans-Regular.ttf", 14.0f, false },
        { "LiberationSans-Bold.ttf", 14.0f, true },
        { "LiberationSans-Regular.ttf", 16.0f, false },
        { "LiberationSans-Bold.ttf", 16.0f, true },
        { "LiberationSerif-Regular.ttf", 30.0f, false },
    };
    enum { COUNT = sizeof(FONTS) / sizeof(FONTS[0]) };
    TTF_Font *font[COUNT];
    if (argc < 3 || !TTF_Init()) {
        fprintf(stderr, "usage: text_sizes <data dir> <text file>...\n");
        return 2;
    }
    for (int i = 0; i < COUNT; i++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/fonts/%s", argv[1], FONTS[i].file);
        font[i] = TTF_OpenFont(path, FONTS[i].size);
        if (!font[i]) {
            fprintf(stderr, "text_sizes: %s: %s\n", path, SDL_GetError());
            return 1;
        }
        if (FONTS[i].bold)
            TTF_SetFontStyle(font[i], TTF_STYLE_BOLD);
        printf("font %d: height %d ascent %d skip %d\n", i,
               TTF_GetFontHeight(font[i]), TTF_GetFontAscent(font[i]),
               TTF_GetFontLineSkip(font[i]));
    }
    for (int a = 2; a < argc; a++) {
        FILE *f = fopen(argv[a], "rb");
        if (!f) {
            fprintf(stderr, "text_sizes: cannot open %s\n", argv[a]);
            return 1;
        }
        char line[8192];
        for (int n = 1; fgets(line, sizeof(line), f); n++) {
            line[strcspn(line, "\r\n")] = '\0';
            for (char *s = strtok(line, "\t"); s; s = strtok(NULL, "\t"))
                for (int i = 0; i < COUNT; i++) {
                    int w = 0, h = 0;
                    TTF_GetStringSize(font[i], s, 0, &w, &h);
                    printf("%s:%d font %d: %d x %d  %.40s\n", argv[a], n, i,
                           w, h, s);
                }
        }
        fclose(f);
    }
    for (int i = 0; i < COUNT; i++)
        TTF_CloseFont(font[i]);
    TTF_Quit();
    return 0;
}
