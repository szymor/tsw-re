#include "scaling.h"

#include <string.h>

static const char *const NAMES[SCALE_COUNT] = { "sharp", "integer", "fit" };

ScaleLayout scale_layout(ScaleMode mode, int canvas_w, int canvas_h,
                         int out_w, int out_h)
{
    ScaleLayout l = { 1, 0, 0, canvas_w, canvas_h };
    if (canvas_w <= 0 || canvas_h <= 0 || out_w <= 0 || out_h <= 0)
        return l;

    /* The largest whole factor that fits both ways. */
    int kw = out_w / canvas_w, kh = out_h / canvas_h;
    int k = kw < kh ? kw : kh;
    if (k < 1)
        k = 1;
    l.k = k;

    if (mode == SCALE_INTEGER && out_w >= canvas_w && out_h >= canvas_h) {
        l.w = canvas_w * k;
        l.h = canvas_h * k;
    } else {
        /* The largest size with the canvas's aspect: compare
         * out_w / canvas_w with out_h / canvas_h without floats. */
        if ((long long)out_w * canvas_h <= (long long)out_h * canvas_w) {
            l.w = out_w;
            l.h = (int)((long long)out_w * canvas_h / canvas_w);
        } else {
            l.h = out_h;
            l.w = (int)((long long)out_h * canvas_w / canvas_h);
        }
    }
    l.x = (out_w - l.w) / 2;
    l.y = (out_h - l.h) / 2;
    return l;
}

const char *scale_mode_name(ScaleMode mode)
{
    return mode >= 0 && mode < SCALE_COUNT ? NAMES[mode] : NULL;
}

int scale_mode_from_name(const char *name)
{
    for (int i = 0; name && i < SCALE_COUNT; i++)
        if (!strcmp(name, NAMES[i]))
            return i;
    return -1;
}
