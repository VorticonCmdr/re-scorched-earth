/* environment.c -- wind, playing field and landscape setup
 * (Ghidra segment 323a).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v environment.c   (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: draw_wind_pixel (byte-exact).
 */

extern int (*g_get_pixel)(int x, int y);             /* 0xeef8: pixel reader */
extern int (*g_put_pixel)(int x, int y, int color);  /* 0xeef4: pixel driver */

/* draw_wind_pixel (323a:0004): draw the wind indicator over the landscape --
 * colour 0x57 where it sits over dirt (0x50..0x68), 0x9a over sky, so the text
 * can later be erased by colour. */
draw_wind_pixel(x, y)
int x, y;
{
    int c;

    c = (*g_get_pixel)(x, y);
    if ((c >= 0x50 && c <= 0x68) != 0)
        (*g_put_pixel)(x, y, 0x57);
    else
        (*g_put_pixel)(x, y, 0x9a);
}
