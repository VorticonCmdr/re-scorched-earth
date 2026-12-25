/* intdist.c -- integer distance + the Identify Tank dialog (Ghidra segment 2fa0).
 *
 *     BCC -c -ml -N -v intdist.c        (-N ON)
 *
 * Module functions (seg 2fa0, in order): int_distance (000f), nearest_tank (0091),
 * identify_tank_draw (0123), identify_tank (041d).
 */

struct player {
    char _a[0x0e];
    int  x;                 /* +0x0e */
    int  y;                 /* +0x10 */
    char _b[0xb8];          /* pad to the 0xca record size */
};

extern double sqrt(double x);
extern int next_living_player(); /* 2a16:1648 (int *pos, struct player **out) */

/* int_distance (2fa0:000f): sqrt(dx*dx + dy*dy) rounded to a whole number;
 * 0 when the points coincide. */
int_distance(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    double dx, dy;

    dx = x1 - x2;
    dy = y1 - y2;
    dx = dx * dx + dy * dy;
    if (dx == 0.0)
        return 0;
    return sqrt(dx);
}

/* nearest_tank (2fa0:0091): the living player nearest to (x,y) but closer than
 * maxdist, or null. */
struct player *nearest_tank(x, y, maxdist)
int x, y, maxdist;
{
    int iter;               /* [bp-2] */
    struct player *best;     /* [bp-4]/[bp-6] */
    struct player *p;        /* [bp-8]/[bp-0xa] */
    register int threshold;  /* si */
    register int d;         /* di */

    iter = 0;
    threshold = maxdist;
    best = 0;
    while (next_living_player(&iter, &p)) {
        d = int_distance(x, y, p->x, p->y);
        if (d < threshold) {
            threshold = d;
            best = p;
        }
    }
    return best;
}
