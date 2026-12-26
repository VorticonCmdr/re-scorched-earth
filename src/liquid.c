/* liquid.c -- Napalm, Hot Napalm and Liquid Dirt (Ghidra segment 36e6).
 *
 *     BCC -c -ml -N -v liquid.c
 *
 * The liquid is a list of drops, ordered from the lowest on the screen up.
 */
#include <math.h>

struct player {                         /* stride 0xca */
    char _p00[0x0e];
    int  x, y;                          /* +0x0e */
    int  tip_x, tip_y;                  /* +0x12 */
    int  _p16;
    int  alive;                         /* +0x18 */
    char _p1a[0xca - 0x1a];
};
struct weapon { char _p00[0x18]; int size; char _p1a[0x1a]; };
struct point { int x, y; };
struct drop { int x, y, next; };        /* next: 0 = last, -1 = free */

extern struct player g_players[];       /* 0xd568 */
extern struct player *g_current_player; /* 0x5182 */
extern struct weapon g_weapons[];       /* 0x11f6 */
extern int  g_current_weapon;           /* 0xe344 */
extern int  g_impact_x, g_impact_y;     /* 0xe346 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_walls_wrap;               /* 0x510e */
extern int  g_wind;                     /* 0x515a */
extern int  g_flicker_green;            /* 0x567e */
extern int  g_flicker_blue;             /* 0x5680 */
extern int  g_liquid_color;             /* 0xe702 */
extern struct point g_liquid_points[];  /* 0xe704: every 20th drop burns */
extern struct drop g_drops[];           /* 0xe754: 1 to 100 */
extern int  g_liquid_free;                /* 0xe9b2 */
extern int  g_drop_next;                /* 0xe9b4 */
extern int  g_drop_wrapped;             /* 0xe9b6 */
extern int  g_liquid_point_count;       /* 0xe9b8 */
extern int  g_liquid_head;              /* 0xe9ba */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  (*g_get_pixel)();           /* 0xeef8 */
extern void (*g_put_pixel)();           /* 0xeef4 */
extern void (*g_palette_rotate)();      /* 0xef04 */
extern void set_vga_color();            /* 0x456b:0005 */
extern int  random_below();             /* 0x2bf9:048b */
extern void draw_dirt_pixel();          /* 0x223a:0c20 */
extern void draw_sky_pixel();           /* 0x32c2:1519 */
extern void set_flame_palette();        /* 0x1d4f:00cc */
extern void draw_flame();               /* 0x1d4f:014e */
extern int  kb_poll_scan();             /* 0x21e6:0220 */
extern void beep();                     /* 0x4571:0007 */
extern double distance_squared();       /* 0x3c70:002b */
extern void hit_tank();                 /* 0x3912:04b2 */
extern void delay();                    /* 0:9af6 */
extern void mark_dirt_columns();        /* 0x162c:0104 */
extern void settle_dirt();              /* 0x162c:0238 */
int liquid_first_drop(), liquid_flow_dir(), liquid_compare_drops();

/* liquid_alloc_drop (36e6:000b): a free drop (1..100), or -1.  Before the pool
 * wraps it just bumps a cursor; after that it looks for a free one. */
liquid_alloc_drop()
{
    int d;

    if (g_liquid_free == 0)
        return -1;
    if (g_drop_wrapped == 0) {
        d = g_drop_next;
        if (++g_drop_next >= 0x65) {
            g_drop_next = 1;
            g_drop_wrapped = 1;
        }
    } else {
        while (g_drops[g_drop_next].next != -1) {
            if (++g_drop_next >= 0x65)
                g_drop_next = 1;
        }
        d = g_drop_next;
    }
    g_liquid_free--;
    return d;
}

/* liquid_add_drop (36e6:007a): 1 if the pool is full */
int liquid_add_drop(x, y)
int x, y;
{
    register int d, q;

    d = liquid_alloc_drop();
    if (d < 0)
        return 1;
    g_drops[d].x = x;
    g_drops[d].y = y;
    if (g_liquid_head == 0 || liquid_compare_drops(d, g_liquid_head) < 0) {
        g_drops[d].next = g_liquid_head;
        g_liquid_head = d;
    } else {
        for (q = g_liquid_head; g_drops[q].next != 0; q = g_drops[q].next) {
            if (g_drops[q].next == q)
                return 1;
            if (liquid_compare_drops(d, g_drops[q].next) < 0)
                break;
        }
        g_drops[d].next = g_drops[q].next;
        g_drops[q].next = d;
    }
    return 0;
}

