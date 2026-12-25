/* uidisc.c -- disc/ring rasteriser for menu elements, no wrap-around
 * (Ghidra segment 4dcc).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v uidisc.c           (this module has NO stack check -> -N off)
 *
 * Functions reconstructed so far: ui_disc_put_pixel.
 */

extern int (*g_put_pixel)(int x, int y, int color);  /* 0xeef4: pixel driver */
extern int g_ui_disc_color;                          /* 0xeea0 */

/* ui_disc_put_pixel (4dcc:0003): ui_walk_disc callback -- plot one pixel in the
 * current UI disc colour. */
ui_disc_put_pixel(x, y)
int x, y;
{
    (*g_put_pixel)(x, y, g_ui_disc_color);
}
