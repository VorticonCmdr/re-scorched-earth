/* hangdirt.c -- find a hanging-dirt column, skipping the cavern ceiling
 * (Ghidra segment 2a1e).
 *
 *     BCC -c -ml -N hangdirt.c      (-N on)
 *
 * Functions: find_hanging_dirt, find_dirt_gap.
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

/* find_dirt_gap (2a1e:0059): scan column x downward from row `start` for a dirt
 * run (0x50..0x68) whose bottom pixel is floor (>=0x69); store the run's top
 * row and the floor row in g_dirt_arrays->{top,gap}[col].  Returns 1 if found. */
struct dirt_gap_arrays {
    int far *top;       /* +0 */
    int far *gap;       /* +4 */
};
extern struct dirt_gap_arrays far *g_dirt_arrays;   /* 0xce18 */

find_dirt_gap(x, start, col)
int x, start, col;
{
    int c2;               /* [bp-2] */
    int c;                /* [bp-4] */
    register unsigned si; /* si : current row */
    register unsigned di; /* di : scan row */

    for (si = start; si < g_field_bottom; si++) {
        c = (*g_get_pixel)(x, si);
        if ((c >= 0x50 && c <= 0x68) != 0) {
            for (di = si + 1; di <= g_field_bottom; di++) {
                c2 = (*g_get_pixel)(x, di);
                if (c2 < 0x50 || c2 > 0x68)
                    break;
            }
            if (di <= g_field_bottom && (unsigned)c2 >= 0x69) {
                g_dirt_arrays->top[col] = si;
                g_dirt_arrays->gap[col] = di;
                return 1;
            }
            si = di;
        }
    }
    return 0;
}
