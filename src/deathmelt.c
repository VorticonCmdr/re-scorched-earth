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
