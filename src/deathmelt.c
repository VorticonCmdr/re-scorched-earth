/* deathmelt.c -- the "tank sinks into glowing ground" death effect
 * (Ghidra segment 352c).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v deathmelt.c     (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: melt_pixel.
 */

extern int (*g_get_pixel)(int x, int y);             /* 0xeef8: pixel reader */
extern int (*g_put_pixel)(int x, int y, int color);  /* 0xeef4: pixel driver */
extern int random_below(int n);                      /* 0x2bf9:048b */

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
