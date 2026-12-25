/* initgfx.c -- install the active graphics-mode driver (Ghidra segment 4ea1).
 *
 *     BCC -c -ml -v initgfx.c          (-N off: no stack check)
 *
 * init_graphics (4ea1:0003, len 0x195, myoff 0):
 *   Clamp the selected mode index, point at g_graphics_modes[index] (stride
 *   0x44), copy its 11 driver far-pointers into the live g_driver[] vector,
 *   call the mode's own init, hand its aspect to fg_set_aspect, then derive the
 *   screen/field extents, the aspect class, and the two scaled FP constants.
 *   A masked-relocations data-mover (DGROUP offsets, the fg_* call targets and
 *   the FP memory operands are all masked).
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/INITGFX.OBJ INITGFX_TEXT 4ea1:0003 0x195 0x0
 */

#include <dos.h>

typedef void (far *farfn)();

struct gmode {
    char far *name;         /* +0x00 */
    int    width;           /* +0x04 */
    int    height;          /* +0x06 */
    int    field8;          /* +0x08 */
    double aspect;          /* +0x0a */
    farfn  init;            /* +0x12 */
    farfn  fn[11];          /* +0x16 .. +0x41 */
    int    _tail;           /* +0x42 -> stride 0x44 */
};

extern struct gmode g_graphics_modes[];     /* 0x6b66, stride 0x44 */
extern int    g_mode_index;                 /* 0x6e26 */
extern int    g_mode_count;                 /* 0x6dca */
extern farfn  g_driver[11];                 /* 0xeef4 */

extern int    g_screen_xmax;                /* 0xef3e */
extern int    g_screen_ymax;                /* 0xef3a */
extern int    g_field_xmin;                 /* 0xef42 */
extern int    g_field_ymin;                 /* 0xef40 */
extern int    g_field_xmax;                 /* 0xef3c */
extern int    g_field_ymax;                 /* 0xef38 */
extern int    g_aspect_class;               /* 0x6e28 */
extern int    g_mode_field8;                /* 0x6e2c */
extern int    g_gfx_ready;                  /* 0x6ed6 */

extern double g_aspect_threshold;           /* 0x6ed8 */
extern double g_base_a;                     /* 0x6e2e */
extern double g_base_c;                     /* 0x6e46 */
extern double g_pixel_scale;                /* 0x6e5a */
extern double g_scaled_a;                   /* 0x6e36 */
extern double g_scaled_c;                   /* 0x6e4e */

extern void   fg_set_aspect();              /* 0x3dcc:0x19 (double) */

init_graphics()
{
    struct gmode far *m;

    if (g_mode_index < 0 || g_mode_index >= g_mode_count)
        g_mode_index = 0;
    m = &g_graphics_modes[g_mode_index];
    g_driver[0] = m->fn[0];
    g_driver[1] = m->fn[1];
    g_driver[2] = m->fn[2];
    g_driver[3] = m->fn[3];
    g_driver[4] = m->fn[4];
    g_driver[5] = m->fn[5];
    g_driver[6] = m->fn[6];
    g_driver[7] = m->fn[7];
    g_driver[8] = m->fn[8];
    g_driver[9] = m->fn[9];
    g_driver[10] = m->fn[10];
    (*m->init)();
    fg_set_aspect(m->aspect);
    g_screen_xmax = m->width - 1;
    g_screen_ymax = m->height - 1;
    g_aspect_class = (m->aspect < g_aspect_threshold) ? 3 : 2;
    g_mode_field8 = m->field8;
    g_field_xmin = 0;
    g_field_ymin = 0;
    g_field_xmax = g_screen_xmax;
    g_field_ymax = g_screen_ymax;
    g_gfx_ready = 1;
    g_scaled_a = g_base_a * g_pixel_scale;
    g_scaled_c = g_base_c * g_pixel_scale;
    return;
}

extern int    g_draw_color;                 /* 0x6e2a */

/* exit_graphics (4ea1:0198): back to text mode, once. */
void exit_graphics()
{
    if (g_gfx_ready == 0)
        return;
    g_gfx_ready = 0;
    _AX = 3;
    geninterrupt(0x10);
    return;
}

/* draw_line (4ea1:01b3): Bresenham line in the current draw colour. */
void draw_line(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int x, y, sx, sy, mx, my, inc2, inc1, err, i, t;
    register int dx, dy;

    x = x1;
    y = y1;
    dx = x2 - x1;
    dy = y2 - y1;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else
        sy = 1;
    if (dx < dy) {
        t = dx;
        dx = dy;
        dy = t;
        mx = 0;
        my = sy;
    } else {
        mx = sx;
        my = 0;
    }
    err = dy + dy - dx;
    inc1 = dy + dy;
    inc2 = dy + dy - dx - dx;
    for (i = 0; i <= dx; i++) {
        (*g_driver[0])(x, y, g_draw_color);
        if (err < 0) {
            x += mx;
            y += my;
            err += inc1;
        } else {
            x += sx;
            y += sy;
            err += inc2;
        }
    }
    return;
}

/* set_draw_color (4ea1:028f) */
void set_draw_color(color)
int color;
{
    g_draw_color = color;
}

/* slow_hline (4ea1:029a): driver fallback, pixel by pixel. */
void slow_hline(x1, x2, y, color)
int x1, x2, y, color;
{
    register int x;

    for (x = x1; x <= x2; x++)
        (*g_driver[0])(x, y, color);
}

/* slow_vline (4ea1:02ba) */
void slow_vline(x, y1, y2, color)
int x, y1, y2, color;
{
    register int y;

    for (y = y1; y <= y2; y++)
        (*g_driver[0])(x, y, color);
}

/* slow_fill_rect (4ea1:02da): driver fallback, one g_hline per row. */
void slow_fill_rect(x1, y1, x2, y2, color)
int x1, y1, x2, y2, color;
{
    register int y;

    for (y = y1; y <= y2; y++)
        (*g_driver[6])(x1, x2, y, color);
}
