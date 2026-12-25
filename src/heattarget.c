/* heattarget.c -- heat-seeker target acquisition (Ghidra segment 2e50).
 *
 *     BCC -c -ml -N heattarget.c    (-N on)
 *
 * heat_find_target (2e50:0001, len 0xce, myoff 0):
 *   Scans players in order for the first living tank that is not the shot's
 *   owner and lies within the heat-seeker radius of (fx, fy).  Records it as the
 *   current shot's target and returns 1; returns 0 if none qualifies.
 *
 * NOTE: the current shot g_projectiles[g_current_shot] is re-indexed on each
 *   access (the original does not cache it in a local).  No compound booleans in
 *   conditions.  i -> si; p is the only stack local (far ptr, enter 4).
 */

struct player {
    char _pad0[0x0e];
    int  x;                     /* +0x0e */
    int  y;                     /* +0x10 */
    char _pad12[0x18 - 0x12];
    int  alive;                 /* +0x18 */
    char _pad1a[0xca - 0x1a];
};

struct proj {
    char               _pad0[0x2a];
    struct player far *owner;   /* +0x2a */
    char               _pad2e[0x3e - 0x2e];
    struct player far *target;  /* +0x3e */
    int                target_x;/* +0x44 */
    int                target_y;/* +0x46 */
    char               _pad48[0x6c - 0x48];
};

extern struct player     g_players[];       /* 0xd568 */
extern struct proj far  *g_projectiles;     /* 0xceb8 */
extern int               g_current_shot;    /* 0xe4da */
extern int               g_heat_radius;     /* 0x5186 */
extern int               g_maxplayers;       /* 0x50d4 */

extern int distance();                      /* 0x1fa0:000f */

heat_find_target(fx, fy)
int fx, fy;
{
    struct player far *p;
    int i;

    for (i = 0; i < g_maxplayers; i++) {
        p = &g_players[i];
        if (p == g_projectiles[g_current_shot].owner)
            continue;
        if (p->alive == 0)
            continue;
        if (distance(fx, fy, p->x, p->y) < g_heat_radius) {
            g_projectiles[g_current_shot].target = p;
            g_projectiles[g_current_shot].target_x = p->x;
            g_projectiles[g_current_shot].target_y = p->y;
            return 1;
        }
    }
    return 0;
}
