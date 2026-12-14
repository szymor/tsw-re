#include "scaling.h"

#include <stdio.h>

static int failures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, \
                    #cond);                                                  \
            failures++;                                                      \
        }                                                                    \
    } while (0)

static int is(ScaleLayout l, int k, int x, int y, int w, int h)
{
    return l.k == k && l.x == x && l.y == y && l.w == w && l.h == h;
}

int main(void)
{
    /* The window the canvas's own size: 1:1 in every mode. */
    for (int m = 0; m < SCALE_COUNT; m++)
        CHECK(is(scale_layout((ScaleMode)m, 640, 480, 640, 480),
                 1, 0, 0, 640, 480));

    /* 1920x1080: k = 2; integer stops at 1280x960, the others fill the
     * height (1440x1080) with bars at the sides. */
    CHECK(is(scale_layout(SCALE_INTEGER, 640, 480, 1920, 1080),
             2, 320, 60, 1280, 960));
    CHECK(is(scale_layout(SCALE_SHARP, 640, 480, 1920, 1080),
             2, 240, 0, 1440, 1080));
    CHECK(is(scale_layout(SCALE_FIT, 640, 480, 1920, 1080),
             2, 240, 0, 1440, 1080));

    /* 1366x768: k = 1 (768 < 960). */
    CHECK(is(scale_layout(SCALE_INTEGER, 640, 480, 1366, 768),
             1, 363, 144, 640, 480));
    CHECK(is(scale_layout(SCALE_SHARP, 640, 480, 1366, 768),
             1, 171, 0, 1024, 768));

    /* 3840x2160 (4K): k = 4, 2560x1920 or 2880x2160. */
    CHECK(is(scale_layout(SCALE_INTEGER, 640, 480, 3840, 2160),
             4, 640, 120, 2560, 1920));
    CHECK(is(scale_layout(SCALE_SHARP, 640, 480, 3840, 2160),
             4, 480, 0, 2880, 2160));

    /* A tall window: bars above and below. */
    CHECK(is(scale_layout(SCALE_FIT, 640, 480, 1300, 2000),
             2, 0, 512, 1300, 975));

    /* Smaller than the canvas: every mode shrinks to fit. */
    CHECK(is(scale_layout(SCALE_INTEGER, 640, 480, 320, 480),
             1, 0, 120, 320, 240));
    CHECK(is(scale_layout(SCALE_SHARP, 640, 480, 320, 480),
             1, 0, 120, 320, 240));

    /* A size not yet known: the canvas as is. */
    CHECK(is(scale_layout(SCALE_SHARP, 640, 480, 0, 0), 1, 0, 0, 640, 480));

    /* The names options.ini uses. */
    CHECK(scale_mode_from_name("sharp") == SCALE_SHARP);
    CHECK(scale_mode_from_name("integer") == SCALE_INTEGER);
    CHECK(scale_mode_from_name("fit") == SCALE_FIT);
    CHECK(scale_mode_from_name("stretch") == -1);
    CHECK(scale_mode_from_name(NULL) == -1);
    for (int m = 0; m < SCALE_COUNT; m++)
        CHECK(scale_mode_from_name(scale_mode_name((ScaleMode)m)) == m);
    CHECK(scale_mode_name(SCALE_COUNT) == NULL);

    if (failures) {
        fprintf(stderr, "test_scaling: %d failure(s)\n", failures);
        return 1;
    }
    printf("test_scaling: ok\n");
    return 0;
}
