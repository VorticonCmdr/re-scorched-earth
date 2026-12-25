/* popcorn.cpp -- an unused weapon, probably the "Popcorn Bomb" (Ghidra segment
 * 3a16 from 1c1f on). A module of its own: it calls player_damage in the module
 * before it with a real far call, and an exception table lies between them.
 *
 *     BCC -c -ml -N -v -vi popcorn.cpp
 */
#include "player.h"

struct Projectile {                     /* 0x6c bytes */
    int  x, y;                          /* +0x00 */
    double vx, vy;                      /* +0x04 */
    double px, py;                      /* +0x14 */
    int  f24, f26, f28;                 /* +0x24 */
    Player *owner;                      /* +0x2a */
    int  f2e;                           /* +0x2e */
    char _p30[0x20];
    int  (*split)();                    /* +0x50 */
    char _p54[0x18];
};

extern Projectile *g_projectiles;       /* 0xceb8 */
extern int  g_shot_drawn_x[100];        /* 0xe34a */
extern int  g_shot_drawn_y[100];        /* 0xe412 */
extern Player *g_hit_player;            /* 0xe1e4 */
extern int  g_hit_was_shield;           /* 0xe1e8 */
extern int  g_projectile_index;         /* 0xe4da */

extern void spawn_projectile(Player *owner, int a, int b, int c, int d, int x, int y,
                             double vx, double vy);             /* 0x1a4a:0763 */
extern void player_damage(Player *p, int amount, int f);        /* 0x2a16:0fe8 */
extern void random_direction(double *dx, double *dy);           /* 0x2bf9:03f4 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void fuzzy_blast_damage(int x, int y, int radius);       /* 0x3451:0365 */
extern void hit_tank(Player *p, int damage, int f);             /* 0x3912:04b2 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */

/* popcorn_hit (3a16:1c1f) */
void popcorn_hit(int x, int y)
{
    int radius;
    Player *p;

    if (g_projectiles[g_projectile_index].split != 0) {
        beep(200, 40);
        return;
    }
    radius = random_below(10) + 3;
    if (g_hit_player != 0) {
        if (g_hit_was_shield != 0) {
            beep(1000, 10);
            p = g_hit_player;
            hit_tank(p, 10, 0);
            return;
        }
        player_damage(g_hit_player, 50, 1);
    }
    fuzzy_blast_damage(x, y, radius);
    return;
}

/* popcorn_split (3a16:1cc8) */
void popcorn_split(int shot)
{
    int damage, count;
    double dx, dy;
    int i;

    count = 10;
    g_projectiles[shot].split = 0;
    damage = 0;
    beep(100, 15);
    for (i = 0; i < count; i++)
        if (i != 0) {
            random_direction(&dx, &dy);
            spawn_projectile(g_projectiles[shot].owner, g_projectiles[shot].f26,
                             g_projectiles[shot].f2e, g_projectiles[shot].f24, damage,
                             g_shot_drawn_x[shot], g_shot_drawn_y[shot],
                             g_projectiles[shot].vx + dx * 100.0,
                             g_projectiles[shot].vy + dy * 100.0);
        }
    return;
}
