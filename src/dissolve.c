/* dissolve.c -- the dissolve screen transition (Ghidra segment 265a).
 *
 *     BCC -c -ml -N -v dissolve.c      (-N on)
 */


unsigned long g_lfsr_taps[33] = {       /* 0xb28: XOR taps per LFSR bit-length */
    0, 0, 3, 6, 12, 20, 48, 96, 184, 272, 576, 1280, 3232, 6912, 13568, 24576, 46080L,
    73728L, 132096L, 466944L, 589824L, 1310720L, 3145728L, 4194304L, 14155776L,
    18874368L, 59244544L, 119537664L, 150994944L, 335544320L, 847249408L, 1207959552L,
    2734686208L
};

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

/* dissolve_all (265a:0027): walk a maximal-length 32-bit LFSR over the WxH grid,
 * calling plot(x,y) for every in-range cell (each exactly once), then plot(0,0).
 * The LFSR period covers 2^(xbits+ybits)-1 states; x is the high bits, y the low
 * ybits. */
dissolve_all(width, height, plot)
int width, height;
int (*plot)();
{
    int xbits;            /* [bp-2]  */
    int ybits;            /* [bp-4]  */
    int totbits;          /* [bp-6]  */
    unsigned long taps;   /* [bp-0xa:-8] */
    int shift;            /* [bp-0xc] */
    unsigned mask;        /* [bp-0xe] */
    unsigned long lfsr;   /* [bp-0x12:-0x10] */
    int x;                /* [bp-0x14] */
    int y;                /* [bp-0x16] */

    xbits = dissolve_bit_width(width);
    ybits = dissolve_bit_width(height);
    totbits = xbits + ybits;
    taps = g_lfsr_taps[totbits];
    shift = ybits;
    mask = (1 << ybits) - 1;
    lfsr = 1;
    do {
        x = (int)(lfsr >> shift);
        y = (int)lfsr & mask;
        if (x < width && y < height)
            (*plot)(x, y);
        if (lfsr & 1)
            lfsr = (lfsr >> 1) ^ taps;
        else
            lfsr = lfsr >> 1;
    } while (lfsr != 1);
    (*plot)(0, 0);
}

/* dissolve_some (265a:00fb): like dissolve_all but stop after plotting `count`
 * in-range cells (used to dissolve a screen gradually over several frames). No
 * terminating plot(0,0); the LFSR is assumed long enough to supply `count`. */
dissolve_some(width, height, count, plot)
int width, height, count;
int (*plot)();
{
    int xbits;            /* [bp-2]  */
    int ybits;            /* [bp-4]  */
    int totbits;          /* [bp-6]  */
    unsigned long taps;   /* [bp-0xa:-8] */
    int shift;            /* [bp-0xc] */
    unsigned mask;        /* [bp-0xe] */
    unsigned long lfsr;   /* [bp-0x12:-0x10] */
    int x;                /* [bp-0x14] */
    int y;                /* [bp-0x16] */

    xbits = dissolve_bit_width(width);
    ybits = dissolve_bit_width(height);
    totbits = xbits + ybits;
    taps = g_lfsr_taps[totbits];
    shift = ybits;
    mask = (1 << ybits) - 1;
    lfsr = 1;
    do {
        x = (int)(lfsr >> shift);
        y = (int)lfsr & mask;
        if (x < width && y < height) {
            (*plot)(x, y);
            count--;
        }
        if (lfsr & 1)
            lfsr = (lfsr >> 1) ^ taps;
        else
            lfsr = lfsr >> 1;
    } while (count > 0);
}
