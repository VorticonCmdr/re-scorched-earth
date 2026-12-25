/* tanksbtw.c -- count tanks between two players (Ghidra segment 24c8).
 *
 *     BCC -c -ml -N -v -vi tanksbtw.cpp     (-N on)
 *
 * tanks_between (24c8:000a, len 0x150, myoff 0):   BYTE-EXACT 0/336 (-N)
 *   int tanks_between(struct player *a, struct player *b, struct player **nearest)
 * Counts the living tanks whose x lies strictly between a->x and b->x, skipping
 * a and b themselves and any tank the predicate rejects.  Also records, through
 * *nearest (when non-null), the tank closest to a on that side.
 *
 * `dir` is +1 when a is left of b, -1 otherwise; the loop body really is
 * `if (dir != 0) {...} else {...}` (the else is the right-to-left mirror; the
 * binary emits it under -N/no-O).  edge->di, i->si (register, declared in that
 * order); near_idx,dir,count -> [bp-2],[bp-4],[bp-6].
 *
 * DECISIVE: the dir test is `if (a->x < edge)`, NOT `if (a->x < b->x)`.  edge
 * was just set to b->x and lives in di, so the build reuses it (`cmp a->x,di`);
 * naming b->x instead reloads it (les [bp+0xa]) and shifts the whole function
 * (that one change was 319 -> 48[trailing-data] -> 0).  Reference the variable
 * that already holds the value, don't re-derive it.
 * (len is 0x150; the 0x30 bytes after the retf at 0x159 are trailing data, not
 * part of this function.)
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/TANKSBTW.OBJ TANKSBTW_TEXT 24c8:000a 0x150 0x0
 */

#include <stdlib.h>
#include "bigint.h"

struct player;
struct aim_method {                 /* entries of g_ai_types */
    char _p0[8];
    void (*aim)(struct player *p);          /* +0x08 */
    void (*after_shot)(struct player *p);   /* +0x0c */
};
struct player {
    char _pad00[0x0e];
    int  x;                     /* +0x0e */
    char _pad10[8];
    int  alive;                 /* +0x18 */
    char _pad1a[0x18];
    int  angle;                 /* +0x32 */
    char _pad34[0x1e];
    int  grudge[10];            /* +0x52 */
    int  hits[10];              /* +0x66 */
    int  allied[10];            /* +0x7a */
    struct aim_method *method;  /* +0x8e */
    char _pad92[4];
    int  shield_energy;         /* +0x96 */
    char _pad98[8];
    int  index;                 /* +0xa0 (own slot number 0..9) */
    char _pada2[0x0c];
    struct player *target;      /* +0xae */
    char _padb2[0xca - 0xb2];
};

extern struct player g_players[10];     /* 0xd568, stride 0xca */

extern int tank_is_alive(struct player *p);             /* masked far call, raw 3191:0004,
                                           (struct player *) -> int predicate */

int tanks_between(struct player *a, struct player *b, struct player **nearest)
{
    int near_idx;               /* [bp-2] */
    int dir;                    /* [bp-4] */
    int count;                  /* [bp-6] */
    register int edge;          /* di */
    register int i;             /* si */

    count = 0;
    edge = b->x;
    if (a->x < edge)
        dir = 1;
    else
        dir = -1;
    near_idx = -1;
    for (i = 0; i < 10; i++) {
        if (a->index == i)
            continue;
        if (b->index == i)
            continue;
        if (tank_is_alive(&g_players[i]) == 0)
            continue;
        if (dir != 0) {
            if (a->x < g_players[i].x && g_players[i].x < edge) {
                edge = g_players[i].x;
                near_idx = i;
            }
            if (a->x < g_players[i].x && g_players[i].x < b->x)
                count++;
        } else {
            if (g_players[i].x > edge && g_players[i].x < a->x) {
                edge = g_players[i].x;
                near_idx = i;
            }
            if (b->x < g_players[i].x && g_players[i].x < a->x)
                count++;
        }
    }
    if (nearest != 0)
        *nearest = &g_players[near_idx];
    return count;
}

extern int  g_round;                        /* 0xe342 */
extern int  g_wind;                         /* 0x515a */
extern int  cfg_air_viscosity;              /* 0x5180 */
extern int  g_shooter_has_clear_line;       /* 0xec88 */
extern struct player *g_player_order[];     /* 0xe4f6 */
extern struct aim_method *g_method_shooter; /* 0x02e6 */
extern struct aim_method *g_method_cyborg;  /* 0x02f6 */
extern BigInt player_get_score(struct player *p);   /* 0x2a16:0819 */
extern void ai_pick_weapon(struct player *p);       /* 0x11b5:0abc */
extern void ai_solve_shot(struct player *p);        /* 0x34b2:000a */

/* choose_target (24c8:018a): weigh grudges, score lead, shields, blocked line. */
struct player *choose_target(struct player *p)
{
    int idx;
    struct player *nearest;
    long lead;
    int scores[10];
    register int i;
    int score;

    for (i = 0; i < 10; i++) {
        if (g_players[i].alive != 0 && p->allied[i] == 0) {
            score = p->grudge[i] / (g_round + 1);
            if (p->shield_energy != 0)
                score += p->hits[i] * 3;
            else
                score += p->hits[i] * 5;
            lead = to_int(player_get_score(&g_players[i]) - player_get_score(p));
            score += lead / 2000;
            if (g_players[i].shield_energy != 0)
                score -= g_players[i].shield_energy / 10 + 1;
            score -= tanks_between(p, &g_players[i], 0) * 3;
            scores[i] = score;
        } else
            scores[i] = -32000;
    }
    score = -32000;
    idx = p->index;
    for (i = 0; i < 10; i++) {
        if (scores[i] > score) {
            score = scores[i];
            idx = i;
        } else if (scores[i] == score
                   && g_player_order[i]->index > g_player_order[idx]->index) {
            score = scores[i];
            idx = i;
        }
    }
    if (tanks_between(p, &g_players[idx], &nearest) != 0
        && p->allied[nearest->index] == 0)
        return nearest;
    return &g_players[idx];
}

/* cyborg_aim (24c8:03e3) */
void cyborg_aim(struct player *p)
{
    struct player *old;
    register int tilt;

    (*g_method_shooter->aim)(p);
    if (g_shooter_has_clear_line == 1) {
        p->method = g_method_shooter;
        ai_pick_weapon(p);
        return;
    }
    old = p->target;
    p->target = choose_target(p);
    if (p->target != old) {
        tilt = abs(g_wind * 3 / 10) + cfg_air_viscosity / 2;
        if (tilt > 70)
            tilt = 70;
        if (p->target->x > p->x)
            p->angle = 85 - tilt;
        else
            p->angle = tilt + 95;
        ai_solve_shot(p);
    }
    p->method = g_method_cyborg;
    ai_pick_weapon(p);
    return;
}

/* cyborg_after_shot (24c8:0501) */
void cyborg_after_shot(struct player *p)
{
    if (p->method->after_shot != 0)
        (*p->method->after_shot)(p);
    return;
}
