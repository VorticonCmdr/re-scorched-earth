/* sell.c -- the shop "sell" price (Ghidra segment 40f5).
 *
 *     BCC -c -ml -N -v sell.c           (-N ON)
 *
 * price * quantity * factor / bundle_size, as a whole number.
 * factor is 0.8 normally, 0.65 once FREE_MARKET is on.
 */

typedef struct {
    char    _a[6];          /* +0x00 */
    int     bundle_size;    /* +0x06 */
    char    _b[0x1a - 0x08];/* +0x08 */
    long    price;          /* +0x1a */
    char    _c[0x34 - 0x1e];/* +0x1e; sizeof == 0x34 */
} Weapon;

extern Weapon  g_weapons[];         /* 0x11f6 */
extern int     cfg_free_market;     /* 0x514a */
extern int     g_sell_quantity;     /* 0xec6e */
extern int     g_sell_item;         /* 0xec76 */
extern double  g_sell_factor;       /* 0x613c: 0.8 -> 0.65 under FREE_MARKET */
extern double  g_sell_factor_free;  /* 0x6144: 0.65 */

/* sell_offer (40f5:0005): cash the player is offered for the sell panel's lot. */
long sell_offer()
{
    if (cfg_free_market)
        g_sell_factor = g_sell_factor_free;
    return (long)((double)((long)g_sell_quantity * g_weapons[g_sell_item].price)
                  * g_sell_factor
                  / g_weapons[g_sell_item].bundle_size);
}
