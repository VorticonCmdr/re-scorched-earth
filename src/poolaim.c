/* poolaim.c -- the Poolshark computer player's aim (Ghidra segment 415d).
 *
 *     BCC -c -ml -N -v poolaim.c       (-N on)
 *
 * Complete: poolshark_aim 0/565, poolshark_after_shot 0/259.
 * The original file was shark.cpp (its __FILE__ string is at 0x615a).
 *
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
extern char   g_assert_file[];      /* 0x615a : "shark.cpp" */
extern int    g_impact_x;           /* 0xe346 : where the last shot ended */
extern int    g_impact_y;           /* 0xe348 */

extern void   shooter_aim();        /* 320d:7e  : generic fallback aim (masked) */
extern int    next_living_player();      /* 2a16:1648: (int far*cursor, Player far* far*) */
extern int    random_below();       /* 2bf9:48b */
extern void   assert_failed();      /* 1d0b:da  : (file, long line) */
extern double atan2();              /* 0:1421   : RTL (y, x) */
extern void   ai_pick_weapon();      /* 11b5:abc : commit the aim (masked) */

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
            assert_failed(g_assert_file, 32L);
        r = random_below(count);
        target = p;
        while (next_living_player(&cursor, &t) != 0) {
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
        ang = atan2((double)(p->y - g_field_top), aimx);
        p->angle = (int)(ang * 57.29577951);
        p->aim_mark_x = target->x;
        p->aim_mark_y = target->y;
    }
    return ai_pick_weapon(p);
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
