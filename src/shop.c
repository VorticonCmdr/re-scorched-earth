/* shop.c -- the between-rounds shop (Ghidra segment 1dbc).
 *
 *     BCC -c -ml -N -v shop.c        (-N ON: has the stack-check prologue)
 *
 * Module (seg 1dbc) function list / boundaries:
 *   1dbc:0002 shop_draw_cursor   (leading, this file; len 0xcb)
 *   1dbc:00cd double_power_int
 *   1dbc:0105 auto_defense_price
 *   ... (34 functions in all)
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/SHOP.OBJ SHOP_TEXT 1dbc:0002 0xcb 0x0
 */

/* Per-row screen coordinates of the shop list, stride 4, indexed by row. */
struct shop_coord {
    int y;                          /* +0x00 (0xcac6) */
    int x;                          /* +0x02 (0xcac8) */
};
extern struct shop_coord g_shop_coords[];   /* 0xcac6 */

/* Shop item (weapon) record, stride 0x34; only the price is needed here. */
struct weapon {
    char _pad0[4];
    unsigned price;                 /* +0x04 */
    char _pad6[0x34 - 6];
};
extern struct weapon g_weapons[];   /* 0x11f6 */

extern double cfg_interest_rate;    /* 0x5190 */
extern int    cfg_maxrounds;        /* 0x5160 */
extern int    g_round;              /* 0xe342 */
extern int    g_item_auto_defense;  /* 0xd562 */

extern void   draw_line(int y1, int x1, int y2, int x2);  /* 3ea1:01b3 */
extern double double_power_int();   /* forward (defined below) */

/* shop_draw_cursor (1dbc:0002): the little three-pixel wedge drawn to the side
 * of shop row n, in whatever colour is current. */
void shop_draw_cursor(n)
register int n;
{
    draw_line(g_shop_coords[n].y - 4, g_shop_coords[n].x + 6,
              g_shop_coords[n].y - 4, g_shop_coords[n].x + 6);
    draw_line(g_shop_coords[n].y - 5, g_shop_coords[n].x + 5,
              g_shop_coords[n].y - 5, g_shop_coords[n].x + 7);
    return draw_line(g_shop_coords[n].y - 6, g_shop_coords[n].x + 4,
                     g_shop_coords[n].y - 6, g_shop_coords[n].x + 8);
}

/* double_power_int (1dbc:00cd): base raised to the n-th power by repeated
 * multiply; used for compound interest (1 + rate)^rounds. */
double double_power_int(base, n)
double base;
int n;
{
    double result;

    result = 1.0;
    while (n > 0) {
        result = base * result;
        n--;
    }
    return result;
}

/* auto_defense_price (1dbc:0105): the Auto Defense price from the interest rate
 * and the rounds that remain; just the base price when the rate is zero. */
long auto_defense_price()
{
    double factor;

    if (cfg_interest_rate == 0.0)
        return g_weapons[g_item_auto_defense].price;
    factor = (1.0 + cfg_interest_rate)
             - 1.0 / double_power_int(1.0 + cfg_interest_rate,
                                      cfg_maxrounds - g_round - 1);
    factor /= cfg_interest_rate;
    return g_weapons[g_item_auto_defense].price * factor;
}
