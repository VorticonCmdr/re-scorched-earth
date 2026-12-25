/* star.c -- set one star bit in the sky bitmap (Ghidra segment 42c2).
 *
 *     BCC -c -ml -N -v star.c          (-N on)
 *
 * sky_mark_star (42c2:0008): a callback that sets the bit for one pixel in
 * the monochrome "sky" bitmap.  The bitmap is an array (indexed by column)
 * of far byte-pointers, one column each; the row selects the byte (row >> 3)
 * and the bit (row & 7).
 */

extern unsigned char far * far *g_sky_bitmap;   /* 0x6246 (far ptr) */
extern int g_star_x;                            /* 0xef42 */
extern int g_star_y;                            /* 0xef40 */

sky_mark_star(dx, dy)
int dx, dy;
{
    int x;
    unsigned char far * far *base;
    int bit;
    unsigned char far *p;
    register int y;

    y = g_star_y + dy;
    x = g_star_x + dx;
    base = g_sky_bitmap;
    bit = y & 7;
    p = base[x] + (y >> 3);
    *p |= 1 << bit;
}
