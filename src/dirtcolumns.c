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
extern int   g_field_left;      /* 0xef42 */
extern int   g_field_right;     /* 0xef3c */
extern int   g_dirt_min_x;      /* 0x5174 */
extern int   g_dirt_max_x;      /* 0x5176 */
extern int   g_wall_type;       /* 0x5154 */

extern void *malloc(unsigned size);
extern void  compute_arc(int x, int a, int r, int b, int *lo, int *hi);  /* 0x3dcc:00a1 */
extern void  mark_dirt_columns(int a, int b);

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

/* mark_dirt_radius (262c:0078): mark the columns a circle of the given radius
 * around x touches so their dirt can fall; wraps across the field when the wall
 * type is 1 (wrap-around). */
void mark_dirt_radius(x, radius)
int x, radius;
{
    int v2, v4, v6;

    compute_arc(x, 0, radius, 0, &v2, &v6);
    compute_arc(x, 0, -radius, 0, &v4, &v6);
    mark_dirt_columns(v4 - 1, v2 + 1);
    if (g_wall_type == 1)
        if (v4 < g_field_left || v2 > g_field_right)
            mark_dirt_columns(g_field_right, g_field_left);
    return;
}

/* mark_dirt_columns (262c:0104): widen the dirty column range [min,max] to
 * include [a,b], clipped to the playing field. */
void mark_dirt_columns(a, b)
int a, b;
{
    if (b < g_field_left || a > g_field_right)
        return;
    if (g_dirt_min_x > a)
        g_dirt_min_x = a;
    if (g_dirt_max_x < b)
        g_dirt_max_x = b;
}
