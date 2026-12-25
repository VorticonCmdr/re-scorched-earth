/* aisolve.c -- computer-player aim solver (Ghidra segment 44b2).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N aisolve.c       (-N ON: has the stack-check prologue)
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/AISOLVE.OBJ AISOLVE_TEXT 44b2:000a 0x159 0x0
 *
 * Module (seg 44b2) function list / boundaries:
 *   44b2:000a ai_solve_shot        (leading, this file; len 0x159)
 *   44b2:0163 spoiler_aim
 *   44b2:02f3 spoiler_after_shot
 *   (44b2:0334 spoiler_after_shot_part -- not a real function; mid-instruction)
 *
 * ai_solve_shot: turn the barrel until solve_power() returns a reachable power.
 * Each step solve_power() reports -1 (falls short) or -2 (overshoots) and the
 * angle is nudged; when the wall type bounces, the shot's apex is also checked
 * against the ceiling.  Oscillation (both short and long seen -> flags==3) or an
 * angle that runs past [0,180] gives up and marks the target unreachable.
 */

struct player {
    char _p00[0x0e];
    int  x;                        /* 0x0e */
    int  y;                        /* 0x10 */
    char _p12[0x14 - 0x12];
    int  fire_y;                   /* 0x14 : launch y passed to projectile_apex_y */
    char _p16[0x32 - 0x16];
    int  angle;                    /* 0x32 */
    int  power;                    /* 0x34 */
    char _p36[0x7a - 0x36];
    int  unreachable[1];           /* 0x7a : indexed by ai_target->slot */
    char _p7c[0xa0 - 0x7c];
    int  slot;                     /* 0xa0 : player index (used on ai_target) */
    long health;                   /* 0xa2 : long */
    char _pa6[0xae - 0xa6];
    struct player far *ai_target;  /* 0xae */
};

extern int   g_wall_type;          /* 0x5154 : 0/1 = non-bouncing, else bounces */
extern int   g_field_top;          /* 0xef40 : first row of the field */
extern int   solve_power(struct player far *p, int tx, int ty, int flag);
extern int   projectile_apex_y(int fire_y, int angle, int power);

ai_solve_shot(p)
struct player far *p;
{
    int wall_check;        /* [bp-2] */
    int moved;             /* [bp-4] */
    register int rc;       /* di */
    register int flags;    /* si */

    wall_check = (g_wall_type != 0 && g_wall_type != 1);
    flags = 0;
    for (;;) {
        rc = solve_power(p, p->ai_target->x, p->ai_target->y, 1);
        if (rc == -1) {
            flags |= 1;
            if (p->angle < 0x5a)
                p->angle--;
            else
                p->angle++;
        } else if (rc == -2) {
            flags |= 2;
            if (p->angle < 0x5a)
                p->angle++;
            else
                p->angle--;
        } else {
            moved = 0;
            if (wall_check != 0) {
                if (projectile_apex_y(p->fire_y, p->angle, rc) < g_field_top + 2) {
                    moved = 1;
                    flags |= 1;
                    if (p->angle < 0x5a)
                        p->angle -= 2;
                    else
                        p->angle += 2;
                }
            }
            if (moved == 0)
                break;
        }
        if (flags == 3 || p->angle < 0 || p->angle > 0xb4) {
            p->unreachable[p->ai_target->slot] = 1;
            break;
        }
    }
    if (rc <= 0)
        rc = (int)(10L * p->health);
    p->power = rc;
}

/* WIP 6/345: body byte-exact (339/345); the loop, angle nudges, wall apex
 * check, flags oscillation, unreachable[] mark and the 10L*health fallback all
 * match. Sole residual is the TRAILING dead epilogue jump: the 1995 build emits
 * a single `eb00` after `p->power = rc;`, but BC4 4.0 emits none (fall straight
 * to the epilogue) with no trailing return, or a PAIR (eb02;eb00) with a bare
 * `return;`. void vs implicit-int is byte-identical. Dead-epilogue-count class
 * (same family as random_direction's void-single-trailing case) -- not source-
 * reachable from BC4 4.0; the body is complete. */
