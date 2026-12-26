/* dirt.cpp -- dirt weapons (Ghidra segment 25a0).
 *
 *     BCC -c -ml -N -v -vi dirt.cpp
 *
 * C++ because is_dirt() is an inline function: each use has its own parameter
 * slot ([bp-2e], [bp-30], ...) and its 0/1 result is built in ax and tested.
 */

struct player {
    char _p0[0x0e];
    int  x;                             /* +0x0e */
    char _p1[0x0a];
    int  color;                         /* +0x1a */
    int  red, green, blue;              /* +0x1c */
};
struct weapon {                         /* stride 0x34 */
    char _p0[0x18];
    int  radius;                        /* +0x18 */
    char _p1[0x1a];
};

extern struct weapon g_weapons[];       /* 0x11f6 */
extern struct player *g_dying_tank;     /* 0xdd58: tank turning to dirt, or 0 */
extern int  g_current_weapon;           /* 0xe344 */
extern int  g_wall_type;                /* 0x5154: 5 = concrete */
extern int  g_walls_wrap;               /* 0x510e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_field_left;               /* 0xef42 */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  cfg_sound;                  /* 0xef46 */
extern int  cfg_extra_dirt;             /* 0x50fc */
extern int  g_dirt_red, g_dirt_green, g_dirt_blue;      /* 0xdd4c */
extern double g_pixel_aspect;           /* 0x6e5a */
extern int  (*g_get_pixel)(int x, int y);               /* 0xeef8 */

int  g_unused_0b20 = 0;                 /* 0x0b20: no reference */

extern void beep(int freq, int ms);                     /* 0x4571:0007 */
extern void sound(int freq);                            /* 0:a281 */
extern void delay(int ms);                              /* 0:9af6 */
extern void speaker_off();                              /* 0x4571:0168 */
extern void draw_disc_ring(int x, int y, int r, int c0, int c1, int c2);
extern void walk_disc(int x, int y, int r, void (*fn)(int, int));
extern void draw_sky_pixel(int x, int y);               /* 0x32c2:1519 */
extern void draw_dirt_pixel(int x, int y);              /* 0x223a:0c20 */
extern void kb_poll_scan();                             /* 0x21e6:0220 */
extern void set_vga_color(int index, int r, int g, int b);  /* 0x456b:0005 */
extern int  random_below(int n);                        /* 0x2bf9:048b */
extern void mark_dirt_radius(int x, int r);             /* 0x162c:0078 */
extern void mark_dirt_columns(int x1, int x2);          /* 0x162c:0104 */
extern int  settle_dirt();                              /* 0x162c:0238 */
extern void draw_all_tanks();                     /* 0x3912:0465 */
extern void erase_tank(struct player *p);               /* 0x3912:015d */

inline int is_dirt(int c)
{
    return c >= 0x50 && c <= 0x68;
}

/* dirt_ball_hit (25a0:0009): a growing disc of dirt. */
int dirt_ball_hit(int x, int y)
{
    int n;
    int i;

    n = g_weapons[g_current_weapon].radius;
    for (i = 1; i < n; i++) {
        beep((i % 5 + 1) * 100, 10);
        draw_disc_ring(x, y, i, 0x50, 0x68, 0x50);
        kb_poll_scan();
    }
    mark_dirt_radius(x, n);
    draw_all_tanks();
    return settle_dirt();
}

/* dirt_charge_hit (25a0:0081): a wedge of dirt, upward, or sideways off a
 * concrete side wall; also the death in which a tank turns to dirt. */
