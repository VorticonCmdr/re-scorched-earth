/* poolaim.c -- the Poolshark computer player's aim (Ghidra segment 415d).
 *
 *     BCC -c -ml -N -v poolaim.c       (-N on)
 *
 * poolshark_aim (415d:000c)  WIP 108/565 (-N -v) -- improved from 300.
 *   FINAL RETURN applied: the function ends `return ai_finish_aim(p);` (the
 *   exit-jump idiom, pattern 2) which emits the `eb 00` before the epilogue
 *   that the bare-call form lacked -- +2 bytes toward the real 0x235 length
 *   (now 0x233; the last 2 bytes and the 0x1c8 cascade are the ai_atan2
 *   residual below).  The compiler arg-order explanation is UNPROVEN; this
 *   function stays in the PATTERNS.md retry table.
 *   Fixed per PATTERNS.md hypotheses + register order:
 *     - `if (--r == -1)` (pre-dec in the condition, not `r--; if(r==-1)`)
 *     - `aimx /= denom` (compound, emits fdivr)
 *     - `ang` declared in the re-aim inner block (block-scope slot)
 *     - DECLARE i BEFORE count so i->si, count->di (BC4 gives si to the
 *       first-declared register candidate; the fork draft had them swapped)
 *   The remaining 108 diffs are ONE residual that cascades: the ai_atan2
 *   call evaluates its two args in the opposite order. The 1995 build
 *   stores arg1 (aimx) to the first FP temp [bp-0x2a] then arg2
 *   ((double)(p->y - g_field_top)) to [bp-0x32]; BC4 4.0/4.5 evaluate arg2
 *   first. Not reachable by a prototype on ai_atan2, the (double) cast, or
 *   statement order (all other statements verify to 0x1c4 and the tail
 *   matches instruction-for-instruction once realigned). Same FP arg/operand
 *   load-order residual class as [[fp-compare-divide-operand-load-order]].
 *   DEFERRED on that one residual.
 * poolshark_aim (415d:000c, len 0x235, myoff 0):   void poolshark_aim(Player far *p)
 *   The Poolshark aims by bouncing a shot off the ceiling (field top).  Only
 *   runs for rubber/spring walls (g_wall_type 3 or 4); for any other wall it
 *   defers to the generic Shooter-style aim and returns.  It keeps its current
 *   ai_target if that tank is still alive, otherwise picks a fresh random
 *   target from the tanks it has not excluded (grudge[] == 0).  It then reflects
 *   the target across the ceiling and sets angle/power -- UNLESS its recorded
 *   aim mark already equals the shooter's OWN position (the documented bug:
 *   aim_mark is compared against p's own x/y, not the target's, so it re-aims
 *   from scratch every turn and poolshark_after_shot's step is discarded).
 *
 * Segment 415d has 2 functions (poolshark_aim 000c, poolshark_after_shot 0241);
 * reconstruct ONLY the leading one here.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/POOLAIM.OBJ POOLAIM_TEXT 415d:000c 0x235 0x0
 *
 * UNCERTAINTIES for the parent (NOT compiled by the drafting fork):
 *  - LOCAL SLOT LAYOUT (main risk, cf. mirvdmg): observed stack slots are
 *      target [bp-4/-2], t [bp-8/-6], cursor [bp-0xa], r [bp-0xc],
 *      aimx [bp-0x14], a 2-byte fild scratch [bp-0x16], ang [bp-0x1e].
 *    i.e. the compiler fild-scratch sits BETWEEN aimx and ang.  If BC4 puts the
 *    scratch at the bottom instead, block-scope aimx/ang (declare them inside
 *    the `if (re-aim)` block) per the block-scope-local-allocation idiom.
 *  - count -> di, i -> si (both register, no keyword): di is zeroed first
 *    (`count = 0;` before the for), si is the loop index.  May need `register`.
 *  - the wall dispatch is `if (g_wall_type == 0 || (g_wall_type != 3 &&
 *    g_wall_type != 4)) { shooter(); return; }` -- three cm&je (0,3,4) exactly.
 *  - the "no candidates" guard is the teams.c out-of-line shape
 *    `if (count > 0) ; else report_error(...);` (jle report; jmp skip).
 *  - p->field_34 = 10L * p->worth  (Borland __lmul: dx:ax=10L, cx:bx=worth);
 *    operand order (10L first) guessed.  worth is a long at +0xa2.
 *  - ai_atan2 (0:1421, two doubles -> double) arg order: aimx first, then
 *    (double)(p->y - g_field_top); may be the math-lib atan2.  g_rad_to_deg is
 *    the double at 0x6164.
 *  - iterate_tanks (2a16:1648) is the &cursor/&t walker (sibling of the 2a16:1606
 *    one droptanks uses).  shooter fallback is the far call at 320d:7e; the
 *    final commit is 11b5:abc -- both masked, names are guesses.
 */

