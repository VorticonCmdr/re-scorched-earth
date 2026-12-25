/* aisolve.c -- computer-player aim solver (Ghidra segment 44b2).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v aisolve.c       (-N ON: has the stack-check prologue)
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
    char _p16[0x18 - 0x16];
    int  alive;                    /* 0x18 */
    char _p1a[0x32 - 0x1a];
    int  angle;                    /* 0x32 */
    int  power;                    /* 0x34 */
    char _p36[0x7a - 0x36];
    int  unreachable[1];           /* 0x7a : indexed by ai_target->slot */
    char _p7c[0xa0 - 0x7c];
    int  slot;                     /* 0xa0 : player index (used on ai_target) */
    long health;                   /* 0xa2 : long */
    char _pa6[0xae - 0xa6];
    struct player far *ai_target;  /* 0xae */
    char _pb2[0xca - 0xb2];
};

extern int   g_wall_type;          /* 0x5154 : 0/1 = non-bouncing, else bounces */
extern int   g_field_top;          /* 0xef40 : first row of the field */
extern int   solve_power(struct player far *p, int tx, int ty, int flag);
extern int   projectile_apex_y(int fire_y, int angle, int power);
extern int   cfg_maxplayers;        /* 0x50d4 */
extern struct player g_players[];   /* 0xd568 : records of 0xca bytes */
extern int   random_below(int n);   /* 2bf9:048b */
extern void  ai_finish_aim(struct player far *p);   /* 11b5:0abc */
extern int   ai_targets_blocked();  /* 23a1:0ff5 */
extern void  ai_abandon(struct player far *p);      /* 2ef5:029a */
extern struct player far *g_hit_player;        /* 0xe1e4 : tank the last shot hit */
extern struct player far *g_deflecting_player; /* 0xdd54 : tank that deflected it */
extern int   g_shot_deflected;                 /* 0xdd52 */
extern int   ai_consider_target(struct player far *p, struct player far *t);  /* 2a16:198d */
extern void  ai_correct_aim(struct player far *p);  /* 4b6b:033c */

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
    return;
}

/* BYTE-EXACT 0/345 with -v.  The final `return;` gives the trailing eb00; without
 * -v it would compile to the pair eb02;eb00. */

/* spoiler_aim (44b2:0163): if the current target is gone or marked unreachable,
 * build a list of living, not-yet-unreachable tanks, pick one at random, fire a
 * full-power lob (angle 65 or 115 toward the target's side) and solve it.  If the
 * solve marks it unreachable, retry with another target while any remain. */
void spoiler_aim(p)
struct player far *p;
{
    int picked;
    int count;
    int flag;
    int cand[10];
    register int i;
    register int j;

    if (p->ai_target == 0 || p->ai_target->alive == 0 ||
        p->unreachable[p->ai_target->slot] == 1) {
        count = 0;
        for (i = 0; i < cfg_maxplayers; i++) {
            if (g_players[i].alive != 0 && p->unreachable[i] == 0) {
                cand[count] = i;
                count++;
            }
        }
        if (count == 0)
            return;
        picked = cand[random_below(count)];
        p->ai_target = &g_players[picked];
        if (p->ai_target->x > p->x)
            p->angle = 0x41;
        else
            p->angle = 0x73;
        ai_solve_shot(p);
        if (p->unreachable[p->ai_target->slot] != 0) {
            for (j = 0, flag = 0; j < 10; j++) {
                if (p->slot != j && g_players[j].alive != 0 &&
                    p->unreachable[j] == 0)
                    flag = 1;
            }
            if (flag == 0) {
                if (ai_targets_blocked() == 0)
                    ai_abandon(p);
                return;
            }
            spoiler_aim(p);
            return;
        }
    }
    return ai_finish_aim(p);
}

/* spoiler_after_shot (44b2:02f3): after the shot lands, keep aiming at whatever
 * the spoiler most wants dead.  If the current target died, drop it.  Otherwise
 * switch to the tank the shot actually hit, or the one that deflected it, when
 * either is a tank worth going after; failing that, just correct the current aim. */
void spoiler_after_shot(p)
struct player far *p;
{
    if (p->ai_target->alive == 0) {
        p->ai_target = 0;
        return;
    }
    if (g_hit_player != 0 && g_hit_player->alive != 0 &&
        ai_consider_target(p, g_hit_player) != 0) {
        p->ai_target = g_hit_player;
        return;
    }
    if (g_shot_deflected != 0 &&
        ai_consider_target(p, g_deflecting_player) != 0) {
        p->ai_target = g_deflecting_player;
        return;
    }
    return ai_correct_aim(p);
}