void dirt_charge_hit(int x, int y)
{
    int n, c;
    double left, right, dleft, dright;
    int dir, side, rows;
    register int i, row;

    dir = -1;
    side = 0;
    if (g_dying_tank == 0) {
        walk_disc(x, y, 3, draw_sky_pixel);
        if (g_wall_type == 5) {
            if (y < g_field_top)
                dir = 1;
            else if (x < g_field_left) {
                side = 1;
                dir = 1;
            } else if (x > g_field_right) {
                side = 1;
                dir = -1;
            }
        }
    } else {
        for (n = 0; n < 50; n++) {
            double f = random_below(100) / 100.0;

            if (cfg_sound != 0)
                sound(random_below(200) + 100);
            set_vga_color(random_below(5) + g_dying_tank->color,
                          (int)(g_dying_tank->red * f + (1.0 - f) * g_dirt_red),
                          (int)(g_dying_tank->green * f + (1.0 - f) * g_dirt_green),
                          (int)(g_dying_tank->blue * f + (1.0 - f) * g_dirt_blue));
            if (cfg_sound != 0)
                speaker_off();
            delay(5);
            kb_poll_scan();
        }
    }
    rows = g_screen_bottom / 3;
    if (side == 0) {
        dleft = g_pixel_aspect;
        dright = dleft;
        left = x - 1;
        right = x + 1;
        row = y;
    } else {
        dleft = 1.0 / g_pixel_aspect;
        dright = dleft;
        left = y - 1;
        right = y + 1;
        row = x;
    }
    rows = cfg_extra_dirt ? g_screen_bottom : g_screen_bottom / 3;
    for (; rows > 0; rows--) {
        if (g_dying_tank != 0) {
            double f = random_below(100) / 100.0;

            set_vga_color(random_below(5) + g_dying_tank->color,
                          (int)(g_dying_tank->red * f + (1.0 - f) * g_dirt_red),
                          (int)(g_dying_tank->green * f + (1.0 - f) * g_dirt_green),
                          (int)(g_dying_tank->blue * f + (1.0 - f) * g_dirt_blue));
        }
        if (side == 0) {
            for (i = x; i <= right; i++) {
                if (g_walls_wrap != 0 && i > g_field_right) {
                    c = i - g_field_right + g_field_left - 1;
                    mark_dirt_columns(g_field_left, g_field_right);
                } else
                    c = i;
                if (g_field_left <= c && c <= g_field_right
                    && is_dirt((*g_get_pixel)(c, row))) {
                    right = c - 1;
                    if (x != right) {
                        dright = (right - x) / (row - y);
                        if (dright < 0.0)
                            dright = -dright;
                    }
                }
            }
            for (i = x; i >= left; i--) {
                if (g_walls_wrap != 0 && i < g_field_left) {
                    c = g_field_right - (g_field_left - i - 1);
                    mark_dirt_columns(g_field_left, g_field_right);
                } else
                    c = i;
                if (g_field_left <= i && i <= g_field_right
                    && is_dirt((*g_get_pixel)(i, row))) {
                    left = i + 1;
                    if (x != left) {
                        dleft = (left - x) / (row - y);
                        if (dleft < 0.0)
                            dleft = -dleft;
                    }
                }
            }
            mark_dirt_columns((int)left, (int)right);
        } else {
            for (i = y; i <= right; i++) {
                if (g_field_top <= i && i <= g_field_bottom
                    && is_dirt((*g_get_pixel)(row, i))) {
                    right = i - 1;
                    if (y != right) {
                        dright = (right - y) / (row - x);
                        if (dright < 0.0)
                            dright = -dright;
                    }
                }
            }
            for (i = y; i >= left; i--) {
                if (g_field_top <= i && i <= g_field_bottom
                    && is_dirt((*g_get_pixel)(row, i))) {
                    left = i + 1;
                    if (y != left) {
                        dleft = (left - y) / (row - x);
                        if (dleft < 0.0)
                            dleft = -dleft;
                    }
                }
            }
            mark_dirt_columns(row, row);
        }
        if (left == right)
            break;
        n = (int)(right - left + 1.0);
        c = n / 3;
        for (i = 0; i < c; i++) {
            int p = (int)(random_below(n) + left);

            if (cfg_sound != 0)
                sound(300);
            if (side == 0) {
                if (g_walls_wrap != 0) {
                    if (p < g_field_left)
                        p = g_field_right - (g_field_left - p - 1);
                    else if (p > g_field_right)
                        p = p - g_field_right + g_field_left - 1;
                }
                if (g_field_left <= p && p <= g_field_right)
                    draw_dirt_pixel(p, row);
            } else if (side == 1) {
                if (g_field_top <= p && p <= g_field_bottom)
                    draw_dirt_pixel(row, p);
            }
            if (cfg_sound != 0)
                speaker_off();
        }
        left -= dleft;
        right += dright;
        row += dir;
        if (side == 0) {
            if (dir == 1 && row == g_field_bottom)
                rows = 0;
            if (dir == -1 && row == g_field_top)
                rows = 0;
        } else {
            if (dir == 1 && row == g_field_right)
                rows = 0;
            if (dir == -1 && row == g_field_left)
                rows = 0;
        }
        kb_poll_scan();
    }
    if (g_dying_tank != 0) {
        mark_dirt_radius(g_dying_tank->x, 16);
        erase_tank(g_dying_tank);
    }
    settle_dirt();
    return;
}
