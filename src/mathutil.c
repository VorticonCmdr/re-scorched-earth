/* mathutil.c -- small integer helpers (Ghidra segment 3e76).
 *
 *     BCC -c -ml -N -v mathutil.c      (-N on)
 */

/* max_int (3e76:000c): the larger of two ints. */
max_int(a, b)
int a, b;
{
    if (a > b)
        return a;
    return b;
}
