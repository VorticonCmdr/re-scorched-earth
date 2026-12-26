/* digger.cpp -- Diggers, Sandhogs and their tunnels (Ghidra segment 251b).
 *
 *     BCC -c -ml -N -v -vi digger.cpp
 *
 * C++ because is_dirt() is an inline function (see dirt.cpp).
 */
#include <math.h>

struct player {                         /* stride 0xca */
    char _p00[0x0e];
    int  x, y;                          /* +0x0e */
    char _p12[6];
    int  alive;                         /* +0x18 */
    char _p1a[0xca - 0x1a];
};
struct weapon {                         /* stride 0x34 */
    char _p00[0x18];
    int  tunnel_count;                  /* +0x18: < 0 digger (twice as many, no charge) */
    char _p1a[0x1a];
};
struct tunnel {
    int  x, y;                          /* drawn */
    int  next_x, next_y;                /* next_x == 0: the tunnel has ended */
    int  dir;                           /* 0-7 */
};
struct vec { int x, y; };

extern struct player g_players[];       /* 0xd568 */
extern struct player *g_hit_player;     /* 0xe1e4 */
extern int  g_hit_was_shield;           /* 0xe1e8 */
extern struct weapon g_weapons[];       /* 0x11f6 */
extern int  g_current_weapon;           /* 0xe344 */

struct vec g_tunnel_dirs[8] = {         /* 0x0ad6 */
    { 0, -1 },
    { 1, -1 },
    { 1, 0 },
    { 1, 1 },
    { 0, 1 },
    { -1, 1 },
    { -1, 0 },
    { -1, -1 }
};
struct vec g_tunnel_sides[8] = {        /* 0x0af6: at right angles */
    { 1, 0 },
    { -1, -1 },
    { 0, 1 },
    { 1, -1 },
    { 1, 0 },
    { 1, 1 },
    { 0, -1 },
    { 1, -1 }
};
int g_tunnel_idle_steps = 0;            /* 0x0b16 */
struct tunnel g_tunnels[20];            /* 0xcd1e */
int g_tunnel_count;                     /* 0xcde6 */
int g_tunnels_left;                     /* 0xcde8 */
int g_tunnel_xmin;                      /* 0xcdea */
int g_tunnel_xmax;                      /* 0xcdec */
int g_tunnel_explodes;                  /* 0xcdee */
int g_tunnel_straight[20];              /* 0xcdf0: steps before a new direction */
extern int  g_field_left;               /* 0xef42 */
extern int  g_field_right;              /* 0xef3c */
extern int  g_walls_wrap;               /* 0x510e */
extern int  g_dirt_settle_defer;        /* 0x514c (exact meaning unconfirmed) */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  cfg_sound;                  /* 0xef46 */
extern double g_explosion_scale;        /* 0x50da */
extern int  (*g_get_pixel)(int x, int y);                       /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */

extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void speaker_off();                                      /* 0x4571:0168 */
extern void hit_tank(struct player *p, int damage, int hurt);   /* 0x3912:04b2 */
extern void sound(int freq);                                    /* 0:a281 */
extern void delay(int ms);                                      /* 0:9af6 */
extern void set_vga_color(int index, int r, int g, int b);      /* 0x456b:0005 */
extern void walk_disc(int x, int y, int r, void (*fn)(int x, int y));  /* 0x3c70:09ca */
extern double distance_squared(int x1, int y1, int x2, int y2); /* 0x3c70:002b */
extern void mark_dirt_radius(int x, int r);                     /* 0x162c:0078 */
extern void mark_dirt_columns(int x1, int x2);                  /* 0x162c:0104 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */
extern int  kb_poll_scan();                                     /* 0x21e6:0220 */
void tunnel_run(int x, int y);
void tunnel_step();

inline int is_dirt(int c)
{
    return c >= 0x50 && c <= 0x68;
}

