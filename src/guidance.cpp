/* guidance.cpp -- guided shots, the power solver of the computer players, and
 * an unused sine landscape (Ghidra segment 2e50).
 *
 *     BCC -c -ml -N -v -vi guidance.cpp
 */
#include <math.h>
#include "land.h"

struct player {                         /* stride 0xca */
    char _p00[2];
    int  f02;                           /* +0x02: length of the barrel */
    int  f04, f06;                      /* +0x04: base of the barrel */
    char _p08[6];
    int  x, y;                          /* +0x0e */
    char _p12[6];
    int  alive;                         /* +0x18 */
    char _p1a[0x18];
    int  aim_angle;                     /* +0x32 */
    char _p34[0x60];
    int  facing;                        /* +0x94 */
    char _p96[0x0c];
    long max_power;                     /* +0xa2 */
    char _pa6[0x24];
};

struct projectile {                     /* stride 0x6c */
    int  x, y;                          /* +0x00 */
    double vx, vy;                      /* +0x04 */
    double px, py;                      /* +0x14 */
    char _p24[6];
    player *owner;                      /* +0x2a */
    char _p2e[0x10];
    player *target;                     /* +0x3e */
    char _p42[2];
    int  target_x, target_y;            /* +0x44 */
    char _p48[4];
    int  (*step)();                     /* +0x4c: runs before each step */
    char _p50[0x16];
    int  side_x, side_y;                /* +0x66: signs of the distance at the start */
    int  explode_on_pass;               /* +0x6a */
};

extern player g_players[];              /* 0xd568 */
extern projectile *g_projectiles;       /* 0xceb8 */
extern int  g_projectile_index;         /* 0xe4da */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern double cfg_gravity;              /* 0x512a */
extern int  g_wind;                     /* 0x515a */
extern int  g_heat_range;               /* 0x5186 */
extern double g_pixel_aspect;           /* 0x6e5a */
extern double g_step_time;              /* 0xceac */
extern int  g_item_no_guidance;         /* 0xd548 */
extern int  g_item_lazy_boy;            /* 0xd552 */
extern player *g_hit_player;            /* 0xe1e4 */
extern int  g_hit_was_shield;           /* 0xe1e8 */
extern double g_shot_vx, g_shot_vy;     /* 0xe4dc, 0xe4e4 */
extern int  g_field_top;                /* 0xef40 */
extern int  (*g_get_pixel)(int x, int y);                       /* 0xeef8 */

extern int  int_distance(int x1, int y1, int x2, int y2);       /* 0x1fa0:000f */
extern void erase_shot();                                       /* 0x1a4a:211c */
extern void detonate_shot(int x, int y);                        /* 0x1a4a:2228 */
extern void free_projectile(int i);                             /* 0x1a4a:2827 */
extern void move_shot_to(int x, int y);                         /* 0x1a4a:1f5a */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void mark_dirt_columns(int x1, int x2);                  /* 0x162c:0104 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern double random_gauss();                                   /* 0x2bf9:0275 */

#define SHOT g_projectiles[g_projectile_index]
#define DEGREES 0.017453293

double g_lazy_boy_steps = 0.0;          /* 0x31f4 */
int    g_wave_count = 0;                /* 0x322c */
double g_wave_frequency[10];            /* 0xcf90 */
double g_wave_height[10];               /* 0xcfe0 */
double g_wave_phase[10];                /* 0xd030 */

/* heat_find_target (2e50:0001): the first living tank within the range */
int heat_find_target(int x, int y)
{
    player *p;
    int i;

    for (i = 0; i < cfg_maxplayers; i++) {
        p = &g_players[i];
        if (SHOT.owner != p && p->alive != 0
            && int_distance(x, y, p->x, p->y) < g_heat_range) {
            SHOT.target = p;
            SHOT.target_x = p->x;
            SHOT.target_y = p->y;
            return 1;
        }
    }
    return 0;
}

/* lazy_boy_step (2e50:00cf): straight to the target, up over land, or
 * through it */
