/* moronai.c -- the "Moron" computer-player AI (Ghidra segment 362c).
 *
 *     BCC -c -ml -N -v -vi moronai.cpp    (-N on; DOS name MORONAI.C)
 *
 * Module functions (seg 362c, in order): moron_buy (004e), moron_aim (0241),
 * moron_pick_weapon (02d1).  Reconstructed so far: moron_aim, moron_pick_weapon.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MORONAI.OBJ MORONAI_TEXT 362c:0241 0x90 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MORONAI.OBJ MORONAI_TEXT 362c:02d1 0xe3 0x90
 */

#include "bigint.h"

struct player {
    char _a[0x32];
    int angle;              /* +0x32 : barrel angle */
    int power;              /* +0x34 : shot power */
    int weapon;             /* +0x36 : currently selected weapon */
    char _b[0x6a];          /* 0x38 .. 0xa1 */
    int field_a2;           /* +0xa2 : power-roll range */
    char _c[0x0e];          /* 0xa4 .. 0xb1 */
    int *inventory;         /* +0xb2 : far int[] owned count per item */
};

extern int g_weapon_count;          /* 0xe4f0 */
extern int random_below(int n);          /* 2bf9:048b */
extern void count_enemies_by_side(struct player *p, int *left, int *right);      /* 1276:01e7 (p, *left_ok, *right_ok) */
extern int barrel_is_clear(struct player *p, int *dist);   /* 1276:0286 0 forces the Baby Missile */

void moron_pick_weapon(struct player *p);

struct weapon {                     /* stride 0x34 */
    char _p[0x1a];
    long price;                     /* +0x1a */
    char _q[2];
    int  available;                 /* +0x20 */
    char _r[0x12];
};
extern struct weapon g_weapons[];           /* 0x11f6 */

double g_moron_buy_weights[30] = {      /* 0x52ae */
    0.0, 3.0, 2.0, 1.0, 2.0, 1.0, 0.2, 0.1, 0.2, 0.1, 0.0, 0.0, 0.2, 0.1, 0.1, 0.0, 0.0,
    0.0, 0.0, 0.5, 0.5, 2.0, 0.5, 0.5, 2.0, 0.4, 0.2, 0.1, 0.2, 0.0
};
extern arbint player_get_cash(struct player *p);        /* 0x1089:0038 */
extern void normalize_weights(int n, double *w);        /* 0x2bf9:01d5 */
extern int  pick_weighted(int n, double *w);            /* 0x2bf9:0165 */
extern void buy_item(struct player *p, int item);       /* 0x0dbc:0364 */

/* moron_buy (362c:004e): up to 10 random purchases by g_moron_buy_weights. */
void moron_buy(struct player *p)
{
    double sum;
    double w[40];
    register int i;

    sum = 0.0;
    for (i = 0; i < 30; i++) {
        if (player_get_cash(p) > g_weapons[i].price && g_weapons[i].available != 0
            && p->inventory[i] == 0) {
            w[i] = g_moron_buy_weights[i];
            sum += g_moron_buy_weights[i];
        } else
            w[i] = 0.0;
    }
    if (sum != 0.0) {
        normalize_weights(30, w);
        for (i = 10; i > 0; i--) {
            int item = pick_weighted(30, w);
            if (player_get_cash(p) > g_weapons[item].price
                && g_weapons[item].available != 0)
                buy_item(p, item);
        }
    }
    return;
}

/* moron_aim (362c:0241): set a random power, then keep rolling a random angle until
 * it points at a side that is not walled off, and finally pick a weapon. */
void moron_aim(struct player *p)
{
    int ok_a;               /* [bp-2] */
    int ok_b;               /* [bp-4] */
    int bad;                /* si */

    p->power = (random_below(p->field_a2) + 1) * 10;
    count_enemies_by_side(p, &ok_a, &ok_b);
    do {
        bad = 0;
        p->angle = random_below(0xb5);
        if (p->angle > 0x5a && ok_a == 0)
            bad = 1;
        if (p->angle < 0x5a && ok_b == 0)
            bad = 1;
    } while (bad);
    moron_pick_weapon(p);
    return;
}

/* moron_pick_weapon (362c:02d1): choose a random owned weapon for the Moron, but
 * fall back to weapon 0 (Baby Missile) one time in five, or when the check vetoes
 * the pick. */
void moron_pick_weapon(struct player *p)
{
    int result;             /* [bp-2] */
    int nowned;             /* [bp-4] */
    int sum;                /* [bp-6] */
    int chosen;             /* di */
    int i;                  /* si */

    nowned = 0;
    sum = 0;
    for (i = 0; i < g_weapon_count; i++) {
        if (p->inventory[i] > 0) {
            nowned++;
            sum += p->inventory[i];
        }
    }
    chosen = random_below(nowned) + 1;
    for (i = 0; i < g_weapon_count; i++) {
        if (p->inventory[i] > 0) {
            if (--chosen <= 0) {
                chosen = i;
                break;
            }
        }
    }
    if (chosen < 0 || chosen >= g_weapon_count || p->inventory[chosen] == 0)
        chosen = 0;
    result = barrel_is_clear(p, 0);
    if (result == 0 || random_below(5) == 1)
        p->weapon = 0;
    else
        p->weapon = chosen;
    return;
}
