/* intdist.c -- integer distance between two points (Ghidra segment 2fa0).
 *
 *     BCC -c -ml -N -v intdist.c        (-N ON)
 */

extern double sqrt(double x);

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
