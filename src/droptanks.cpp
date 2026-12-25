/* droptanks.cpp -- falling tanks (Ghidra segment 2975).
 *
 *     BCC -c -ml -N -v -vi droptanks.cpp
 *
 * C++: abs() of <stdlib.h> is an inline function there, and draw_tank(t, 1, 0)
 * after a fall is one too.
 */
#include <stdlib.h>
#include <dos.h>

struct player {                         /* stride 0xca */
    char _p00[4];
    int  f04, f06;                      /* +0x04: base of the barrel */
    int  half_width;                    /* +0x08 */
    char _p0a[2];
    int  parachute_open;                /* +0x0c */
    int  x, y;                          /* +0x0e */
    int  f12, f14;                      /* +0x12: end of the barrel */
    char _p16[2];
    int  alive;                         /* +0x18 */
    int  color;                         /* +0x1a */
    char _p1c[0x0c];
    int  parachutes_on;                 /* +0x28 */
    char _p2a[2];
    int  parachute_threshold;           /* +0x2c: open only if the damage is higher */
    char _p2e[0x66];
    int  f94;                           /* +0x94 */
    char _p96[0x0a];
    int  number;                        /* +0xa0 */
    long health;                        /* +0xa2 */
    char _pa6[0x0c];
    int  *items;                        /* +0xb2 */
    char _pb6[0x14];
};

extern player g_players[];              /* 0xd568 */
extern player *g_current_player;        /* 0x5182 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  cfg_damage_tanks_on_impact; /* 0x5114 */
extern int  cfg_falling_delay;          /* 0x5116 */
extern int  g_wind;                     /* 0x515a */
extern int  g_fall_damage_per_step;     /* 0x5164 */
extern int  g_item_parachute;           /* 0xd554 */
extern int  g_tanks_settling;           /* 0xdd5c */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_field_right;              /* 0xef3c */
extern int  g_field_left;               /* 0xef42 */
extern unsigned (*g_get_pixel)(int x, int y);                   /* 0xeef8 */

int  g_fall_ticks = 0;                  /* 0x1c68 */
int  g_unsupported[10];                 /* 0xce58 */
int  g_has_fallen[10];                  /* 0xce6c */
int  g_fall_damage[10];                 /* 0xce80 */

extern void draw_tank(player *p, int mode, int f);              /* 0x3912:0007 */
extern void update_barrel(player *p);                           /* 0x3912:021f */
extern void hit_tank(player *p, int damage, int f);             /* 0x3912:04b2 */
extern void draw_barrel_line(int x1, int y1, int x2, int y2, int color, int limit); /* 0x3912:08d5 */
extern void mark_dirt_radius(int x, int radius);                /* 0x162c:0078 */
extern void settle_dirt();                                      /* 0x162c:0238 */
extern void player_damage(player *p, int damage, int f);        /* 0x2a16:0fe8 */
extern int  next_player(int *cursor, player **p);               /* 0x2a16:1606 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */

int find_unsupported_tanks();
int fall_step();

inline void redraw_tank(player *p)
{
    draw_tank(p, 1, 0);
}

/* drop_tanks (2975:0008) */
int drop_tanks()
{
    int any_fell;
    int cursor;
    player *t;
    int old_x[10];
    int i;

    any_fell = 0;
    cursor = 0;
    g_tanks_settling = 1;
    for (i = 0; i < cfg_maxplayers; i++) {
        old_x[i] = g_players[i].x;
        g_has_fallen[i] = g_fall_damage[i] = 0;
        g_players[i].parachute_open = 0;
    }
    while (find_unsupported_tanks() > 0) {
        any_fell = 1;
        while (fall_step() == 0)
            ;
    }
    g_tanks_settling = 0;
    if (any_fell == 0)
        return any_fell;
    while (next_player(&cursor, &t) != 0) {
        if (g_has_fallen[t->number] != 0) {
            if (t->parachute_open != 0) {
                t->items[g_item_parachute]--;
                if (t->items[g_item_parachute] <= 0) {
                    t->items[g_item_parachute] = 0;
                    t->parachutes_on = 0;
                }
                draw_tank(t, 0, 1);
                t->parachute_open = 0;
            }
            t->f12 = t->f14 = 0;
            update_barrel(t);
            redraw_tank(t);
            mark_dirt_radius(old_x[t->number], 16);
            mark_dirt_radius(t->x, 16);
        }
    }
    settle_dirt();
    drop_tanks();
    return any_fell;
}

/* predict_fall_damage (2975:01a6) */
int predict_fall_damage(player *p)
{
    int count, step, left;
    int y, damage;
    int ground[21];
    int i, x;

    damage = 0;
    x = p->x;
    y = p->y;
    for (;;) {
        if (p->y == g_field_bottom)
            break;
        count = 0;
        for (i = -p->half_width; p->half_width >= i; i++) {
            int c;

            c = (*g_get_pixel)(x + i, y + 1);
            if (c >= 0x69)
                ground[p->half_width + i] = 0;
            else {
                ground[p->half_width + i] = 1;
                count++;
            }
        }
        if (count > 2)
            break;
        if (ground[p->half_width - 1] == 1 || ground[p->half_width] == 1
            || ground[p->half_width + 1] == 1)
            break;
        if (count == 0)
            step = 0;
        else {
            left = 0;
            for (i = 0; p->half_width > i; i++)
                if (ground[i] != 0)
                    left++;
            if (left == 0)
                step = -1;
            else
                step = 1;
            if (count == 2 && left == 1)
                break;
        }
        y++;
        x += step;
        if (g_field_left + 9 > x)
            x = g_field_left + 9;
        if (g_field_right - 9 < x)
            x = g_field_right - 9;
        damage += g_fall_damage_per_step;
    }
    return damage;
}

