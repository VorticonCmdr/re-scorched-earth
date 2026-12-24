/* dissolve.c -- the dissolve screen transition (Ghidra segment 265a).
 *
 *     BCC -c -ml -N dissolve.c      (-N on)
 */

/* dissolve_bit_width (265a:0005): number of bits needed to hold x. */
unsigned dissolve_bit_width(x)
unsigned x;
{
    unsigned n;

    n = 0;
    while (x) {
        x >>= 1;
        n++;
    }
    return n;
}