/* digger_hit (251b:000a): a tank takes 10 damage; dirt starts the tunnels. */
void digger_hit(int x, int y)
{
    struct player *t;
    int n;

    if (g_hit_player != 0) {
        beep(200, 40);
        if (g_hit_was_shield != 0) {
            t = g_hit_player;
            hit_tank(t, 10, 0);
        } else
            hit_tank(g_hit_player, 10, 1);
        return;
    }
    if (!is_dirt((*g_get_pixel)(x, y))) {
        beep(200, 40);
        return;
    }
    if (x < g_field_left || x > g_field_right)
        return;
    n = g_weapons[g_current_weapon].tunnel_count;
    if (n < 0) {
        g_tunnel_explodes = 0;
        g_tunnels_left = n * -2;
    } else {
        g_tunnel_explodes = 1;
        g_tunnels_left = n;
    }
    if (cfg_sound != 0) {
        sound(100);
        delay(10);
        speaker_off();
    }
    g_dirt_settle_defer = 1;
    tunnel_run(x, y);
    mark_dirt_columns(g_tunnel_xmin, g_tunnel_xmax);
    g_dirt_settle_defer = 0;
    return;
}

/* laser_burn_pixel (251b:0120): walk_disc callback */
void laser_burn_pixel(int x, int y)
{
    if (random_below(2) == 1)
        (*g_put_pixel)(x, y, 200);
}

/* laser_burn_erase_pixel (251b:014d): walk_disc callback */
void laser_burn_erase_pixel(int x, int y)
{
    if ((*g_get_pixel)(x, y) == 200)
        draw_sky_pixel(x, y);
}

/* sandhog_explode (251b:017f): the charge at the end of a tunnel */
void sandhog_explode(int x, int y, int r)
{
    int i;

    if (cfg_sound != 0)
        sound(100);
    set_vga_color(200, 60, 10, 10);
    walk_disc(x, y, r, laser_burn_pixel);
    mark_dirt_radius(x, r);
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive != 0) {
            double dist;
            int damage;

            dist = sqrt(distance_squared(x, y, g_players[i].x, g_players[i].y));
            if (r > dist) {
                damage = (r - dist) * 100.0 / r;
                damage = (g_current_weapon + 1) * damage;
                hit_tank(&g_players[i], damage, 1);
            }
        }
    }
    walk_disc(x, y, r, laser_burn_erase_pixel);
    speaker_off();
    return;
}

/* laser_burn (251b:02a7): the same flash without damage */
void laser_burn(int x, int y, int r)
{
    if (cfg_sound != 0)
        sound(100);
    walk_disc(x, y, r, laser_burn_pixel);
    mark_dirt_radius(x, r);
    walk_disc(x, y, r, laser_burn_erase_pixel);
    speaker_off();
    return;
}

/* tunnel_widen (251b:0307): clear dirt on both sides of a tunnel head */
void tunnel_widen(int i)
{
    int x, y;

    x = g_tunnels[i].x - g_tunnel_sides[g_tunnels[i].dir].x;
    y = g_tunnels[i].y - g_tunnel_sides[g_tunnels[i].dir].y;
    if (is_dirt((*g_get_pixel)(x, y)))
        draw_sky_pixel(x, y);
    x = g_tunnels[i].x + g_tunnel_sides[g_tunnels[i].dir].x;
    y = g_tunnels[i].y + g_tunnel_sides[g_tunnels[i].dir].y;
    if (is_dirt((*g_get_pixel)(x, y)))
        draw_sky_pixel(x, y);
    return;
}

/* tunnel_pick_dir (251b:03f1): next step into a random neighbour that is dirt;
 * Sandhogs keep their direction for up to 20 steps. */
