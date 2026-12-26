/* deathmelt.c -- the "tank sinks into glowing ground" death effect
 * (Ghidra segment 352c).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v deathmelt.c     (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: melt_pixel, melt_remove_dirt.
 */

extern int (*g_get_pixel)(int x, int y);             /* 0xeef8: pixel reader */
extern int (*g_put_pixel)(int x, int y, int color);  /* 0xeef4: pixel driver */
extern int random_below(int n);                      /* 0x2bf9:048b */
extern void draw_sky_pixel(int x, int y);            /* 0x32c2:1519 */

/* palette drivers (far function pointers) */
extern void (*g_palette_set_entry)(int idx, int r, int g, int b); /* 0xef08 */
extern void (*g_palette_upload)(int first, int count);            /* 0xeefc */
extern void (*g_palette_read)(int first, int count);              /* 0xef00 */
extern void (*g_palette_rotate)(int first, int count);            /* 0xef04 */

extern int g_dirt_red;        /* 0xdd4c */
extern int g_dirt_green;      /* 0xdd4e */
extern int g_dirt_blue;       /* 0xdd50 */
extern int g_field_bottom;    /* 0xef38 */
extern int g_field_top;       /* 0xef40 */
extern int cfg_sound;         /* 0xef46 */

/* drawing + speaker_tone_on helpers (external modules; masked relocations) */
extern void draw_barrel_line(int x, int y, int a, int b, int c, int d); /* 0x3912:08d5 */
extern void draw_tank(struct player far *p, int b, int c);       /* 0x3912:0007 */
extern void erase_tank(struct player far *p);                    /* 0x3912:015d */
extern void speaker_tone_on(int freq);                                           /* 0x4571:0111 */
extern void speaker_off(void);                                             /* 0x4571:0168 */
extern void mark_dirt_columns(int x0, int x1);                             /* 0x162c:0104 */

/* the dying tank's record (only the fields this effect reads) */
struct player {
    char _p00[4];
    int  f04;               /* +0x04 */
    int  f06;               /* +0x06 */
    char _p08[0x0e - 0x08];
    int  x;                 /* +0x0e */
    int  y;                 /* +0x10 */
    int  f12;               /* +0x12 */
    int  f14;               /* +0x14 */
    char _p16[0x1a - 0x16];
    int  f1a;               /* +0x1a */
    char _p1c[0x94 - 0x1c];
    int  f94;               /* +0x94 */
};

/* melt_pixel (352c:0003): if (x,y) holds a dirt or tank pixel (anything not
 * sky, i.e. colour <= 0x69), recolour it to one of the five glowing colours
 * 0xaa..0xae. */
melt_pixel(x, y)
int x, y;
{
    int c;

    c = (*g_get_pixel)(x, y);
    if (c > 0x69)
        return;
    (*g_put_pixel)(x, y, random_below(5) + 0xaa);
}

/* melt_remove_dirt (352c:0047): clear a short horizontal run of dirt pixels on
 * row y starting from column x.  n = random_below(9) - 4 is the run length;
 * bug: when n is negative the loop runs zero times, so dirt only ever melts
 * to the right. */
melt_remove_dirt(x, y)
int x, y;
{
    int n;
    register int xx;

    n = random_below(9) - 4;
    if (n < 0) {
        for (xx = x; xx >= x - n; xx--)
            if ((unsigned)(*g_get_pixel)(xx, y) < 0x69)
                draw_sky_pixel(xx, y);
    } else {
        for (xx = x; xx <= x + n; xx++)
            if ((unsigned)(*g_get_pixel)(xx, y) < 0x69)
                draw_sky_pixel(xx, y);
    }
}

/* death_melt (352c:00c9): the "sink into glowing ground" death effect.  Builds
 * a glowing-ember palette ramp from the dirt colour, drops a light beam, sinks
 * the tank one row at a time while scattering ember pixels, then showers
 * falling sparks with a rising tone, and finally restores the sky. */
void death_melt(p)
struct player far *p;
{
    int px;        /* bp-2  */
    int range;     /* bp-4  */
    int bottom;    /* bp-6  */
    int freq;      /* bp-8  */
    int flag;      /* bp-0xa */
    int color;     /* bp-0xc */
    register int si;
    register int di;

