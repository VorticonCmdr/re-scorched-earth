/* disc.c -- growing-disc / ring rasteriser for nuke and plasma blasts
 * (Ghidra segment 4c70).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v disc.c          (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: disc_put_pixel.
 */

extern int (*g_put_pixel)(int x, int y, int color);  /* 0xeef4: pixel driver */
extern int g_disc_color;                             /* 0xee8a */

/* disc_put_pixel (4c70:000a): walk_disc callback -- plot one pixel in the
 * current disc colour. */
disc_put_pixel(x, y)
int x, y;
{
    (*g_put_pixel)(x, y, g_disc_color);
}