#include <stdlib.h>

struct player {
    char _pad00[0x0e];
    int  x;                         /* +0x0e */
    int  y;                         /* +0x10 */
    char _pad12[0x18 - 0x12];
    int  alive;                     /* +0x18 */
    char _pad1a[0x32 - 0x1a];
    int  angle;                     /* +0x32 */
    int  field_34;                  /* +0x34 : = 10L * worth */
    char _pad36[0x38 - 0x36];
    int  field_38;                  /* +0x38 : cleared before target search */
    int  aim_mark_x;                /* +0x3a */
    int  aim_mark_y;                /* +0x3c */
    char _pad3e[0x7a - 0x3e];
    int  grudge[1];                 /* +0x7a : per-tank exclude flags (indexed) */
    char _pad7c[0xa0 - 0x7c];
    int  index;                     /* +0xa0 : own slot number */
    long worth;                     /* +0xa2 */
    char _pada6[0xae - 0xa6];
    struct player far *ai_target;   /* +0xae */
    char _padb2[0xca - 0xb2];
};

extern int    g_wall_type;          /* 0x5154 : 3/4 = rubber/spring */
extern int    g_living_players;     /* 0xe340 */
extern int    g_field_top;          /* 0xef40 : ceiling row */
extern double g_rad_to_deg;         /* 0x6164 */
extern char   g_msg_poolshark[];    /* 0x615a : passed to report_error */
extern int    g_impact_x;           /* 0xe346 : where the last shot ended */
extern int    g_impact_y;           /* 0xe348 */

extern void   shooter_aim();        /* 320d:7e  : generic fallback aim (masked) */
extern int    iterate_tanks();      /* 2a16:1648: (int far*cursor, Player far* far*) */
extern int    random_below();       /* 2bf9:48b */
extern void   report_error();       /* 1d0b:da  : (char far*, int, int) */
extern double ai_atan2();           /* 0:1421   : (double, double) -> double */
extern void   ai_finish_aim();      /* 11b5:abc : commit the aim (masked) */

void poolshark_aim(p)
struct player far *p;
{
    struct player far *target;      /* [bp-4]  */
    struct player far *t;           /* [bp-8]  */
    int cursor;                     /* [bp-0xa] */
    int r;                          /* [bp-0xc] */
    double aimx;                    /* [bp-0x14] */
    int i;                          /* si */
    int count;                      /* di */

    cursor = 0;

    if (g_wall_type == 0 || (g_wall_type != 3 && g_wall_type != 4)) {
        shooter_aim(p);
        return;
    }

    target = p->ai_target;
    if (target == 0 || target->alive == 0) {
        p->field_38 = 0;
        count = 0;
        for (i = 0; i < g_living_players; i++)
            if (p->grudge[i] == 0)
                count++;
        if (count > 0)
            ;
        else
            report_error(g_msg_poolshark, 0x20, 0);
        r = random_below(count);
        target = p;
        while (iterate_tanks(&cursor, &t) != 0) {
            if (p->grudge[t->index] == 0) {
                if (--r == -1) {
                    target = t;
                    break;
                }
            }
        }
    }

    if (p->aim_mark_x != p->x || p->aim_mark_y != p->y) {
        double ang;

        aimx = (double)(target->x - p->x) * (p->y - g_field_top) + p->x;
        aimx /= ((target->y - g_field_top) + (p->y - g_field_top));
        p->ai_target = target;
        p->field_34 = 10L * p->worth;
        ang = ai_atan2(aimx, (double)(p->y - g_field_top));
        p->angle = (int)(ang * g_rad_to_deg);
        p->aim_mark_x = target->x;
        p->aim_mark_y = target->y;
    }
    return ai_finish_aim(p);
}


/* poolshark_after_shot (415d:0241): with rubber/spring walls, nudge the aim angle
 * toward the ceiling-bounce solution after watching where the shot landed, and
 * give up (drop the target) after enough tries.  Only runs for wall type 3/4. */
void poolshark_after_shot(p)
struct player far *p;
{
    int dxabs;
    int dximp;
    int d1;
    int d2;

    if (g_wall_type == 0 || (g_wall_type != 4 && g_wall_type != 3))
        return;
    if (p->ai_target->alive == 0)
        return;
    d1 = p->x - p->x;
    dxabs = abs(d1);
    d2 = p->x - g_impact_x;
    dximp = abs(d2);
    p->field_38++;
    if (p->field_38 > 4) {
        p->field_38 = 0;
        p->ai_target = 0;
        return;
    }
    if (dximp > dxabs) {
        p->angle++;
        if (p->angle == 0x5a) {
            p->ai_target = 0;
            return;
        }
        return;
    }
    if (p->ai_target->y > g_impact_y)
        return;
    if (p->angle == 0) {
        p->ai_target = 0;
        return;
    }
    p->angle--;
    return;
}
