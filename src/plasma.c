/* plasma.c -- allocate a plasma-texture buffer for a weapon blast (segment 3869).
 *
 *     BCC -c -ml -N -v plasma.c        (-N ON)
 *
 * make_plasma_disc (3869:0008): project the bounding box of a disc of radius r
 * around (x,y) with compute_arc, then allocate the texture for that box.
 */

extern void compute_arc();          /* 0x3dcc:00a1 (x,y,dx,dy,&outx,&outy) */
extern int  plasma_alloc_buffer();  /* 3869:0081 (intra-module, forward) */

extern int g_pd_x0;     /* 0xe9c4 */
extern int g_pd_y0;     /* 0xe9c6 */
extern int g_pd_x1;     /* 0xe9c8 */
extern int g_pd_y1;     /* 0xe9ca */
extern int g_pd_w;      /* 0xe9cc */
extern int g_pd_h;      /* 0xe9ce */

make_plasma_disc(x, y, r, which)
int x, y, r, which;
{
    compute_arc(x, y, -r, -r, &g_pd_x0, &g_pd_y0);
    compute_arc(x, y, r, r, &g_pd_x1, &g_pd_y1);
    g_pd_w = g_pd_x1 - g_pd_x0 + 1;
    g_pd_h = g_pd_y1 - g_pd_y0 + 1;
    return plasma_alloc_buffer(g_pd_w, g_pd_h, which);
}
