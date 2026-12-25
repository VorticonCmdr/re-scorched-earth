/* walkline.c -- Bresenham line walker (Ghidra segment 271b).
 *
 *     BCC -c -ml -N -v walkline.c      (-N on; DOS name WALKLINE.C)
 *
 * Segment 271b is the tank-death effects module.  Reconstructed here, in
 * segment order: death_siren (03b5), static_ball_pixel (0427),
 * static_ball_mirror (04a3), static_ball_erase_pixel (050e), walk_line (0733).
 * Gaps (tank_dies 0005, death_static_ball 0543, tank_fly_apart 081b, ...) are not
 * yet done, so the later functions' OBJ offsets carry those gaps.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:03b5 0x72 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0427 0x7c 0x72
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:04a3 0x6b 0xee
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:050e 0x35 0x159
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0733 0xe8 0x18e
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:081b 0x69 0x276
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0884 0x59 0x2df
 */

extern int   cfg_sound;             /* 0xef46 */
extern int   (*g_palette_set_block)();  /* 0xef00 : (first, count) */
extern void  sound();               /* 0:a281 */
extern void  delay();               /* 0:9af6 */
extern void  nosound();             /* 4571:0168 */
extern int   g_field_left;          /* 0xef42 */
extern int   g_field_right;         /* 0xef3c */
extern int   g_field_top;           /* 0xef40 */
extern int   g_field_bottom;        /* 0xef38 */
extern int   g_walls_wrap;          /* 0x510e : 1 for Wrap-around walls */
extern int   g_ball_cx;             /* 0xce34 : static-ball centre x */
extern int   g_ball_cy;             /* 0xce36 : static-ball centre y */
extern int   g_ball_color;          /* 0xce38 : the ball's pixel colour */
extern int   random_below();        /* 2bf9:048b */
extern int   (*g_get_pixel)();      /* 0xeef8 */
extern void  (*g_put_pixel)();      /* 0xeef4 */
extern void  restore_sky_pixel();   /* 32c2:1519 */
extern int   (*g_palette_rotate)();  /* 0xef04 : (first, count) */
extern void  set_player_palette();   /* 3014:19e5 */
extern unsigned char *grab_tank_pixels();  /* 39d4:0177 : (p, &count) -> far buf */
extern void  scatter_tank_pixels();  /* 27d2:0392 : (x, y, buf, count, 0) */
extern void  crumble_pixels();       /* 27d2:004a : (x, y, buf, count) */
extern void  free();                 /* 0:164f */

struct player {
    char _a[0x0e];
    int  x;             /* +0x0e */
    int  y;             /* +0x10 */
};

/* death_siren (271b:03b5): cycle the dying tank's eight colours 40 times with a
 * rising 1000..4000 Hz tone (or a short delay when sound is off). */
void death_siren(color)
int color;
{
    int c;
    int freq;
    int i;

    freq = 1000;
    for (i = 0; i < 40; i++) {
        freq += 200;
        if (freq > 4000)
            freq = 1000;
        c = color;
        (*g_palette_set_block)(c, 8);
        (*g_palette_rotate)(c, 8);
        if (cfg_sound)
            sound(freq);
        else
            delay(5);
    }
    if (cfg_sound)
        nosound();
    return;
}

/* static_ball_pixel (271b:0427): plot one crackle pixel (1 time in 4), following
 * wrap-around walls, clipped to the playing field. */
void static_ball_pixel(x, y)
int x, y;
{
    if (y < g_field_top || y > g_field_bottom)
        return;
    if (x < g_field_left || x > g_field_right) {
        if (g_walls_wrap == 0)
            return;
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
    }
    if (random_below(4) == 2)
        (*g_put_pixel)(x, y, g_ball_color);
    return;
}

/* static_ball_mirror (271b:04a3): walk_line callback -- plot the point in all four
 * quadrants around the ball centre. */
int static_ball_mirror(x, y)
int x, y;
{
    static_ball_pixel(g_ball_cx + x, g_ball_cy + y);
    static_ball_pixel(g_ball_cx + x, g_ball_cy - y);
    static_ball_pixel(g_ball_cx - x, g_ball_cy + y);
    static_ball_pixel(g_ball_cx - x, g_ball_cy - y);
    return 1;
}

/* static_ball_erase_pixel (271b:050e): walk-disc callback -- turn the ball's
 * colour back into sky. */
void static_ball_erase_pixel(x, y)
int x, y;
{
    if ((*g_get_pixel)(x, y) == g_ball_color)
        restore_sky_pixel(x, y);
    return;
}

/* walk_line(x0, y0, x1, y1, fn): step a Bresenham line from (x0,y0) to (x1,y1),
 * calling fn(x, y) at each point; stop early as soon as fn returns 0. */
void walk_line(x0, y0, x1, y1, fn)
int x0, y0, x1, y1;
int (*fn)();
{
    int x, y;               /* [bp-2], [bp-4] : current point */
    int sx, sy;             /* [bp-6], [bp-8] : diagonal step sign */
    int ax, ay;             /* [bp-0xa], [bp-0xc] : major-axis step */
    int ddiag, dstraight;   /* [bp-0xe], [bp-0x10] : error increments */
    int d;                  /* [bp-0x12] : decision variable */
    int i;                  /* [bp-0x14] : step counter */
    register int dy, dx;    /* si, di : |delta|, major in dx after the swap */

    x = x0;
    y = y0;
    dx = x1 - x0;
    dy = y1 - y0;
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
        int t;              /* [bp-0x16] : block-scope swap temp */
        t = dx;
        dx = dy;
        dy = t;
        ax = 0;
        ay = sy;
    } else {
        ax = sx;
        ay = 0;
    }
    d = dy + dy - dx;
    dstraight = dy + dy;
    ddiag = dy + dy - dx - dx;
    for (i = 0; i <= dx; i++) {
        if ((*fn)(x, y) == 0)
            return;
        if (d < 0) {
            x += ax;
            y += ay;
            d += dstraight;
        } else {
            x += sx;
            y += sy;
            d += ddiag;
        }
    }
    return;
}

/* tank_fly_apart (271b:081b): death effect / Mass Kill -- grab the tank's pixels
 * and scatter them off the field, then free the buffer. */
void tank_fly_apart(p)
struct player *p;
{
    int count;
    unsigned char *pixels;

    set_player_palette(p);
    pixels = grab_tank_pixels(p, &count);
    scatter_tank_pixels(p->x, p->y, pixels, count, 0);
    free(pixels);
    return;
}

/* tank_crumble (271b:0884): like tank_fly_apart, but the pixels trickle down into
 * a heap (unused in the shipped game). */
void tank_crumble(p)
struct player *p;
{
    int count;
    unsigned char *pixels;

    pixels = grab_tank_pixels(p, &count);
    crumble_pixels(p->x, p->y, pixels, count);
    free(pixels);
    return;
}
