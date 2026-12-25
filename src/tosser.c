/* tosser.c -- Tosser computer-player aim routine (Ghidra segment 4b6b).
 *
 *     BCC -c -ml -N -v tosser.c        (-N ON: has the stack-check prologue)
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

#include <stdlib.h>

struct player {
    char _pad0[0x0e];
    int  x;                         /* +0x0e */
    int  y;                         /* +0x10 */
    char _pad12[0x18 - 0x12];
    int  alive;                     /* +0x18 */
    char _pad1a[0x32 - 0x1a];
    int  angle;                     /* +0x32 */
    int  power;                     /* +0x34 */
    char _pad36[0x7a - 0x36];
    int  unreachable[1];            /* +0x7a : indexed by player slot */
    char _pad7c[0xae - 0x7c];
    struct player far *ai_target;   /* +0xae (off) / +0xb0 (seg) */
    char _padb2[0xca - 0xb2];
};

extern int g_field_left;            /* 0xef42 */
extern int g_field_right;           /* 0xef3c */
extern int g_screen_bottom;         /* 0xef3a */
extern int g_impact_x;              /* 0xe346 */
extern int g_impact_y;              /* 0xe348 */
extern int g_field_top;             /* 0xef40 */
extern int g_field_bottom;          /* 0xef38 */
extern int g_is_cavern;             /* 0x50d8 */
extern int cfg_maxplayers;          /* 0x50d4 */
extern struct player g_players[];   /* 0xd568 : records of 0xca bytes */
extern struct player far *g_hit_player;  /* 0xe1e4 */

extern int  count_enemies_by_side();    /* 2276:01e7 (p, int *left, int *right) -> side */
extern int  solve_power();              /* 2e50:05e9 (p, target_x, target_y, flag) */
extern void ai_pick_weapon();           /* 21b5:0abc (p) */
extern int  random_below();             /* 3bf9:048b */
extern int  ai_consider_target(struct player far *p, struct player far *t);  /* 2a16:198d */
extern void ai_correct_aim(struct player far *p);   /* 4b6b:033c, defined below */

/* sign of a coordinate difference, computed in double like the 1995 code */
#define XSIDE(d) ((double)(d) < 0.0 ? -1 : ((double)(d) > 0.0 ? 1 : 0))

tosser_aim(p)
struct player far *p;
{
    int dir;            /* [bp-2] */
    int left;           /* [bp-4] */
    int right;          /* [bp-6] */
    int midy;           /* [bp-8] */
    register int tx;    /* si */

    if (p->ai_target == 0 || p->ai_target->alive == 0) {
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
    }
    return;
    /* BYTE-EXACT 0/247 with -v.  Both returns are needed: they are the original's
     * eb02;eb00 tail, and the locked-target path jumps to the second one. */
}

/* tosser_after_shot (4b6b:00fe): after the shot lands, retarget the enemy nearest
 * the impact and on the same side of it as the shooter.  If the barrel-facing side
 * has no enemies left, drop the target.  Otherwise prefer the tank the shot hit,
 * else just correct the aim. */
void tosser_after_shot(p)
struct player far *p;
{
    int a;                      /* [bp-2] : enemies toward higher angles */
    int b;                      /* [bp-4] : enemies toward lower angles */
    struct player far *best;    /* [bp-8](off)/[bp-6](seg) */
    register int si;
    register int mindist;

    best = 0;
    mindist = count_enemies_by_side(p, &a, &b);
    if (p->angle > 0x5a) {
        if (a == 0) {
            p->ai_target = 0;
            return;
        }
    } else {
        if (b == 0) {
            p->ai_target = 0;
            return;
        }
    }
    mindist = 10000;
    for (si = 0; si < cfg_maxplayers; si++) {
        if (p->unreachable[si] == 0 && g_players[si].alive != 0) {
            if (XSIDE(p->x - g_impact_x) == XSIDE(g_players[si].x - g_impact_x)) {
                int d1, d2;
                d1 = g_impact_x - g_players[si].x;
                if (abs(d1) < mindist) {
                    best = &g_players[si];
                    d2 = g_impact_x - g_players[si].x;
                    mindist = abs(d2);
                }
            }
        }
    }
    p->ai_target = best;
    if (p->ai_target == 0 || p->ai_target->alive == 0) {
        p->ai_target = 0;
        return;
    }
    if (g_hit_player != 0 && g_hit_player->alive != 0 &&
        ai_consider_target(p, g_hit_player) != 0) {
        p->ai_target = g_hit_player;
        return;
    }
    return ai_correct_aim(p);
}

/* WIP (~370/574).  Logic is complete and byte-exact in every region EXCEPT the
 * nearest-tank scan's guard: the 1995 build threads the unreachable-check's skip
 * to REUSE the alive-check's `jmp continue` as a shared near trampoline
 * (`jne <that jmp>`), whereas BC4 4.0 emits `je proceed; jmp continue` (an extra
 * jmp, inverted sense).  Confirmed NOT reachable by source shape (&&, nested,
 * continue-guards, three-continue all identical) nor by -v on/off.  Same
 * jump-sharing/threading residual class that needs the original's exact patch
 * level; the ~370 diffs are this 3-byte layout change cascading through the
 * rest of the function (the tail -- set target, g_hit_player, ai_correct_aim --
 * matches instruction-for-instruction). */

/* ai_correct_aim (4b6b:033c): nudge the current shot after it lands.  If it flew
 * past the target (impact farther from us than the target), cut power; if it fell
 * short, add power, and -- when the shot died above the target (hit a hill), and
 * we are not in a cavern whose mid-line is below the impact -- steepen the barrel
 * a couple of degrees toward vertical. */
void ai_correct_aim(p)
struct player far *p;
{
    int adx_target;    /* [bp-2] */
    int adx_impact;    /* [bp-4] */
    int dx_target;     /* [bp-6] */
    int dx_impact;     /* [bp-8] */

    dx_target = p->x - p->ai_target->x;
    adx_target = abs(dx_target);
    dx_impact = p->x - g_impact_x;
    adx_impact = abs(dx_impact);
    if (adx_impact > adx_target) {
        p->power -= 10;
        return;
    }
    if (p->ai_target->y > g_impact_y) {
        if (g_is_cavern == 0 ||
            (g_field_top + g_field_bottom) / 2 < g_impact_y) {
            if (p->angle < 0x55)
                p->angle += 2;
            else if (p->angle > 0x5f)
                p->angle -= 2;
        }
        p->power += 10;
        return;
    }
    p->power += 10;
    return;
}