/* find_unsupported_tanks (2975:0318): returns how many tanks have to fall */
int find_unsupported_tanks()
{
    int total, count, left;
    int ground[21];
    int i, j;

    total = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        g_unsupported[i] = 0;
        if (g_players[i].alive == 0)
            continue;
        if (g_players[i].y == g_field_bottom)
            continue;
        count = 0;
        for (j = -g_players[i].half_width; g_players[i].half_width >= j; j++) {
            int c;

            c = (*g_get_pixel)(g_players[i].x + j, g_players[i].y + 1);
            if (c >= 0x69)
                ground[g_players[i].half_width + j] = 0;
            else {
                ground[g_players[i].half_width + j] = 1;
                count++;
            }
        }
        if (count > 2)
            continue;
        if (ground[g_players[i].half_width - 1] == 1 || ground[g_players[i].half_width] == 1
            || ground[g_players[i].half_width + 1] == 1)
            continue;
        if (count == 2) {
            left = 0;
            for (j = 0; g_players[i].half_width >= j; j++)
                if (ground[j] != 0)
                    left++;
            if (count == 2 && left == 1)
                continue;
        }
        total++;
        g_unsupported[i] = 1;
    }
    return total;
}

/* fall_step (2975:048c): one pixel for every falling tank; returns how many
 * have landed. The two g_get_pixel calls for the drift of a parachute have
 * their arguments in the wrong order in the shipped program. */
int fall_step()
{
    int i, done;
    player *t;
    int count, step, left;
    int cursor;
    int ground[21];
    player *hit[10];
    int landed[10];

    done = 0;
    cursor = 0;
    g_fall_ticks++;
    while (next_player(&cursor, &t) != 0) {
        landed[t->number] = 0;
        if (g_unsupported[t->number] == 0)
            continue;
        if (t->parachute_open != 0 && g_fall_ticks % 2 == 0)
            continue;
        hit[t->number] = 0;
        if (t->y == g_field_bottom) {
            done++;
            landed[t->number] = 1;
            continue;
        }
        count = 0;
        for (i = -t->half_width; t->half_width >= i; i++) {
            int c;

            c = (*g_get_pixel)(t->x + i, t->y + 1);
            if (c >= 0x69)
                ground[t->half_width + i] = 0;
            else {
                if (c < 0x50)
                    hit[t->number] = &g_players[c / 8];
                ground[t->half_width + i] = 1;
                count++;
            }
        }
        if (count > 2) {
            landed[t->number] = 1;
            done++;
            continue;
        }
        if (ground[t->half_width - 1] == 1 || ground[t->half_width] == 1
            || ground[t->half_width + 1] == 1) {
            landed[t->number] = 1;
            done++;
            continue;
        }
        if (count == 0)
            step = 0;
        else {
            left = 0;
            for (i = 0; t->half_width >= i; i++)
                if (ground[i] != 0)
                    left++;
            if (left == 0)
                step = -1;
            else
                step = 1;
            if (count == 2 && left == 1) {
                landed[t->number] = 1;
                done++;
                continue;
            }
        }
        if (count > 0)
            beep(200, 5);
        draw_tank(t, 0, 1);
        if (g_has_fallen[t->number] == 0) {
            mark_dirt_radius(t->x, 16);
            draw_barrel_line(t->f94 * t->f04 + t->x, t->y + t->f06, t->f12, t->f14,
                             t->color + 4, 0x78);
            g_has_fallen[t->number] = 1;
            if (t->parachutes_on != 0 && t->health > 0) {
                if (t->items[g_item_parachute] <= 0) {
                    t->items[g_item_parachute] = 0;
                    t->parachutes_on = 0;
                } else if (t->parachute_threshold == 0
                           || predict_fall_damage(t) > t->parachute_threshold) {
                    beep(2000, 30);
                    set_vga_color(t->color + 6, 63, 63, 63);
                    t->parachute_open = 1;
                }
            }
        }
        t->y++;
        t->x += step;
        if (t->parachute_open != 0 && abs(g_wind) > 10) {
            int chance;

            chance = abs(g_wind) * 200.0 / 200.0;
            if (random_below(100) < chance) {
                if (g_wind < 0)
                    step = -1;
                else
                    step = 1;
                if ((*g_get_pixel)(t->y, t->x + (t->half_width + 1) * step) >= 0x69
                    && (*g_get_pixel)(t->y - 1, t->x + (t->half_width + 1) * step) >= 0x69)
                    t->x += step;
            }
        }
        if (t->x < g_field_left + 9)
            t->x = g_field_left + 9;
        if (t->x > g_field_right - 9)
            t->x = g_field_right - 9;
        draw_tank(t, 0, 0);
        if (t->parachute_open == 0) {
            g_fall_damage[t->number] += g_fall_damage_per_step;
            if (cfg_damage_tanks_on_impact == 0)
                player_damage(t, g_fall_damage_per_step, 1);
        } else {
            if (cfg_damage_tanks_on_impact == 0)
                player_damage(t, 0, 1);
            delay(20);
        }
    }
    if (done != 0) {
        cursor = 0;
        while (next_player(&cursor, &t) != 0) {
            if (landed[t->number] != 0) {
                beep(200, 30);
                if (cfg_damage_tanks_on_impact != 0)
                    player_damage(t, g_fall_damage[t->number], 1);
                if (hit[t->number] != 0) {
                    player *old;

                    old = g_current_player;
                    g_current_player = t;
                    beep(200, 30);
                    hit_tank(hit[t->number], g_fall_damage[t->number] + 50, 1);
                    g_current_player = old;
                    player_damage(t, g_fall_damage[t->number] / 2 + 10, 1);
                }
            }
        }
    } else if (cfg_falling_delay > 0)
        delay(cfg_falling_delay);
    return done;
}
