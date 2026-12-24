/* dirtcolumns.c -- falling-dirt column bookkeeping (Ghidra segment 262c).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N dirtcolumns.c   (this module HAS the stack check -> -N on)
 *
 * g_dirt_columns (0xce18) is a far pointer to three far int arrays, one screen
 * width each (top row, sky row, column index), used by drop_dirt.  Functions
 * reconstructed so far: alloc_dirt_columns.
 */

extern int **g_dirt_columns;   /* 0xce18 */
extern int   g_dirt_alloc_flag; /* 0xb26  */
extern int   g_screen_width;    /* 0xef3e */

extern void *malloc(unsigned size);

/* alloc_dirt_columns (262c:000c): allocate the three screen-width int arrays
 * that drop_dirt fills. */
void alloc_dirt_columns(void)
{
    g_dirt_alloc_flag = 0;
    g_dirt_columns = malloc(0xc);
    g_dirt_columns[0] = malloc(g_screen_width * 2);
    g_dirt_columns[1] = malloc(g_screen_width * 2);
    g_dirt_columns[2] = malloc(g_screen_width * 2);
}