int lazy_boy_step()
{
    int x, y;
    double px, py;
    double dx, dy;
    int ix, iy;
    int nx, ny;
    int c;
    double longest;

    g_lazy_boy_steps = g_step_time * 500.0;
    px = SHOT.px;
    py = SHOT.py;
    x = px;
    y = py;
    while (g_lazy_boy_steps > 0.0) {
        dx = SHOT.target_x - px;
        dy = SHOT.target_y - py;
        longest = dx;
        if (longest < 0.0)
            longest = -longest;
        if (-dy > longest)
            longest = -dy;
        if (dy > longest)
            longest = dy;
        if (longest == 0.0)
            return 0;
        dx /= longest;
        dy /= longest;
        nx = px + dx;
        ny = py + dy;
        ix = nx - (int)px;
        iy = ny - (int)py;
        if (ix == 0 && iy == 0) {
            px += dx;
            py += dy;
        } else {
            c = (*g_get_pixel)(nx, ny);
            if (c < 0x69 && &g_players[c / 8] != SHOT.target) {
                if (ix != 0) {
                    if (y == g_field_top) {
                        iy = 0;
                        dy = 0.0;
                    } else {
                        dy = -1.0;
                        dx = 0.0;
                        iy = -1;
                        ix = 0;
                    }
                    c = (*g_get_pixel)(x + ix, y + iy);
                    if (c > 0x69 || &g_players[c / 8] == SHOT.target)
                        goto advance;
                }
                if (c < 0x50) {
                    g_hit_player = &g_players[c / 8];
                    if (c % 8 == 5)
                        g_hit_was_shield = 1;
                    if (SHOT.owner != g_hit_player || g_hit_was_shield == 0) {
                        erase_shot();
                        detonate_shot(x, y);
                        free_projectile(g_projectile_index);
                        return 0;
                    }
                }
                beep(1000, 10);
                mark_dirt_columns(x + ix, x + ix);
                draw_sky_pixel(x + ix, y + iy);
            }
advance:
            px += dx;
            py += dy;
            x = nx = x + ix;
            y = ny = y + iy;
            SHOT.vx = ix;
            SHOT.vy = iy;
            g_shot_vx = ix;
            g_shot_vy = iy;
            c = (*g_get_pixel)(x, y);
            if (c < 0x50) {
                g_hit_player = &g_players[c / 8];
                if (c % 8 == 5)
                    g_hit_was_shield = 1;
                if (SHOT.owner != g_hit_player || g_hit_was_shield == 0) {
                    detonate_shot(x, y);
                    free_projectile(g_projectile_index);
                    return 0;
                }
                g_hit_player = 0;
                g_hit_was_shield = 0;
            }
            if (SHOT.target_x == x && SHOT.target_y == y) {
                detonate_shot(x, y);
                free_projectile(g_projectile_index);
                return 0;
            }
            move_shot_to(x, y);
        }
        g_lazy_boy_steps -= 1.0;
    }
    SHOT.x = x;
    SHOT.y = y;
    SHOT.px = px;
    SHOT.py = py;
    return 0;
}

/* solve_power (2e50:05e9): the power to hit a point with the angle of p.
 * -1 = out of reach, -2 = never with this angle. Without `keep_angle` the
 * angle of the player is raised until there is a solution. */
int solve_power(player *p, int target_x, int target_y, int keep_angle)
{
    double dx, dy;
    double angle, wind_angle;
    double c;
    double x, y;
    double power;
    double gravity, wind;
    double d;
    double tilt;
    int facing;

    if (p->aim_angle < 90)
        facing = 1;
    else if (p->aim_angle > 90)
        facing = -1;
    else
        facing = p->facing;
retry:
    wind = g_wind / 2000.0;
    gravity = cfg_gravity;
    if (p->aim_angle <= 90)
        angle = p->aim_angle * DEGREES;
    else
        angle = (180 - p->aim_angle) * DEGREES;
    y = p->y + p->f06 - sin(angle) * p->f02;
    x = p->x + p->f04 * facing + cos(p->aim_angle * DEGREES) * p->f02;
    dx = target_x - x;
    if (dx < 0.0) {
        dx *= -1.0;
        wind *= -1.0;
    }
    dy = y - target_y;
    dx /= g_pixel_aspect;
    if (wind != 0.0 && dx != 0.0) {
        wind_angle = atan(wind / gravity);
        tilt = atan(dy / dx) - wind_angle;
        d = sqrt(dx * dx + dy * dy);
        gravity = sqrt(gravity * gravity + wind * wind);
        angle = angle - wind_angle;
        dx = cos(tilt) * d;
        dy = sin(tilt) * d;
    }
    c = cos(angle);
    c = c * c;
    d = 2.0 * c * (tan(angle) * dx - dy);
    if (d == 0.0) {
        if (keep_angle == 0) {
            p->aim_angle++;
            goto retry;
        }
        return -2;
    }
    power = gravity * dx * dx / d;
    if (power < 0.0) {
        power *= -1.0;
        if (keep_angle != 0)
            return -1;
    }
    power = sqrt(power) * 50.0;
    if (keep_angle != 0 && p->max_power * 10 < power)
        return -1;
    return power;
}

