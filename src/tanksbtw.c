/* tanksbtw.c -- count tanks between two players (Ghidra segment 24c8).
 *
 *     BCC -c -ml -N -v tanksbtw.c     (-N on)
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

struct player {
    char _pad00[0x0e];
    int  x;                     /* +0x0e */
    char _pad10[0xa0 - 0x10];
    int  index;                 /* +0xa0 (own slot number 0..9) */
    char _pada2[0xca - 0xa2];
};

extern struct player g_players[10];     /* 0xd568, stride 0xca */

extern int tank_is_alive();             /* masked far call, raw 3191:0004,
                                           (struct player *) -> int predicate */

int tanks_between(a, b, nearest)
struct player *a;
struct player *b;
struct player **nearest;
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
