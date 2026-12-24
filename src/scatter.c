/* scatter.c -- the scatter screen transition (Ghidra segment 2676).
 *
 *     BCC -c -ml -N scatter.c       (-N on)
 */

/* scatter_bit_width (2676:0003): number of bits needed to hold x (signed). */
scatter_bit_width(x)
int x;
{
    int n;

    n = 0;
    while (x) {
        x >>= 1;
        n++;
    }
    return n;
}
