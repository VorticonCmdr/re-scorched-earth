/* tosser.c -- Tosser computer-player aim routine (Ghidra segment 4b6b).
 *
 *     BCC -c -ml -N tosser.c        (-N ON: has the stack-check prologue)
 *
 * tosser_aim (4b6b:0007, len 0xf7, myoff 0, segment-leading):
 *   If this tank already has a live AI target locked, keep the current aim.
 *   Otherwise pick the side with more enemies, choose a random angle 10..79
 *   (mirrored to 101..170 when the heavier side is to the left), aim at the
 *   horizontal midpoint toward that side and vertical mid-screen, solve for the
 *   power, remember itself as the target and pick a weapon.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/TOSSER.OBJ TOSSER_TEXT 4b6b:0007 0xf7 0x0
 */

struct player {
    char _pad0[0x0e];
    int  x;                         /* +0x0e */
    char _pad10[0x18 - 0x10];
    int  alive;                     /* +0x18 */
    char _pad1a[0x32 - 0x1a];
    int  angle;                     /* +0x32 */
    int  power;                     /* +0x34 */
    char _pad36[0xae - 0x36];
    struct player far *ai_target;   /* +0xae (off) / +0xb0 (seg) */
    char _padb2[0xca - 0xb2];
};

extern int g_field_left;            /* 0xef42 */
extern int g_field_right;           /* 0xef3c */
extern int g_screen_bottom;         /* 0xef3a */

extern int  count_enemies_by_side();    /* 2276:01e7 (p, int *left, int *right) -> side */
extern int  solve_power();              /* 2e50:05e9 (p, target_x, target_y, flag) */
extern void ai_pick_weapon();           /* 21b5:0abc (p) */
extern int  random_below();             /* 3bf9:048b */

tosser_aim(p)
struct player far *p;
{
    int dir;            /* [bp-2] */
    int left;           /* [bp-4] */
    int right;          /* [bp-6] */
    int midy;           /* [bp-8] */
    register int tx;    /* si */

    if (p->ai_target != 0 && p->ai_target->alive != 0)
        return;
    dir = count_enemies_by_side(p, &left, &right);
    p->angle = random_below(0x46) + 0xa;
    if (dir == -1) {
        p->angle = 0xb4 - p->angle;
        tx = g_field_left + (p->x - g_field_left) / 2;
    } else {
        tx = p->x + (g_field_right - p->x) / 2;
    }
    midy = g_screen_bottom / 2;
    p->power = solve_power(p, tx, midy, 0);
    p->ai_target = p;
    ai_pick_weapon(p);
    return;
    /* WIP 1/247 (best form). The trailing return; is required (it creates the
     * eb02/eb00 tail; removing it drops to 8 diffs, wrapping the body in the
     * inverse || loses the eb02 = 7 diffs). Lone residual: the &&-guard's early
     * return is near-jump-threaded to the epilogue (jmp 0xfb) where the 1995
     * build routed it through the dead eb00 (jmp 0xf9) -- one displacement byte.
     * A true jump-threading micro-diff, not source-shape-reachable from BC4 4.0
     * (unlike the three debunked "walls"). */
}
