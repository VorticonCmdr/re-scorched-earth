/* dirtfall.c -- detecting dirt that must fall (Ghidra segment 2a1e).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v dirtfall.c     (this module HAS the stack check -> -N on)
 *
 * Functions in segment order:
 *   find_hanging_dirt (2a1e:0007)
 *   find_dirt_gap     (2a1e:0059)
 *   drop_dirt         (2a1e:0107)   -- large; not reconstructed yet
 *
 * A pixel value of 0x50..0x68 is loose dirt; >= 0x69 is sky.  g_dirt_columns
 * (ce18) is a far pointer to three far int-arrays, screen-width each:
 *   [0] = top row of a hanging dirt run, [1] = the sky row just below it,
 *   [2] = the column index (filled by drop_dirt).
 */

extern int g_field_top;      /* ef40 */
extern int g_field_bottom;   /* ef38 */
extern int g_is_cavern;      /* 50d8: 1 if SKY is Cavern */

extern unsigned (*g_get_pixel)(int x, int y);   /* eef8: driver get-pixel */
extern int **g_dirt_columns;                     /* ce18 */

int find_dirt_gap();   /* defined below; called forward by find_hanging_dirt */

/* find_hanging_dirt (2a1e:0007): for column x, skip the cavern ceiling and then
 * look for a dirt run with sky under it. */
int find_hanging_dirt(int x, int col)
{
    register int y;
    register unsigned p;

    y = g_field_top;
    if (g_is_cavern) {
        for (; (p = (*g_get_pixel)(x, y)) < 0x69; y++)
            ;
        if (y >= g_field_bottom)
            return 0;
    }
    return find_dirt_gap(x, y, col);
}

/* find_dirt_gap (2a1e:0059): scan column x downward from start_y for a run of
 * dirt whose bottom has sky under it; record the run's top and the sky row in
 * g_dirt_columns[0]/[1] at index col and return 1, else return 0. */
int find_dirt_gap(int x, int start_y, int col)
{
    int top_pixel;        /* bp-4 */
    int gap_pixel;        /* bp-2 */
    register int y;       /* si   */
    register int d;       /* di   */

    for (y = start_y; y < g_field_bottom; ) {
        top_pixel = (*g_get_pixel)(x, y);
        if (top_pixel >= 0x50 && top_pixel <= 0x68) {
            for (d = y + 1; d <= g_field_bottom; d++) {
                gap_pixel = (*g_get_pixel)(x, d);
                if (gap_pixel < 0x50 || gap_pixel > 0x68)
                    break;
            }
            if (d <= g_field_bottom && gap_pixel >= 0x69) {
                g_dirt_columns[0][col] = y;
                g_dirt_columns[1][col] = d;
                return 1;
            }
            y = d + 1;
        } else {
            y++;
        }
    }
    return 0;
}
