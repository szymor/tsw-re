#ifndef TSW_SCALING_H
#define TSW_SCALING_H

/* How the 640x480 canvas reaches the window (F10 cycles the modes; the
 * remake's own, the original drew in a fixed-size form).  Pure logic,
 * SDL-free, so it can be tested without a window. */

typedef enum {
    SCALE_SHARP = 0,   /* nearest by a whole factor, then linear to fit */
    SCALE_INTEGER,     /* nearest by the largest whole factor that fits */
    SCALE_FIT,         /* linear to the largest size that fits */
    SCALE_COUNT
} ScaleMode;

typedef struct {
    int k;             /* the whole factor of the nearest pass (>= 1) */
    int x, y, w, h;    /* the canvas's place in the window, in pixels */
} ScaleLayout;

/* Where a canvas_w x canvas_h canvas goes in an out_w x out_h window
 * (pixels), centered with black bars and its aspect kept.  For a window
 * smaller than the canvas every mode shrinks to fit (k = 1). */
ScaleLayout scale_layout(ScaleMode mode, int canvas_w, int canvas_h,
                         int out_w, int out_h);

/* "sharp" / "integer" / "fit" (options.ini); NULL for a bad mode. */
const char *scale_mode_name(ScaleMode mode);
/* The mode named `name`, or -1. */
int scale_mode_from_name(const char *name);

#endif