void tunnel_pick_dir(int i)
{
    int d, x, y, n;
    int open[8];
    int pick;

    n = 0;
    for (d = 0; d < 8; d++) {
        x = g_tunnels[i].x + g_tunnel_dirs[d].x;
        y = g_tunnels[i].y + g_tunnel_dirs[d].y;
        if (g_walls_wrap != 0) {
            if (x < g_field_left)
                x = g_field_right;
            else if (x > g_field_right)
                x = g_field_left;
        }
        pick = (*g_get_pixel)(x, y);
        if (is_dirt(pick)) {
            n++;
            open[d] = 1;
        } else
            open[d] = 0;
    }
    if (n == 0) {
        g_tunnels[i].next_x = g_tunnels[i].next_y = 0;
        return;
    }
    n = random_below(n) + 1;
    pick = 0;
    do {
        if (open[pick] != 0)
            n--;
        pick++;
    } while (n > 0);
    pick--;
    if (g_tunnel_explodes != 0 && open[g_tunnels[i].dir] != 0) {
        if (--g_tunnel_straight[i] < 1)
            g_tunnel_straight[i] = 20;
        else
            pick = g_tunnels[i].dir;
    }
    g_tunnels[i].dir = pick;
    g_tunnels[i].next_x = g_tunnels[i].x + g_tunnel_dirs[pick].x;
    if (g_tunnels[i].next_x < g_field_left)
        g_tunnels[i].next_x = g_field_right;
    else if (g_tunnels[i].next_x > g_field_right)
        g_tunnels[i].next_x = g_field_left;
    g_tunnels[i].next_y = g_tunnels[i].y + g_tunnel_dirs[pick].y;
    if (g_tunnels[i].next_x - 1 < g_tunnel_xmin)
        g_tunnel_xmin = g_tunnels[i].next_x - 1;
    if (g_tunnels[i].next_x + 1 > g_tunnel_xmax)
        g_tunnel_xmax = g_tunnels[i].next_x + 1;
    return;
}

/* tunnel_run (251b:05f8) */
void tunnel_run(int x, int y)
{
    int i;

    g_tunnel_xmin = x;
    g_tunnel_xmax = x;
    for (i = 0; i < 1; i++) {
        g_tunnels[i].x = x;
        g_tunnels[i].y = y;
        g_tunnel_straight[i] = 20;
        tunnel_pick_dir(i);
    }
    g_tunnel_count = 1;
    g_tunnels_left--;
    while (g_tunnel_count > 0) {
        tunnel_step();
        kb_poll_scan();
    }
    return;
}

/* tunnel_step (251b:0665): advance all heads; every 8th step may add one */
void tunnel_step()
{
    int i, n;

    for (i = 0; i < g_tunnel_count; i++)
        if (random_below(3) == 1)
            tunnel_widen(i);
    for (i = 0; i < g_tunnel_count; i++) {
        g_tunnels[i].x = g_tunnels[i].next_x;
        g_tunnels[i].y = g_tunnels[i].next_y;
        tunnel_pick_dir(i);
        draw_sky_pixel(g_tunnels[i].x, g_tunnels[i].y);
        if (g_tunnels[i].next_x == 0) {
            if (g_tunnel_explodes != 0)
                sandhog_explode(g_tunnels[i].x, g_tunnels[i].y,
                                g_explosion_scale * 10.0);
            g_tunnel_count--;
            g_tunnels[i].x = g_tunnels[g_tunnel_count].x;
            g_tunnels[i].y = g_tunnels[g_tunnel_count].y;
            g_tunnels[i].next_x = g_tunnels[g_tunnel_count].next_x;
            g_tunnels[i].next_y = g_tunnels[g_tunnel_count].next_y;
            g_tunnels[i].dir = g_tunnels[g_tunnel_count].dir;
            i--;
        }
    }
    if (g_tunnels_left <= 0)
        return;
    if (g_tunnel_count >= 20)
        return;
    if (++g_tunnel_idle_steps % 8 != 0)
        return;
    if (g_tunnel_count == 0)
        return;
    n = random_below(g_tunnel_count);
    g_tunnels[g_tunnel_count].x = g_tunnels[n].x;
    g_tunnels[g_tunnel_count].y = g_tunnels[n].y;
    g_tunnels[g_tunnel_count].dir = g_tunnels[n].dir + 1;
    if (g_tunnels[n].dir >= 7)
        g_tunnels[g_tunnel_count].dir = 0;
    g_tunnel_straight[g_tunnel_count] = 20;
    tunnel_pick_dir(g_tunnel_count);
    if (g_tunnels[g_tunnel_count].next_x == 0)
        return;
    g_tunnel_count++;
    g_tunnels_left--;
    g_tunnel_idle_steps = 0;
}