/* homing_step (2e50:099c): Heat and Vert Guidance */
int homing_step()
{
    double distance;
    double px, py;
    double dx, dy;
    double pull;
    int passed;

    passed = 0;
    px = SHOT.px;
    py = SHOT.py;
    dx = SHOT.target_x - px;
    dy = py - SHOT.target_y;
    if (SHOT.side_x != 0) {
        if (dx < 0.0 && SHOT.side_x < 0)
            passed = 1;
        else if (dx > 0.0 && SHOT.side_x > 0)
            passed = 1;
    }
    if (SHOT.side_y != 0) {
        if (dy < 0.0 && SHOT.side_y > 0)
            passed = 1;
        else if (dy > 0.0 && SHOT.side_y < 0)
            passed = 1;
    }
    if (passed != 0) {
        if (SHOT.explode_on_pass == 1) {
            erase_shot();
            detonate_shot(px, py);
            free_projectile(g_projectile_index);
            return 0;
        }
        SHOT.step = 0;
    } else {
        distance = dx * dx + dy * dy;
        if (distance >= 0.001) {
            distance = sqrt(distance);
            pull = 10000.0 * g_step_time / sqrt(distance);
            SHOT.vx = SHOT.vx + pull * dx;
            SHOT.vy = SHOT.vy + pull * dy;
        }
    }
    return 1;
}

/* horz_guidance_step (2e50:0c30) */
int horz_guidance_step()
{
    double distance;
    double px, py;
    double dx, dy;
    double pull;
    int passed;

    passed = 0;
    px = SHOT.px;
    py = SHOT.py;
    dx = SHOT.target_x - px;
    dy = py - SHOT.target_y;
    if (SHOT.side_x != 0) {
        if (dx < 0.0 && SHOT.side_x < 0)
            passed = 1;
        else if (dx > 0.0 && SHOT.side_x > 0)
            passed = 1;
    }
    if (SHOT.side_y != 0) {
        if (dy < 0.0 && SHOT.side_y > 0)
            passed = 1;
        else if (dy > 0.0 && SHOT.side_y < 0)
            passed = 1;
    }
    if (passed != 0) {
        if (SHOT.explode_on_pass == 1) {
            erase_shot();
            detonate_shot(px, py);
            free_projectile(g_projectile_index);
            return 0;
        }
        SHOT.step = 0;
    } else {
        distance = dx * dx + dy * dy;
        if (distance >= 0.001) {
            distance = sqrt(distance);
            pull = g_step_time / sqrt(distance) * 15000.0;
            SHOT.vx = SHOT.vx + pull * dx;
            SHOT.vy = SHOT.vy + pull * dy;
        }
    }
    return 1;
}

/* is_guidance_item (2e50:0ec1) */
int is_guidance_item(int item)
{
    return g_item_no_guidance < item && item <= g_item_lazy_boy;
}

/* sine_land_choose_waves (2e50:0ee9): unused */
void sine_land_choose_waves(int width, int height)
{
    double lowest, frequency, highest;
    int smallest, most, shortest;
    int rest;

    smallest = 10;
    most = 5;
    shortest = 10;
    lowest = 3.14159 / (width * 2);
    highest = 6.28318 / shortest;
    do {
        frequency = lowest * 4.0;
        rest = height - 30;
        for (g_wave_count = 0; rest > smallest && g_wave_count < most; g_wave_count++) {
            g_wave_height[g_wave_count] = random_gauss() * rest * 0.5;
            do
                g_wave_frequency[g_wave_count] = random_gauss() * frequency;
            while (g_wave_frequency[g_wave_count] < lowest
                   || g_wave_frequency[g_wave_count] > highest);
            g_wave_phase[g_wave_count] = random_below(300);
            rest = rest - g_wave_height[g_wave_count] * 2.0;
            frequency *= 4.0;
        }
    } while (g_wave_count < 2);
    return;
}

class SineLand : public LandGenerator {
public:
    virtual void draw(int left, int bottom, int right, int top);
    virtual int is_file();
    virtual char *get_name();
};

/* land_draw_sines (2e50:1037): unused */
void SineLand::draw(int left, int bottom, int right, int top)
{
    int range;
    int n, base;
    double y;
    int i, j;

    sine_land_choose_waves(right - left + 1, bottom - top + 1);
    y = g_wave_height[0];
    for (i = 1; i < g_wave_count; i++)
        y += g_wave_height[i];
    range = bottom - top - 20 - 2.0 * y;
    base = random_below(range) + (top + y);
    n = 0;
    if (direction == 1)
        for (i = left; i <= right; i++) {
            n++;
            y = base;
            for (j = 0; j < g_wave_count; j++)
                y += sin(g_wave_frequency[j] * (g_wave_phase[j] + n)) * g_wave_height[j];
            draw_column(i, y);
        }
    else
        for (i = right; i >= left; i--) {
            n++;
            y = base;
            for (j = 0; j < g_wave_count; j++)
                y += sin(g_wave_frequency[j] * (g_wave_phase[j] + n)) * g_wave_height[j];
            draw_column(i, y);
        }
    return;
}
