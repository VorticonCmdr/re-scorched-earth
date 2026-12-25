/* moronai.c -- the "Moron" computer-player AI (Ghidra segment 362c).
 *
 *     BCC -c -ml -N -v moronai.c       (-N on; DOS name MORONAI.C)
 *
 * Module functions (seg 362c, in order): moron_buy (004e), moron_aim (0241),
 * moron_pick_weapon (02d1).  Reconstructed so far: moron_pick_weapon.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MORONAI.OBJ MORONAI_TEXT 362c:02d1 0xe3 0x0
 */

struct player {
    char _a[0x36];
    int weapon;             /* +0x36 : currently selected weapon */
    char _b[0x7a];          /* 0x38 .. 0xb1 */
    int *inventory;         /* +0xb2 : far int[] owned count per item */
};

extern int g_weapon_count;          /* 0xe4f0 */
extern int random_below();          /* 2bf9:048b */
extern int weapon_pick_blocked();   /* 1276:0286 (p, 0, 0) -> nonzero forces default */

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
