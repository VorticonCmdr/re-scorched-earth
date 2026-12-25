/* market.c -- the second-hand weapons market (Ghidra segment 34e0).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v market.c      (this module HAS the stack check -> -N on)
 *
 * The market state lives in extra fields of the shared g_weapons[] table
 * (DGROUP 0x11f6, stride 0x34): base_qty at +4, a long "demand" at +0x1a, two
 * int terms at +0x1e and +0x22, and two doubles (price term at +0x24, price at
 * +0x2c).  Functions reconstructed so far: reset_market.
 */

struct weapon {
    char     _pad0[4];     /* +0x00 .. +0x03                        */
    unsigned base_qty;     /* +0x04                                 */
    char     _pad1[0x14];  /* +0x06 .. +0x19                        */
    long     demand;       /* +0x1a                                 */
    int      field_1e;     /* +0x1e                                 */
    char     _pad2[2];     /* +0x20 .. +0x21 (available, unused here)*/
    int      field_22;     /* +0x22                                 */
    double   price_term;   /* +0x24                                 */
    double   price;        /* +0x2c                                 */
};

extern struct weapon g_weapons[];   /* 0x11f6 */
extern int g_item_count;            /* 0x1bb6 */

/* reset_market (34e0:000a): clear every item's market state to its defaults.
 * Used when scorch.mkt is missing or invalid, or when FREE_MARKET is off. */
void reset_market(void)
{
    int i;

    for (i = 0; i < g_item_count; i++) {
        g_weapons[i].demand = g_weapons[i].base_qty;
        g_weapons[i].field_1e = 0;
        g_weapons[i].field_22 = 0;
        g_weapons[i].price_term = 0.1;
        g_weapons[i].price = 0.1;
    }
}
