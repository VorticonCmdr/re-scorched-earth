/* walkline.c -- Bresenham line walker (Ghidra segment 271b).
 *
 *     BCC -c -ml -N -v walkline.c      (-N on; DOS name WALKLINE.C)
 *
 * walk_line (271b:0733) is one function inside segment 271b (the tank-death
 * effects module); reconstructed standalone and compared at its own address.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0733 0xe8 0x0
 */

/* walk_line(x0, y0, x1, y1, fn): step a Bresenham line from (x0,y0) to (x1,y1),
 * calling fn(x, y) at each point; stop early as soon as fn returns 0. */
void walk_line(x0, y0, x1, y1, fn)
int x0, y0, x1, y1;
int (*fn)();
{
    int x, y;               /* [bp-2], [bp-4] : current point */
    int sx, sy;             /* [bp-6], [bp-8] : diagonal step sign */
    int ax, ay;             /* [bp-0xa], [bp-0xc] : major-axis step */
    int ddiag, dstraight;   /* [bp-0xe], [bp-0x10] : error increments */
    int d;                  /* [bp-0x12] : decision variable */
    int i;                  /* [bp-0x14] : step counter */
    register int dy, dx;    /* si, di : |delta|, major in dx after the swap */

    x = x0;
    y = y0;
    dx = x1 - x0;
    dy = y1 - y0;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else
        sy = 1;
    if (dx < dy) {
        int t;              /* [bp-0x16] : block-scope swap temp */
        t = dx;
        dx = dy;
        dy = t;
        ax = 0;
        ay = sy;
    } else {
        ax = sx;
        ay = 0;
    }
    d = dy + dy - dx;
    dstraight = dy + dy;
    ddiag = dy + dy - dx - dx;
    for (i = 0; i <= dx; i++) {
        if ((*fn)(x, y) == 0)
            return;
        if (d < 0) {
            x += ax;
            y += ay;
            d += dstraight;
        } else {
            x += sx;
            y += sy;
            d += ddiag;
        }
    }
    return;
}
