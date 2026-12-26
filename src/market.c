/* market.c -- the second-hand weapons market (Ghidra segment 34e0).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v market.c      (this module HAS the stack check -> -N on)
 *
 * The market state lives in extra fields of the shared g_weapons[] table
 * (DGROUP 0x11f6, stride 0x34): base_qty at +4, a long "demand" at +0x1a, two
 * int terms at +0x1e and +0x22, and two doubles (price term at +0x24, price at
 * +0x2c).  MODULE COMPLETE 4/4: reset_market, load_market, save_market,
 * update_market -- all byte-exact (-ml -N -v).
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MARKET.OBJ MARKET_TEXT 34e0:000a 0x69  0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MARKET.OBJ MARKET_TEXT 34e0:0073 0x1df 0x69
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MARKET.OBJ MARKET_TEXT 34e0:0252 0x10c 0x248
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MARKET.OBJ MARKET_TEXT 34e0:035e 0x165 0x354
 */

#include <stdio.h>

struct weapon {
    char     _pad0[4];     /* +0x00 .. +0x03                        */
    unsigned base_qty;     /* +0x04                                 */
    char     _pad1[0x14];  /* +0x06 .. +0x19                        */
    long     demand;       /* +0x1a                                 */
    int      field_1e;     /* +0x1e                                 */
    int      available;    /* +0x20 (non-zero when the item is on sale) */
    int      field_22;     /* +0x22                                 */
    double   price_term;   /* +0x24                                 */
    double   price;        /* +0x2c                                 */
};

extern struct weapon g_weapons[];   /* 0x11f6 */
extern int g_item_count;            /* 0x1bb6 */
extern int cfg_free_market;           /* 0x514a */
extern int cfg_maxplayers;          /* 0x50d4 */
extern double g_market_smooth;      /* 0x5260 (0.7): exponential-smoothing factor */
extern float  g_market_scale;       /* 0x5298 (10.0): demand-ratio divisor */
extern double cfg_interest_rate;    /* 0x5190 (0.05): INTEREST_RATE */

extern int unlink(const char *name);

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

/* load_market (34e0:0073): read scorch.mkt into the market state.  Falls back to
 * reset_market when FREE_MARKET is off, the file is missing, or it is invalid. */
void load_market(void)
{
    FILE *fp;
    int   version;
    int   count;
    int   i;

    if (cfg_free_market == 0) {
        reset_market();
        return;
    }
    fp = fopen("scorch.mkt", "rb");
    if (fp == 0) {
        reset_market();
        return;
    }
    fread(&version, 2, 1, fp);
    fread(&count, 2, 1, fp);
    if (version != 2 || count != g_item_count) {
        fclose(fp);
        reset_market();
        return;
    }
    for (i = 0; i < g_item_count; i++) {
        fread(&g_weapons[i].demand, 4, 1, fp);
        if ((double)g_weapons[i].demand < (double)g_weapons[i].base_qty * 0.1)
            g_weapons[i].demand = g_weapons[i].base_qty;
        if (g_weapons[i].demand > (long)g_weapons[i].base_qty * 100L)
            g_weapons[i].demand = g_weapons[i].base_qty;
        g_weapons[i].field_1e = 0;
        fread(&g_weapons[i].field_22, 2, 1, fp);
        if (g_weapons[i].field_22 <= 0)
            g_weapons[i].field_22 = 0;
        fread(&g_weapons[i].price_term, 8, 1, fp);
        fread(&g_weapons[i].price, 8, 1, fp);
    }
    fclose(fp);
}

/* save_market (34e0:0252): write the market state to scorch.mkt (append after
 * removing the old file).  Returns 1 unless the file cannot be opened. */
int save_market(void)
{
    FILE *fp;
    int   version;
    int   i;

    version = 2;
    if (cfg_free_market == 0)
        return 1;
    unlink("scorch.mkt");
    fp = fopen("scorch.mkt", "ab");
    if (fp == 0)
        return 0;
    fwrite(&version, 2, 1, fp);
    fwrite(&g_item_count, 2, 1, fp);
    for (i = 0; i < g_item_count; i++) {
        fwrite(&g_weapons[i].demand, 4, 1, fp);
        fwrite(&g_weapons[i].field_22, 2, 1, fp);
        fwrite(&g_weapons[i].price_term, 8, 1, fp);
        fwrite(&g_weapons[i].price, 8, 1, fp);
    }
    fclose(fp);
    return 1;
}

/* update_market (34e0:035e): after a shopping round, recompute each on-sale
 * item's price, price term and demand from how much was bought. */
void update_market(void)
{
    double ratio;
    int    i;

    if (cfg_free_market == 0)
        return;
    for (i = 0; i < g_item_count; i++) {
        if (g_weapons[i].available == 0)
            continue;
        if (g_weapons[i].field_1e == 0)
            g_weapons[i].field_22++;
        else
            g_weapons[i].field_22 = 0;
        g_weapons[i].price = g_weapons[i].price * g_market_smooth
            + (double)g_weapons[i].field_1e * (1.0 - g_market_smooth) / (double)cfg_maxplayers;
        ratio = (double)g_weapons[i].demand / (double)g_weapons[i].base_qty;
        ratio = ratio * ratio * (1.0 - g_market_smooth) / g_market_scale;
        g_weapons[i].price_term = g_weapons[i].price_term * g_market_smooth + ratio;
        g_weapons[i].demand = (long)(((g_weapons[i].price - g_weapons[i].price_term) * cfg_interest_rate + 1.0)
            * (double)g_weapons[i].demand);
        g_weapons[i].field_1e = 0;
    }
}