/* napalm_flicker (36e6:013e) */
void napalm_flicker()
{
    g_flicker_green += random_below(18) + 2;
    if (g_flicker_green >= 40)
        g_flicker_green -= 40;
    g_flicker_blue += random_below(8) + 2;
    if (g_flicker_blue >= 10)
        g_flicker_blue -= 10;
    set_vga_color(g_liquid_color, 63, g_flicker_green + 10, g_flicker_blue + 10);
}

/* napalm_hit (36e6:01a0) */
void napalm_hit(hit_x, hit_y)
int hit_x, hit_y;
{
    int size, j, c, count;
    int min_x, min_y, max_x, max_y;
    int full, steps;
    register int i, nx;

    full = 0;
    steps = 0;
    size = g_weapons[g_current_weapon].size;
    if (size < 0) {
        size = -size;
        g_liquid_color = 0x50;
    } else {
        g_liquid_color = 0xfe;
        set_vga_color(g_liquid_color, 60, 20, 20);
    }
    if (size > 20)
        size = 20;
    if (hit_x < g_field_left || hit_x > g_field_right)
        return;
    if (g_impact_x == 0) {
        g_impact_x = g_current_player->tip_x;
        g_impact_y = g_current_player->tip_y;
    }
    min_x = max_x = g_impact_x;
    min_y = max_y = g_impact_y;
    g_liquid_free = 99;
    g_drop_next = 2;
    g_drop_wrapped = 0;
    g_liquid_head = 1;
    g_liquid_points[0].x = g_impact_x;
    g_liquid_points[0].y = g_impact_y;
    g_drops[1].x = g_impact_x;
    g_drops[1].y = g_impact_y;
    g_drops[1].next = 0;
    if (g_liquid_color == 0x50)
        draw_dirt_pixel(g_impact_x, g_impact_y);
    else
        (*g_put_pixel)(g_impact_x, g_impact_y, g_liquid_color);
    g_liquid_point_count = 1;
    i = 0;
    count = 0;
    while (g_liquid_point_count < size && full == 0) {
        int dir, d, ny, x, y;

        nx = 0;
        if (++steps > 1000)
            full = 1;
        d = liquid_first_drop();
        if (d == 0)
            break;
        dir = liquid_flow_dir(g_drops[d].x, g_drops[d].y);
        x = g_drops[d].x;
        y = g_drops[d].y;
        if (dir == 2) {
            int above;

            above = (*g_get_pixel)(x, y - 1);
            if (y > g_field_top && above != g_liquid_color && above >= 0x69) {
                nx = x;
                ny = y - 1;
            }
        } else if (dir == 0) {
            nx = x;
            ny = y + 1;
        } else {
            nx = x + dir;
            ny = y;
            if (g_walls_wrap == 0) {
                if (nx < g_field_left)
                    nx = g_field_left;
                else if (nx > g_field_right)
                    nx = g_field_right;
            } else {
                if (nx < g_field_left)
                    nx = g_field_right;
                else if (nx > g_field_right)
                    nx = g_field_left;
            }
        }
        if (nx != 0) {
            if (g_liquid_color == 0x50)
                draw_dirt_pixel(nx, ny);
            else
                (*g_put_pixel)(nx, ny, g_liquid_color);
            if (nx < min_x)
                min_x = nx;
            if (nx > max_x)
                max_x = nx;
            if (ny < min_y)
                min_y = ny;
            if (ny > max_y)
                max_y = ny;
            full = liquid_add_drop(nx, ny);
            if (++count >= 20) {
                count = 0;
                g_liquid_points[g_liquid_point_count].x = nx;
                g_liquid_points[g_liquid_point_count].y = ny;
                g_liquid_point_count++;
            }
        }
        if ((count & 1) && g_liquid_color != 0x50)
            napalm_flicker();
        if (liquid_flow_dir(x, y) == 2) {
            c = (*g_get_pixel)(x, y - 1);
            if (y <= g_field_top || c < 0x69 || c == g_liquid_color) {
                if (g_liquid_head != d)
                    g_drops[g_liquid_head].next = g_drops[d].next;
                else
                    g_liquid_head = g_drops[g_liquid_head].next;
                g_drops[d].next = -1;
                g_liquid_free++;
            } else
                ;
        } else
            ;
    }
    if (g_liquid_color == 0x50)
        return;
    set_flame_palette();
    for (i = 0; i < g_liquid_point_count; i++) {
        draw_flame(g_liquid_points[i].x, g_liquid_points[i].y);
        if (g_liquid_points[i].x - 45 < min_x)
            min_x = g_liquid_points[i].x - 45;
        if (g_liquid_points[i].x + 45 > max_x)
            max_x = g_liquid_points[i].x + 45;
        if (g_liquid_points[i].y - 30 < min_y)
            min_y = g_liquid_points[i].y - 30;
        if (g_liquid_points[i].y + 20 > max_y)
            max_y = g_liquid_points[i].y + 20;
        (*g_palette_rotate)(0xaa, 30);
        kb_poll_scan();
        beep(random_below(50), 0);
        for (j = 0; j < cfg_maxplayers; j++) {
            if (g_players[j].alive != 0) {
                double dist;

                dist = sqrt(distance_squared(g_liquid_points[i].x, g_liquid_points[i].y,
                                             g_players[j].x, g_players[j].y));
                if (size > 15) {
                    if (dist < 40.0)
                        hit_tank(&g_players[j], (int)(50.0 - dist), 1);
                } else {
                    if (dist < 25.0)
                        hit_tank(&g_players[j], (int)(30.0 - dist), 1);
                }
            }
        }
    }
    for (i = 0; i < 50; i++) {
        (*g_palette_rotate)(0xaa, 30);
        delay(5);
        kb_poll_scan();
        beep(random_below(50), 0);
    }
    for (j = min_y; j <= max_y; j++)
        for (i = min_x; i <= max_x; i++) {
            nx = i;                     /* wrapped, but then not used */
            if (nx < g_field_left)
                nx = g_field_right - (g_field_left - nx - 1);
            else if (nx > g_field_right)
                nx = nx - g_field_right + g_field_left - 1;
            c = (*g_get_pixel)(i, j);
            if (c >= 0xaa)
                draw_sky_pixel(i, j);
        }
    mark_dirt_columns(min_x, max_x);
    settle_dirt();
    return;
}

