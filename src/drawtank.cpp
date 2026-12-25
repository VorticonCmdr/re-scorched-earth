/* drawtank.cpp -- tank, barrel, shield rings and parachute (Ghidra segment 4912).
 *
 *     BCC -c -ml -N -v -vi drawtank.cpp
 *
 * C++: draw_parachute has an inline function (its parameters get new stack
 * slots for every use).
 */
#include <math.h>

struct shield {
    int  _p00, _p02;
    int  radius;                        /* +0x04 */
};
struct player {
    int  _p00;
    int  barrel_length;                 /* +0x02 */
    int  barrel_dx, barrel_dy;          /* +0x04: where the barrel starts */
    int  _p08;
    int  chute_dy;                      /* +0x0a */
    int  has_chute;                     /* +0x0c */
    int  x, y;                          /* +0x0e */
    int  tip_x, tip_y;                  /* +0x12: end of the barrel, 0 = not set */
    int  _p16;
    int  alive;                         /* +0x18 */
    int  color;                         /* +0x1a */
    char _p1c[0x36];
    int  grudge[10];                    /* +0x52 */
    int  round_grudge[10];              /* +0x66 */
    char _p7a[0x18];
    int  angle;                         /* +0x92: 0 to 90 */
    int  facing;                        /* +0x94: 1 right, -1 left */
    int  f96;                           /* +0x96 */
    char _p98[8];
    int  index;                         /* +0xa0 */
    char _pa2[0x24];
    struct shield *shield;              /* +0xc6 */
};

extern player g_players[];              /* 0xd568 */
extern player *g_current_player;        /* 0x5182 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_in_round;                 /* 0x50e2 */
extern int  g_walls_wrap;               /* 0x510e */
extern int  g_field_left, g_field_right;
extern shield *g_shield_ptrs[6];        /* 0x61cc: 1 Mag Deflector, 4 Heavy, 5 Super Mag */
extern unsigned (*g_get_pixel)(int x, int y);           /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);    /* 0xeef4 */

int  g_shield_ring_color;               /* 0xee48 */
int  g_barrel_x, g_barrel_y;            /* 0xee4a */
int  g_barrel_old_color;                /* 0xee4e */
int  g_barrel_color;                    /* 0xee50: 0x78 erases */
void (*g_mag_shield_plot)(int x, int y);/* 0xee52 */
player *g_mag_shield_player;            /* 0xee56 */

extern void draw_tank_body(player *p, int erase);       /* 0x39d4:0335 */
extern int  player_shield_percent(player *p);           /* 0x2a16:121f */
extern void player_damage(player *p, int damage, int silent);   /* 0x2a16:0fe8 */
extern void player_set_angle(player *p, int angle, int facing); /* 0x2a16:135d */
extern int  shield_absorb(player *p, int damage);       /* 0x3191:0034 */
extern void draw_sky_pixel(int x, int y);               /* 0x32c2:1519 */
extern void walk_line(int x1, int y1, int x2, int y2, int (*plot)(int x, int y)); /* 0x171b:0733 */
extern void walk_ring(int x, int y, int radius, void (*plot)(int x, int y));      /* 0x3c70:026f */
extern void offset_to_screen(int cx, int cy, int dx, int dy, int *x, int *y);     /* 0x3dcc:00a1 */
void draw_barrel_line(int x1, int y1, int x2, int y2, int old_color, int color);
void draw_parachute(int x, int y, int color, int old_color);
void draw_shield(player *p, int erase);
void walk_shield_rings(player *p, void (*plot)(int x, int y));

/* draw_tank (4912:0007) */
void draw_tank(player *p, int with_barrel, int erase)
{
    draw_tank_body(p, erase);
    if (with_barrel == 1) {
        if (p->tip_x != 0)
            draw_barrel_line(p->facing * p->barrel_dx + p->x, p->y + p->barrel_dy,
                             p->tip_x, p->tip_y, 0, p->color + 4);
    }
    if (p->has_chute != 0) {
        if (erase == 0)
            draw_parachute(p->x, p->y - p->chute_dy, p->color + 6, 0x78);
        else
            draw_parachute(p->x, p->y - p->chute_dy, 0x78, p->color + 6);
    } else {
        if (player_shield_percent(p) > 0)
            draw_shield(p, erase);
        return;
    }
}

