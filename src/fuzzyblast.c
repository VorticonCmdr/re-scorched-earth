/* fuzzyblast.c -- draw a fuzzy (dithered grey) explosion disc (segment 4451).
 *
 *     BCC -c -ml -N -v fuzzyblast.c    (-N ON)
 *
 * fuzzy_blast_disc (4451:000f): optional sound, then draw concentric rings
 * colouring 0xdc down toward 0xc9 as the radius grows, update the blast
 * bounding box, and settle the dirt columns.
 */

extern void draw_ring();            /* 0x3c70:0590 (x,y,r,c_in,0xf0,c_out) */
extern int  random_below();         /* 0x2bf9:048b */
extern void start_tone();           /* 0:a281 */
extern void compute_arc();          /* 0x3dcc:00a1 */
extern void settle_dirt_columns();  /* 0x162c:0078 */

extern void draw_sky_pixel();       /* 0x32c2:1519 (x,y) */

extern int g_sound_on;      /* 0xef46 */
extern int g_blast_xmin;    /* 0xecc0 */
extern int g_blast_ymin;    /* 0xecc2 */
extern int g_blast_xmax;    /* 0xecc4 */
extern int g_blast_ymax;    /* 0xecc6 */
extern int g_field_left;    /* 0xef42 */
extern int g_field_right;   /* 0xef3c */
extern int g_wrap_mode;     /* 0x510e */
extern int (*g_get_pixel)();/* 0xeef8 (x,y)->colour */

fuzzy_blast_disc(x, y, r)
int x, y, r;
{
    int color;              /* [bp-2] */
    int bx;                 /* [bp-4] */
    int by;                 /* [bp-6] */
    int i;                  /* di */

    if (g_sound_on)
        start_tone(random_below(0x32));
    for (i = 1; i <= r; i++) {
        color = 0xdc - i * 0x14 / r;
        draw_ring(x, y, i, color + 1, 0xf0, color);
    }
    compute_arc(x, y, r, r, &bx, &by);
    if (bx > g_blast_xmax)
        g_blast_xmax = bx;
    if (by > g_blast_ymax)
        g_blast_ymax = by;
    compute_arc(x, y, -r, -r, &bx, &by);
    if (bx < g_blast_xmin)
        g_blast_xmin = bx;
    if (by < g_blast_ymin)
        g_blast_ymin = by;
    settle_dirt_columns(x, r);
}

/* fuzzy_blast_erase (4451:00f5): erase one fuzzy pixel at (blast origin + x, y),
 * wrapping the x coordinate across the field edges when wrap mode is on. */
void fuzzy_blast_erase(x, y)
int x, y;
{
    int c;                  /* [bp-2] */
    int sx;                 /* si */
    int sy;                 /* di */

    sx = g_blast_xmin + x;
    sy = g_blast_ymin + y;
    if (sx < g_field_left || sx > g_field_right) {
        if (g_wrap_mode == 0)
            return;
        if (sx < g_field_left)
            sx = g_field_right - (g_field_left - sx - 1);
        else
            sx = sx - g_field_right + g_field_left - 1;
    }
    c = (*g_get_pixel)(sx, sy);
    if (c >= 0xaa)
        draw_sky_pixel(sx, sy);
}
