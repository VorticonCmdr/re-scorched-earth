/* moronai.c -- the "Moron" computer-player AI (Ghidra segment 362c).
 *
 *     BCC -c -ml -N -v moronai.c       (-N on; DOS name MORONAI.C)
 *
 * Module functions (seg 362c, in order): moron_buy (004e), moron_aim (0241),
 * moron_pick_weapon (02d1).  Reconstructed so far: moron_aim, moron_pick_weapon.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MORONAI.OBJ MORONAI_TEXT 362c:0241 0x90 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MORONAI.OBJ MORONAI_TEXT 362c:02d1 0xe3 0x90
 */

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
extern int random_below();          /* 2bf9:048b */
extern void aim_clear_sides();      /* 1276:01e7 (p, *left_ok, *right_ok) */
extern int weapon_pick_blocked();   /* 1276:0286 (p, 0, 0) -> nonzero forces default */

void moron_pick_weapon();

/* moron_aim (362c:0241): set a random power, then keep rolling a random angle until
 * it points at a side that is not walled off, and finally pick a weapon. */
void moron_aim(p)
struct player *p;
{
    int ok_a;               /* [bp-2] */
    int ok_b;               /* [bp-4] */
    int bad;                /* si */

    p->power = (random_below(p->field_a2) + 1) * 10;
    aim_clear_sides(p, &ok_a, &ok_b);
    do {
        bad = 0;
        p->angle = random_below(0xb5);
        if (p->angle > 0x5a && ok_a == 0)
            bad = 1;
        if (p->angle < 0x5a && ok_b == 0)
            bad = 1;
    } while (bad);
    return moron_pick_weapon(p);
}

/* moron_pick_weapon (362c:02d1): choose a random owned weapon for the Moron, but
 * fall back to weapon 0 (Baby Missile) one time in five, or when the check vetoes
 * the pick. */
void moron_pick_weapon(p)
struct player *p;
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
    result = weapon_pick_blocked(p, 0, 0);
    if (result == 0 || random_below(5) == 1)
        p->weapon = 0;
    else
        p->weapon = chosen;
    return;
}
