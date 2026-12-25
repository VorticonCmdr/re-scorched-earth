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

extern int g_sound_on;      /* 0xef46 */
extern int g_blast_xmin;    /* 0xecc0 */
extern int g_blast_ymin;    /* 0xecc2 */
extern int g_blast_xmax;    /* 0xecc4 */
extern int g_blast_ymax;    /* 0xecc6 */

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