    for (si = 0; si < 5; si++)
        (*g_palette_set_entry)(si,
            ((si + 1) * 0x3f + (4 - si) * g_dirt_red) / 5,
            ((si + 1) * 0x14 + (4 - si) * g_dirt_green) / 5,
            ((si + 1) * 0x14 + (4 - si) * g_dirt_blue) / 5);
    for (si = 0; si < 0xa; si++)
        (*g_palette_set_entry)(si + 5, 0x3f - si * 5, 0x3f - si * 5, 0x3f);
    (*g_palette_set_entry)(0xf, 0x3f, 0x3f, 0xa);
    (*g_palette_set_entry)(0x10, 0x3f, 0x2b, 0xa);
    (*g_palette_set_entry)(0x11, 0x35, 0x35, 0xa);
    (*g_palette_set_entry)(0x12, 0x3f, 0x3f, 0x1e);
    (*g_palette_set_entry)(0x13, 0x3f, 0x3f, 0xa);
    (*g_palette_set_entry)(0x14, 0x3f, 0x3f, 0xa);
    (*g_palette_upload)(0xaa, 0x15);

    range = g_field_bottom - p->y;
    if (range > 0xa)
        range -= 5;
    bottom = random_below(range) + p->y + 5;
    if (bottom > g_field_bottom)
        bottom = g_field_bottom - 5;
    if (p->y > bottom)
        bottom = g_field_bottom - 5;

    draw_barrel_line(p->f94 * p->f04 + p->x, p->y + p->f06,
                    p->f12, p->f14, p->f1a + 4, 0x78);

    di = 0;
    flag = 0;
    while (p->y <= bottom) {
        if (cfg_sound != 0) {
            if (di == 0)
                speaker_tone_on(0x1388);
            else if (di == 0x3c)
                speaker_tone_on(0x12c);
            else if (di > 0x77)
                di = -1;
            di++;
        }
        si = random_below(0x13);
        if (si == 0) {
            if (flag == 1) {
                draw_tank(p, 0, 1);
                p->y++;
                draw_tank(p, 0, 0);
                melt_remove_dirt(p->x, p->y);
                for (si = -6; si < 6; si++)
                    melt_pixel(p->x + si, p->y + 2);
                for (si = -4; si < 4; si++)
                    melt_pixel(p->x + si, p->y + 3);
                flag = 0;
            } else {
                flag = 1;
            }
        } else {
            if (si >= -1 && si <= 1)
                melt_pixel(random_below(0x19) + p->x - 12, p->y);
            melt_pixel(p->x + si - 9, p->y + (si & 1));
        }
    }

    if (cfg_sound != 0) {
        speaker_tone_on(0x1388);
        freq = 0x1388;
    }
    for (si = 0; si < 6; si++) {
        for (di = bottom; di > g_field_top; di--) {
            if ((unsigned)(*g_get_pixel)(p->x + si, di) > 0x69)
                (*g_put_pixel)(p->x + si, di, si + 0xaf);
            if (si != 0) {
                if ((unsigned)(*g_get_pixel)(p->x - si, di) > 0x69)
                    (*g_put_pixel)(p->x - si, di, si + 0xaf);
            }
        }
    }
    erase_tank(p);

    range = bottom - g_field_top - 5;
    (*g_palette_read)(0xaf, 0xa);
    for (si = 0; si < 0xc8; si++) {
        freq += 0xa;
        if (freq > 0x3a98)
            freq = 0x3a98;
        if (cfg_sound != 0)
            speaker_tone_on(freq);
        (*g_palette_rotate)(0xaf, 0xa);
        px = random_below(0x15) + p->x - 10;
        di = random_below(range) + g_field_top + 5;
        color = random_below(6) + 0xb9;
        (*g_put_pixel)(px, di, color);
    }

    if (cfg_sound != 0)
        speaker_off();
    for (di = g_field_bottom; di >= g_field_top; di--) {
        for (si = p->x - 15; si <= p->x + 15; si++) {
            color = (*g_get_pixel)(si, di);
            if (color >= 0xaa)
                draw_sky_pixel(si, di);
        }
    }
    return mark_dirt_columns(p->x - 15, p->x + 15);
}
