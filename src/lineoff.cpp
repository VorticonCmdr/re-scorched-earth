/* lineoff.c -- line_of_fire_clear step callback (Ghidra segment 420d).
 *
 *     BCC -c -ml -N -v -vi lineoff.cpp       (-N on)
 *
 * Externs: g_get_pixel 0xeef8; g_line_is_clear 0xec8a.
 *
 * The compound condition is written `(... ) != 0` so BC4 materialises the &&
 * to a 0/1 value in ax and tests it live (mov ax,1 / xor ax,ax / or ax,ax; je),
 * matching the shipped binary.  Plain `if (a && b)` short-circuits and diverges.
 * See the boolean-materialize note in project memory.
 */

#include <stdlib.h>

extern int (far *g_get_pixel)(int x, int y);        /* 0xeef8 */
extern int g_line_is_clear;         /* 0xec8a */

/* line_of_fire_step (420d:0004): one pixel on the shot line; a colour in the
 * dirt range [0x50,0x68] clears the line-is-clear flag and stops. */
int line_of_fire_step(int x, int y)
{
    int c;

    c = (*g_get_pixel)(x, y);
    if ((c >= 0x50 && c <= 0x68) != 0) {
        g_line_is_clear = 0;
        return 0;
    }
    return 1;
}

struct player;
struct aim_method {                 /* entries of g_ai_types */
    char _p0[8];
    void (far *aim)(struct player far *p);              /* +0x08 */
    void (far *after_shot)(struct player far *p);       /* +0x0c */
};
struct player {                     /* stride 0xca */
    char _p0[4];
    int  muzzle_dx;                 /* +0x04 */
    int  muzzle_dy;                 /* +0x06 */
    char _p1[6];
    int  x;                         /* +0x0e */
    int  y;                         /* +0x10 */
    char _p2[6];
    int  alive;                     /* +0x18 */
    char _p3[0x18];
    int  angle;                     /* +0x32 */
    int  power;                     /* +0x34 */
    char _p4[0x44];
    int  allied[10];                /* +0x7a */
    struct aim_method far *method;  /* +0x8e */
    char _p5[0x0e];
    int  index;                     /* +0xa0 */
    long max_power;                 /* +0xa2 */
    char _p6[8];
    struct player far *target;      /* +0xae */
    char _p7[0x18];
};

extern struct player g_players[];   /* 0xd568 */
extern int  cfg_maxplayers;         /* 0x50d4 */
extern int  g_shooter_has_clear_line;           /* 0xec88 */
extern struct aim_method far *g_method_shooter; /* 0x02e6 */
extern struct aim_method far *g_method_tosser;  /* 0x02ee */
extern void walk_line(int x1, int y1, int x2, int y2, int (far *step)(int, int));
                                    /* 0x171b:0733 */
extern void tosser_aim(struct player far *p);           /* 0x3b6b:0007 */
extern void ai_pick_weapon(struct player far *p);       /* 0x11b5:0abc */
extern int  solve_power(struct player far *p, int x, int y, int wind);          /* 0x1e50:05e9 */
extern "C" double atan2(double y, double x);              /* 0:1421 */

/* line_of_fire_clear (420d:0049): 1 if the straight line crosses no dirt. */
int line_of_fire_clear(int x1, int y1, int x2, int y2)
{
    g_line_is_clear = 1;
    walk_line(x1, y1, x2, y2, line_of_fire_step);
    return g_line_is_clear;
}

/* shooter_aim (420d:007e): aim straight at the nearest enemy that is not below,
 * preferring those with a clear line; without any, use the Tosser. */
void shooter_aim(struct player far *p)
{
    struct player far *target;
    int best, nclear, dy, dir, r;
    int enemies[10];
    int clear[10];
    register int i, n;
    int d;

    n = 0;
    nclear = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive != 0 && g_players[i].y <= p->y && p->allied[i] == 0) {
            enemies[n] = i;
            n++;
            if (p->x < g_players[i].x)
                dir = 1;
            else
                dir = -1;
            if (line_of_fire_clear(p->x + p->muzzle_dx * dir, p->y + p->muzzle_dy,
                                   g_players[i].x, g_players[i].y - 1)) {
                clear[i] = 1;
                nclear++;
            } else
                clear[i] = 0;
        }
    }
    if (nclear == 0)
        g_shooter_has_clear_line = 0;
    else
        g_shooter_has_clear_line = 1;
    if (n == 0) {
        p->method = g_method_tosser;
        tosser_aim(p);
        return;
    }
    if (p->method != g_method_shooter)
        p->method = 0;
    best = 10000;
    target = &g_players[enemies[0]];
    for (i = 0; i < n; i++) {
        if (nclear == 0 || clear[i] != 0) {
            d = abs(g_players[enemies[i]].x - p->x);
            if (d < best) {
                best = d;
                target = &g_players[enemies[i]];
            }
        }
    }
    p->target = target;
    p->power = p->max_power * 10;
    dy = p->y - target->y + 2;
    p->angle = atan2((double)dy, (double)(target->x - p->x)) * 57.29577951308232;
    for (;;) {
        r = solve_power(p, p->target->x, p->target->y, 1);
        if (r < 0) {
            if (p->angle < 90)
                p->angle++;
            else
                p->angle--;
        }
        if (p->angle == 90) {
            p->allied[p->target->index] = 1;
            shooter_aim(p);
            return;
        }
        if (r > 0)
            break;
    }
    ai_pick_weapon(p);
    return;
}

/* shooter_after_shot (420d:0380) */
void shooter_after_shot(struct player far *p)
{
    if (p->method != 0 && p->method != g_method_shooter)
        (*p->method->after_shot)(p);
    return;
}
