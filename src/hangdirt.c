/* hangdirt.c -- find a hanging-dirt column, skipping the cavern ceiling
 * (Ghidra segment 2a1e).
 *
 *     BCC -c -ml -N hangdirt.c      (-N on)
 *
 * Externs: g_field_top 0xef40; g_field_bottom 0xef38; g_is_cavern 0x50d8;
 *          g_get_pixel 0xeef8; find_dirt_gap 2a1e:0059 (same module, forward
 *          call -> expect 1 far-call-opt byte).
 */

extern unsigned g_field_top;        /* 0xef40 */
extern unsigned g_field_bottom;     /* 0xef38 */
extern int g_is_cavern;             /* 0x50d8 */
extern unsigned (*g_get_pixel)();   /* 0xeef8 (unsigned: jb) */
extern int find_dirt_gap();         /* 2a1e:0059 */

/* find_hanging_dirt (2a1e:0007): in a cavern, walk down column x from the
 * field top past the sky ceiling to the first dirt pixel; if that is above
 * the field bottom, scan the column for a dirt run with sky below. */
find_hanging_dirt(x, col)
int x, col;
{
    register unsigned c;
    register unsigned y;

    y = g_field_top;
    if (g_is_cavern) {
        c = (*g_get_pixel)(x, y);
        while (c < 0x69)
            c = (*g_get_pixel)(x, ++y);
        if (y >= g_field_bottom)
            return 0;
    }
    return find_dirt_gap(x, y, col);
    /* byte-exact (1 far-call-opt byte on the find_dirt_gap call). The loop
     * "rotation" I'd mis-parked as a build residual was source shape: the
     * increment lives INSIDE the loop's getpixel call as a pre-increment
     * `getpixel(x, ++y)`, with the first call peeled out before the while.
     * That gives the peeled push si / loop `inc si; mov ax,si; push ax` and
     * the `cmp di` reload. A merged `while((c=getpixel(x,y))<K) y++;` or a
     * split two-call loop both collapse to a tighter shared-push form (47). */
}
