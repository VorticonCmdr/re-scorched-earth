/* discpix.c -- disc/ring put-pixel callback (Ghidra segment 4c70).
 *
 *     BCC -c -ml -N -v discpix.c       (-N on)
 *
 * disc_put_pixel (4c70:000a, len 0x21, myoff 0):
 *   The pixel callback used while filling a growing disc: plots (x, y) in the
 *   current disc colour (g_disc_color) through the put-pixel function pointer.
 *   void disc_put_pixel(int x, int y)
 *
 * Module 4c70 is the disc/ring rasteriser (18 functions: disc_put_pixel 000a,
 * ring_point 015c, walk_ring 026f, draw_disc_ring 0590, ...); reconstruct ONLY
 * the leading one here.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/DISCPIX.OBJ DISCPIX_TEXT 4c70:000a 0x21 0x0
 */

extern void (*g_put_pixel)();   /* 0xeef4 : (x, y, colour) */
extern int   g_disc_color;      /* 0xee8a */

disc_put_pixel(x, y)
int x;
int y;
{
    (*g_put_pixel)(x, y, g_disc_color);
}