/* liquid_first_drop (36e6:0757) */
int liquid_first_drop()
{
    return g_liquid_head;
}

/* liquid_flow_dir (36e6:076c): 0 down, -1 left, 1 right, 2 nowhere */
int liquid_flow_dir(x, y)
int x, y;
{
    int left, right;
    register int nx, c;

    if (y < g_field_bottom) {
        c = (*g_get_pixel)(x, y + 1);
        if (c != g_liquid_color && c >= 0x69)
            return 0;
    }
    nx = x - 1;
    if (g_walls_wrap != 0 && nx < g_field_left)
        nx = g_field_right;
    c = (*g_get_pixel)(nx, y);
    left = nx >= g_field_left && c != g_liquid_color && c >= 0x69;
    nx = x + 1;
    if (g_walls_wrap != 0 && nx > g_field_right)
        nx = g_field_left;
    c = (*g_get_pixel)(nx, y);
    right = nx <= g_field_right && c != g_liquid_color && c >= 0x69;
    if (left != 0 && right != 0)
        return g_wind <= 0 ? -1 : 1;
    if (left != 0)
        return -1;
    if (right != 0)
        return 1;
    return 2;
}

/* liquid_compare_drops (36e6:0861): lower on the screen first, then smaller x */
int liquid_compare_drops(a, b)
int a, b;
{
    int d;

    d = g_drops[b].y - g_drops[a].y;
    return d == 0 ? g_drops[a].x - g_drops[b].x : d;
}
