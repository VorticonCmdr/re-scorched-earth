/* plasma.cpp -- plasma textures for weapon blasts (Ghidra segment 3869).
 *
 *     BCC -c -ml -N -v -vi plasma.cpp
 *
 * C++ because abs() is the inline function of the C++ stdlib.h (each use has
 * its own parameter slot in plasma_edge_middle).
 *
 * make_plasma_disc (3869:0008): project the bounding box of a disc of radius r
 * around (x,y) with offset_to_screen, then allocate the texture for that box.
 */

#include <stdlib.h>


unsigned char *g_plasma_texture;        /* 0xe9c0 */
int g_pd_x0;                            /* 0xe9c4 */
int g_pd_y0;                            /* 0xe9c6 */
int g_pd_x1;                            /* 0xe9c8 */
int g_pd_y1;                            /* 0xe9ca */
int g_pd_w;                             /* 0xe9cc */
int g_pd_h;                             /* 0xe9ce */
int g_pd_color;                         /* 0xe9d0: first palette entry */
int g_pd_range;                         /* 0xe9d2: number of values */
extern void (*g_put_pixel)(int x, int y, int color);    /* 0xeef4 */

extern void offset_to_screen(int x, int y, int dx, int dy, int *outx, int *outy);  /* 0x3dcc:00a1 */
extern int  random_below(int n);                        /* 0x2bf9:048b */
extern void set_new_handler(void (*fn)());              /* 0:1c2c */
extern void out_of_memory();                            /* 0x3f15:0004 */
extern void memset(void *p, int c, unsigned n);         /* 0:4d51 */
extern void walk_disc(int x, int y, int r, void (*fn)(int x, int y));   /* 0x3c70:09ca */

unsigned char *make_plasma_texture(int w, int h, int range);
void plasma_subdivide(int x1, int y1, int x2, int y2);
void plasma_edge_middle(int x1, int y1, int mx, int my, int x2, int y2);

#define TEXEL(x, y)  (*(g_plasma_texture + (x) + (y) * g_pd_w))

/* make_plasma_disc (3869:0008) */
unsigned char *make_plasma_disc(int x, int y, int r, int range)
{
    offset_to_screen(x, y, -r, -r, &g_pd_x0, &g_pd_y0);
    offset_to_screen(x, y, r, r, &g_pd_x1, &g_pd_y1);
    g_pd_w = g_pd_x1 - g_pd_x0 + 1;
    g_pd_h = g_pd_y1 - g_pd_y0 + 1;
    return make_plasma_texture(g_pd_w, g_pd_h, range);
}

/* make_plasma_texture (3869:0081): random corners, then subdivide.  Returns 0
 * if the texture is over 64K or there is no memory. */
unsigned char *make_plasma_texture(int w, int h, int range)
{
    long size;

    size = (long)w * h;
    if (size > 0xffffL)
        return 0;
    g_pd_w = w;
    g_pd_h = h;
    g_pd_range = range;
    set_new_handler(0);
    g_plasma_texture = new unsigned char[size];
    set_new_handler(out_of_memory);
    if (g_plasma_texture == 0)
        return 0;
    memset(g_plasma_texture, 0, size);
    TEXEL(0, 0) = random_below(range);
    TEXEL(g_pd_w - 1, 0) = random_below(range);
    TEXEL(0, g_pd_h - 1) = random_below(range);
    TEXEL(g_pd_w - 1, g_pd_h - 1) = random_below(range);
    plasma_subdivide(0, 0, g_pd_w - 1, g_pd_h - 1);
    return g_plasma_texture;
}

/* plasma_disc_pixel (3869:01a0): walk_disc callback */
void plasma_disc_pixel(int x, int y)
{
    (*g_put_pixel)(x, y, TEXEL(x - g_pd_x0, y - g_pd_y0) + g_pd_color);
}

/* draw_plasma_disc (3869:01e5) */
void draw_plasma_disc(int x, int y, int r, int color, unsigned char *texture)
{
    offset_to_screen(x, y, -r, -r, &g_pd_x0, &g_pd_y0);
    offset_to_screen(x, y, r, r, &g_pd_x1, &g_pd_y1);
    g_pd_w = g_pd_x1 - g_pd_x0 + 1;
    g_pd_color = color;
    g_plasma_texture = texture;
    walk_disc(x, y, r, plasma_disc_pixel);
    return;
}

/* plasma_subdivide (3869:0266): edge middles, centre, then the four quarters */
void plasma_subdivide(int x1, int y1, int x2, int y2)
{
    int mx, my, v;

    if (x2 - x1 < 2 && y2 - y1 < 2)
        return;
    mx = (x1 + x2) >> 1;
    my = (y1 + y2) >> 1;
    plasma_edge_middle(x1, y1, mx, y1, x2, y1);
    plasma_edge_middle(x2, y1, x2, my, x2, y2);
    plasma_edge_middle(x1, y2, mx, y2, x2, y2);
    plasma_edge_middle(x1, y1, x1, my, x1, y2);
    v = (TEXEL(x1, y1) + TEXEL(x2, y1) + TEXEL(x2, y2) + TEXEL(x1, y2) + 2) >> 2;
    TEXEL(mx, my) = v;
    plasma_subdivide(x1, y1, mx, my);
    plasma_subdivide(mx, y1, x2, my);
    plasma_subdivide(mx, my, x2, y2);
    plasma_subdivide(x1, my, mx, y2);
    return;
}

/* plasma_edge_middle (3869:03c1): average of the ends, plus or minus up to
 * the length of the edge; points already set are left alone. */
void plasma_edge_middle(int x1, int y1, int mx, int my, int x2, int y2)
{
    long v;

    if (TEXEL(mx, my) != 0)
        return;
    v = abs(x1 - x2) + abs(y1 - y2);
    v = random_below((int)v * 2) - v;
    v += (TEXEL(x1, y1) + TEXEL(x2, y2) + 1) >> 1;
    if (v < 0)
        v = 0;
    else if (g_pd_range <= v)
        v = g_pd_range - 1;
    TEXEL(mx, my) = v;
    return;
}