/* shield_ring_erase_pixel (4912:00f1): callback */
void shield_ring_erase_pixel(int x, int y)
{
    if ((*g_get_pixel)(x, y) == g_shield_ring_color)
        draw_sky_pixel(x, y);
    return;
}

/* shield_ring_draw_pixel (4912:0126): callback, only over sky */
void shield_ring_draw_pixel(int x, int y)
{
    if ((*g_get_pixel)(x, y) >= 0x69)
        (*g_put_pixel)(x, y, g_shield_ring_color);
    return;
}

int barrel_pixel(int x, int y);

/* erase_tank (4912:015d) */
void erase_tank(player *p)
{
    if (p->tip_x != 0 && p->tip_y != 0) {
        g_barrel_x = p->tip_x;
        g_barrel_y = p->tip_y;
        g_barrel_old_color = p->color + 4;
        g_barrel_color = 0x78;
        walk_line(p->facing * p->barrel_dx + p->x, p->y + p->barrel_dy, p->tip_x, p->tip_y,
                  barrel_pixel);
    }
    draw_tank(p, 0, 1);
    if (player_shield_percent(p) > 0)
        draw_shield(p, 1);
    return;
}

/* update_barrel (4912:021f): 1 if the end of the barrel moved */
int update_barrel(player *p)
{
    int x, y;
    double angle;

    angle = p->angle * 0.017453293;
    if (p->facing == 1)
        offset_to_screen(p->facing * p->barrel_dx + p->x, p->y + p->barrel_dy,
                         (int)(cos(angle) * p->barrel_length),
                         (int)(-sin(angle) * p->barrel_length), &x, &y);
    else
        offset_to_screen(p->facing * p->barrel_dx + p->x, p->y + p->barrel_dy,
                         (int)(-cos(angle) * p->barrel_length),
                         (int)(-sin(angle) * p->barrel_length), &x, &y);
    if (p->tip_x == x && p->tip_y == y)
        return 0;
    if (p->tip_x != 0 && p->tip_y != 0) {
        g_barrel_x = p->tip_x;
        g_barrel_y = p->tip_y;
        g_barrel_old_color = p->color + 4;
        g_barrel_color = 0x78;
        walk_line(p->facing * p->barrel_dx + p->x, p->y + p->barrel_dy, p->tip_x, p->tip_y,
                  barrel_pixel);
    }
    p->tip_x = x;
    p->tip_y = y;
    return 1;
}

/* barrel_pixel (4912:03ed): line callback; the last pixel is left out */
int barrel_pixel(int x, int y)
{
    if (x < g_field_left || x > g_field_right)
        return 0;
    if (g_barrel_color == 0x78) {
        if ((*g_get_pixel)(x, y) == g_barrel_old_color)
            draw_sky_pixel(x, y);
    } else {
        if ((*g_get_pixel)(x, y) > 0x4f && (x != g_barrel_x || y != g_barrel_y))
            (*g_put_pixel)(x, y, g_barrel_color);
    }
    return 1;
}

/* draw_all_tanks (4912:0465) */
void draw_all_tanks()
{
    player *p;
    int i;

    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive != 0) {
            p = &g_players[i];
            draw_tank(p, 1, 0);
        }
    }
    return;
}

/* hit_tank (4912:04b2): the current player gets the grudge */
void hit_tank(player *p, int damage, int hurt)
{
    if (g_current_player != 0) {
        p->grudge[g_current_player->index]++;
        p->round_grudge[g_current_player->index]++;
    }
    damage = shield_absorb(p, damage);
    if (damage > 0 && hurt != 0)
        player_damage(p, damage, 0);
    return;
}

/* One pixel of the parachute: old_color 0x78 draws it, else it is erased. */
inline void parachute_pixel(int x, int y, int color, int old_color)
{
    if (old_color == 0x78) {
        if ((*g_get_pixel)(x, y) >= 0x69)
            (*g_put_pixel)(x, y, color);
    } else {
        if ((*g_get_pixel)(x, y) == old_color)
            draw_sky_pixel(x, y);
    }
}

/* draw_parachute (4912:0526) */
void draw_parachute(int x, int y, int color, int old_color)
{
    int i;

    for (i = 0; i < 7; i++)
        parachute_pixel(x, y - i, color, old_color);
    for (i = 0; i < 6; i++) {
        parachute_pixel(x + i + 2, y - i, color, old_color);
        parachute_pixel(x - 2 - i, y - i, color, old_color);
    }
    for (i = 5; i < 9; i++) {
        parachute_pixel(x + i, y - 6, color, old_color);
        parachute_pixel(x - i, y - 6, color, old_color);
    }
    for (i = -7; i < 8; i++)
        parachute_pixel(x + i, y - 7, color, old_color);
    for (i = -5; i < 6; i++)
        parachute_pixel(x + i, y - 8, color, old_color);
    for (i = -2; i < 3; i++)
        parachute_pixel(x + i, y - 9, color, old_color);
    return;
}

/* draw_barrel_line (4912:08d5) */
void draw_barrel_line(int x1, int y1, int x2, int y2, int old_color, int color)
{
    g_barrel_x = x2;
    g_barrel_y = y2;
    g_barrel_old_color = old_color;
    g_barrel_color = color;
    walk_line(x1, y1, x2, y2, barrel_pixel);
    return;
}

/* draw_shield (4912:091b) */
void draw_shield(player *p, int erase)
{
    g_shield_ring_color = p->color + 5;
    if (erase != 0)
        walk_shield_rings(p, shield_ring_erase_pixel);
    else
        walk_shield_rings(p, shield_ring_draw_pixel);
    return;
}

/* mag_shield_clip (4912:095c): callback, only the part above the tank */
void mag_shield_clip(int x, int y)
{
    if (g_mag_shield_player->x - 5 < x && g_mag_shield_player->x + 5 > x
        && g_mag_shield_player->y > y)
        (*g_mag_shield_plot)(x, y);
    return;
}

/* walk_shield_rings (4912:09a9) */
void walk_shield_rings(player *p, void (*plot)(int x, int y))
{
    int wrap;
    shield *s;

    if (player_shield_percent(p) == 0)
        return;
    wrap = g_walls_wrap;
    s = p->shield;
    if (s == g_shield_ptrs[1]) {
        g_mag_shield_plot = plot;
        g_mag_shield_player = p;
        walk_ring(p->x, p->y, 13, mag_shield_clip);
        walk_ring(p->x, p->y, 16, mag_shield_clip);
    } else if (s == g_shield_ptrs[4] || s == g_shield_ptrs[5]) {
        walk_ring(p->x, p->y, s->radius, plot);
        walk_ring(p->x, p->y, s->radius - 1, plot);
    } else
        walk_ring(p->x, p->y, s->radius, plot);
    g_walls_wrap = wrap;
    return;
}

/* current_aim_angle (4912:0ad4): 0 to 180 */
int current_aim_angle()
{
    int angle;

    angle = g_current_player->angle;
    if (g_current_player->facing == -1)
        angle = 180 - angle;
    return angle;
}

/* draw_tank_at (4912:0b04): for the team screens */
void draw_tank_at(player *tank, int new_x, int new_y, int new_angle, int new_facing)
{
    player *p;
    int x, y, tip_x, tip_y, has_chute, angle, facing, in_round, f96;

    p = tank;
    x = p->x;
    y = p->y;
    tip_x = p->tip_x;
    tip_y = p->tip_y;
    angle = p->angle;
    facing = p->facing;
    f96 = p->f96;
    has_chute = p->has_chute;
    in_round = g_in_round;
    g_in_round = 0;
    p->x = new_x;
    p->y = new_y;
    player_set_angle(p, new_angle, new_facing);
    p->f96 = 0;
    p->has_chute = 0;
    draw_tank(p, 1, 0);
    p->x = x;
    p->y = y;
    p->tip_x = tip_x;
    p->tip_y = tip_y;
    p->angle = angle;
    p->facing = facing;
    p->f96 = f96;
    p->has_chute = has_chute;
    g_in_round = in_round;
    return;
}
