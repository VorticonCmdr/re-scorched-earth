/* projectiles.cpp -- shots in flight (Ghidra segment 2a4a).
 *
 *     BCC -c -ml -N -v -vi projectiles.cpp
 */
#include <math.h>
#include <dos.h>
#include "player.h"

struct Projectile {                     /* 0x6c bytes */
    int  x, y;                          /* +0x00 */
    double vx, vy;                      /* +0x04 */
    double px, py;                      /* +0x14 */
    int  guidance;                      /* +0x24 */
    int  weapon;                        /* +0x26 */
    int  trace_color;                   /* +0x28 */
    Player *owner;                      /* +0x2a */
    int  has_trigger;                   /* +0x2e */
    int  bounces;                       /* +0x30 */
    double bounce_factor;               /* +0x32 */
    int  flags;                         /* +0x3a: 1 = a warhead whose damage is added up */
    int  in_use;                        /* +0x3c */
    Player *target;                     /* +0x3e */
    char _p42[2];
    int  target_x, target_y;            /* +0x44 */
    int  drawn;                         /* +0x48 */
    int  in_dirt;                       /* +0x4a: 0 = cannot tunnel, -1 = outside, 1 = inside */
    int  (*step)();                     /* +0x4c: runs before each step */
    int  (*split)(int i);               /* +0x50: runs after each step */
    int  leaps;                         /* +0x54 */
    double leap_power, leap_angle;      /* +0x56 */
    int  side_x, side_y;                /* +0x66 */
    int  explode_on_pass;               /* +0x6a */
};

struct Weapon {                         /* 0x34 bytes */
    char _p00[10];
    void (*fire)(int x, int y);         /* +0x0a */
    char _p0e[2];
    int  (*split)(int i);               /* +0x10 */
    void (*at_split)(int i);            /* +0x14 */
    char _p18[0x1c];
};

struct StepHook {                       /* 0x10 bytes: called for each shot and step */
    Player *player;
    void (*fn)(int i, StepHook *hook);  /* +0x04 */
    StepHook *prev, *next;              /* +0x08 */
};

struct AiMethod {                       /* 0x10 bytes */
    char *name;
    void (*buy)(Player *p);
    void (*aim)(Player *p);
    void (*after_shot)(Player *p);
};

extern AiMethod g_ai_types[];           /* 0x0272 */
extern Weapon g_weapons[];              /* 0x11f6 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_is_cavern;                /* 0x50d8 */
extern int  g_fast_mode;                /* 0x50f0 */
extern int  g_traces_on_screen;         /* 0x50f8 */
extern int  g_walls_wrap;               /* 0x510e */
extern double cfg_gravity;              /* 0x512a */
extern int  cfg_tunnelling;             /* 0x513a */
extern int  cfg_edges_extend;           /* 0x513e */
extern int  cfg_fire_delay;             /* 0x5140 */
extern int  cfg_fly_sound;              /* 0x5146 */
extern int  g_invisible_shots;          /* 0x514e */
extern int  g_wall_type;                /* 0x5154 */
extern int  cfg_elastic;                /* 0x5156 */
extern int  g_wind;                     /* 0x515a */
extern int  cfg_trace;                  /* 0x5168 */
extern double g_air_drag;               /* 0x5178 */
extern Player *g_current_player;        /* 0x5182 */
extern int  cfg_play_mode;              /* 0x5188 */
extern Shield *g_shield_ptrs[];         /* 0x61cc */
extern int  g_draw_color;               /* 0x6e2a */
extern int  g_item_smoke_tracer;        /* 0xd546 */
extern int  g_item_no_guidance;         /* 0xd548 */
extern int  g_item_heat_guidance;       /* 0xd54a */
extern int  g_item_horz_guidance;       /* 0xd54e */
extern int  g_item_vert_guidance;       /* 0xd550 */
extern int  g_item_lazy_boy;            /* 0xd552 */
extern Player g_players[];              /* 0xd568 */
extern int  g_shot_deflected;           /* 0xdd52 */
extern Player *g_hit_player;            /* 0xe1e4 */
extern int  g_hit_was_shield;           /* 0xe1e8 */
extern int  g_living_players;           /* 0xe340 */
extern int  g_current_weapon;           /* 0xe344 */
extern int  g_impact_x, g_impact_y;     /* 0xe346 */
extern int  g_shot_drawn_x[100];        /* 0xe34a */
extern int  g_shot_drawn_y[100];        /* 0xe412 */
extern int  g_projectile_index;         /* 0xe4da */
extern double g_shot_vx, g_shot_vy;     /* 0xe4dc */
extern int  g_shot_trace_color;         /* 0xe4ec */
extern int  g_guidance_in_use;          /* 0xe4ee */
extern volatile int g_timer_ticks;      /* 0xee78 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */
extern int  cfg_sound;                  /* 0xef46 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */
extern unsigned (*g_get_pixel)(int x, int y);                   /* 0xeef8 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_vline)(int x, int y1, int y2, int color);       /* 0xef10 */

extern void dirt_charge_hit(int x, int y);                      /* 0x15a0:0081 */
extern void mark_dirt_columns(int x1, int x2);                  /* 0x162c:0104 */
extern void settle_dirt();                                      /* 0x162c:0238 */
extern void tank_dies(Player *p);                               /* 0x171b:0005 */
extern void walk_line(int x1, int y1, int x2, int y2, int (*fn)(int x, int y)); /* 0x171b:0733 */
extern void drop_tanks();                                       /* 0x1975:0008 */
extern int  heat_find_target(int x, int y);                     /* 0x1e50:0001 */
extern int  lazy_boy_step();                                    /* 0x1e50:00cf */
extern int  homing_step();                                      /* 0x1e50:099c */
extern int  horz_guidance_step();                               /* 0x1e50:0c30 */
extern void kb_poll_scan();                                     /* 0x21e6:0220 */
extern void set_wall_color();                                   /* 0x223a:0765 */
extern void laser_stub(int x, int y);                           /* 0x2319:0004 */
extern void laser_fire(int x, int y, int power, double angle);  /* 0x2319:0516 */
extern void leapfrog_hit(int x, int y);                         /* 0x2382:0006 */
extern int  round_is_over();                                    /* 0x23a1:0ff5 */
extern void mirv_apply_damage();                                /* 0x25d5:0009 */
extern void mirv_hit(int x, int y);                             /* 0x25d5:0239 */
extern void plasma_fire(int x, int y);                          /* 0x2770:0009 */
extern int  player_get_mag_charge(Player *p);                   /* 0x2a16:11f6 */
extern void player_use_magnet(Player *p);                       /* 0x2a16:15a6 */
extern void player_set_mag_charge(Player *p, int charge);       /* 0x2a16:15e3 */
extern int  next_living_player(int *cursor, Player **p);        /* 0x2a16:1648 */
extern void random_direction(double *dx, double *dy);           /* 0x2bf9:03f4 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void riot_charge_fire(int x, int y);                     /* 0x2f76:000d */
extern void roller_hit(int x, int y);                           /* 0x2fbd:0003 */
extern void black_sky_show(int f);                              /* 0x32c2:0a79 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */
extern void draw_all_tanks();                                   /* 0x3912:0465 */
extern void hit_tank(Player *p, int damage, int f);             /* 0x3912:04b2 */
extern void unused_direct_fire_stub(int x, int y);              /* 0x3baa:000e */
extern int  horz_guidance_start(int i, int x, int y);           /* 0x3bac:022c */
extern void tracer_hit(int x, int y);                           /* 0x3d1e:0002 */
extern void offset_to_screen(int cx, int cy, int dx, int dy, int *x, int *y);   /* 0x3dcc:00a1 */
extern void debug_printf(char *format, ...);                    /* 0x3e60:000d */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void speaker_off();                                      /* 0x4571:0168 */

void draw_shot_small(int x, int y, int erase);
int  flight_check_pixel(int x, int y);
void deflect_projectile(int i, StepHook *hook);
void refresh_magnet(Player *p);
int  spawn_projectile(Player *owner, int weapon, int trigger, int guidance, int flags,
                      int x, int y, double vx, double vy);
void update_projectiles();
void move_shot_to(int x, int y);
void erase_shot();
void detonate_shot(int x, int y);
void shot_left_field();
void settle_after_shot();
int  bounce_off_shield(Player *p, int x, int y);
void teleport_shot(Player *p, int i);
void free_projectile(int i);

void draw_shot_big(int x, int y, int erase);
double g_unused_1c6e = 1.0;             /* 0x1c6e: no reference */
int  g_shot_has_trigger = 0;            /* 0x1c76 */
int  g_projectiles_active = 0;          /* 0x1c78 */
int  g_shot_bounced_off_shield = 0;     /* 0x1c7a */
int  g_projectile_slots = 0;            /* 0x1c7c */
int  g_shot_in_dirt = 0;                /* 0x1c7e */
StepHook *g_step_hooks = 0;             /* 0x1c80 */
int  g_nofloat = 0;                     /* 0x1c84 */
long g_machine_speed = 0;               /* 0x1c86 */
void (*g_draw_shot_fn)(int x, int y, int erase) = draw_shot_big;      /* 0x1c8a */

int  g_detonation_count;                /* 0xce94 */
int  g_shot_start_y;                    /* 0xce96 */
int  g_shot_ended;                      /* 0xce98 */
int  g_shot_bounce;                     /* 0xce9a: 1 = at a wall, 2 = ceiling or floor, 3 = shield */
double g_step_gravity;                  /* 0xce9c */
double g_step_wind;                     /* 0xcea4 */
double g_step_time;                     /* 0xceac */
int  g_ground_y_left, g_ground_y_right; /* 0xceb4 */
Projectile *g_projectiles;              /* 0xceb8 */
int  g_mirv_warheads_left;              /* 0xcebc */
double g_mips_a, g_mips_b;              /* 0xcebe */

#define SHOT        g_projectiles[g_projectile_index]
#define DRAWN_X     g_shot_drawn_x[g_projectile_index]
#define DRAWN_Y     g_shot_drawn_y[g_projectile_index]
#define SIGN(a)     ((a) < 0.0 ? -1 : (a) > 0.0 ? 1 : 0)

/* the shot explodes here */
#define EXPLODE()   erase_shot(); detonate_shot(x, y); g_shot_ended = 1

inline int is_dirt(int c)
{
    return c >= 0x50 && c <= 0x68;
}

inline void draw_frame(int x1, int y1, int x2, int y2)
{
    (*g_hline)(x1, x2, y1, g_draw_color);
    (*g_vline)(x1, y1, y2, g_draw_color);
    (*g_hline)(x1, x2, y2, g_draw_color);
    (*g_vline)(x2, y1, y2, g_draw_color);
}

inline void damage_shield(Player *p, int damage)
{
    hit_tank(p, damage, 0);
}

inline void plot_shot(int x, int y)
{
    if (x < g_field_left || x > g_field_right || y < g_field_top || y > g_field_bottom)
        return;
    if ((*g_get_pixel)(x, y) > 0x77)
        (*g_put_pixel)(x, y, 0xff);
}

inline void erase_shot_center(int x, int y, int color)
{
    if (x < g_field_left || x > g_field_right || y < g_field_top || y > g_field_bottom)
        return;
    if ((*g_get_pixel)(x, y) == 0xff)
        if (color == 0x78)
            draw_sky_pixel(x, y);
        else
            (*g_put_pixel)(x, y, color);
}

inline void erase_shot_edge(int x, int y)
{
    if (x < g_field_left || x > g_field_right || y < g_field_top || y > g_field_bottom)
        return;
    if ((*g_get_pixel)(x, y) == 0xff)
        draw_sky_pixel(x, y);
}

/* alloc_projectiles (2a4a:000d) */
void alloc_projectiles()
{
    g_projectiles = new Projectile[100];
}

/* find_edge_ground (2a4a:002d) */
void find_edge_ground()
{
    int y;

    g_ground_y_left = g_field_top;
    for (y = g_field_bottom; y > g_field_top; y--)
        if (!is_dirt((*g_get_pixel)(g_field_left, y))) {
            g_ground_y_left = y;
            y = g_field_top;
        }
    g_ground_y_right = g_field_top;
    for (y = g_field_bottom; y > g_field_top; y--)
        if (!is_dirt((*g_get_pixel)(g_field_right, y))) {
            g_ground_y_right = y;
            y = g_field_top;
        }
    return;
}

/* measure_mips (2a4a:00c3): pixel loops and floating point loops in 20 timer
 * ticks each */
long measure_mips()
{
    long floats, loops;
    int i, start;

    loops = 0;
    start = g_timer_ticks;
    while (g_timer_ticks >= start && g_timer_ticks - start < 20) {
        for (i = 0; i < 15; i++)
            (*g_put_pixel)(0, 0, (*g_get_pixel)(0, 0));
        loops++;
    }
    if (g_nofloat == 0) {
        floats = 0;
        start = g_timer_ticks;
        while (g_timer_ticks >= start && g_timer_ticks - start < 20) {
            g_mips_a = 0.5;
            g_mips_b = 6.4;
            for (i = 0; i < 50; i++) {
                g_mips_a += 0.02563;
                g_mips_b *= 1.5;
            }
            floats++;
        }
    } else
        floats = loops;
    debug_printf("BogoMips: %ld %ld\n", floats, loops);
    return floats + loops;
}

/* compute_step_rates (2a4a:01c4) */
void compute_step_rates()
{
    double divisor;

    if (g_projectiles_active == 0)
        return;
    debug_printf("Getting MIPS\n");
    if (g_machine_speed == 0)
        g_machine_speed = measure_mips();
    divisor = (double)cfg_fire_delay * g_machine_speed / (g_projectiles_active * 100.0);
    debug_printf("d=%lf  FireDelay=%d  WarheadsLeft=%d ", divisor, cfg_fire_delay,
                 g_projectiles_active);
    if (divisor > 0.0 && g_fast_mode == 0) {
        g_step_gravity = 50.0 * cfg_gravity / divisor;
        g_step_wind = g_wind / (divisor * 40.0);
        g_step_time = 1.0 / (50.0 * divisor);
    } else {
        g_step_gravity = 50.0 * cfg_gravity;
        g_step_wind = g_wind / 40.0;
        g_step_time = 0.02;
    }
    debug_printf("done\n");
    return;
}

/* fire_shot (2a4a:02f2) */
void fire_shot(int x, int y, int power, int angle)
{
    double radians;
    int shot;

    radians = angle * 0.017453293;
    if (g_weapons[g_current_weapon].fire == riot_charge_fire
        || g_weapons[g_current_weapon].fire == unused_direct_fire_stub
        || g_weapons[g_current_weapon].fire == plasma_fire) {
        (*g_weapons[g_current_weapon].fire)(x, y);
        settle_after_shot();
        return;
    }
    if (g_weapons[g_current_weapon].fire == laser_stub) {
        laser_fire(x, y, power, radians);
        settle_after_shot();
        return;
    }
    g_shot_start_y = y;
    if (cfg_edges_extend > 0)
        find_edge_ground();
    if (cfg_sound == 1) {
        int i;

        for (i = 0; i < 100; i += 15) {
            sound(i * 100 + 1000);
            delay(5);
        }
        speaker_off();
    }
    set_vga_color(255, 63, 63, 63);
    g_shot_bounced_off_shield = 0;
    g_shot_deflected = 0;
    g_shot_ended = 0;
    g_shot_bounce = 0;
    {
        int n;
        {
            int vx, vy;

            offset_to_screen(0, 0, cos(radians) * power, sin(radians) * power, &vx, &vy);
            shot = spawn_projectile(g_current_player, g_current_weapon, g_shot_has_trigger,
                                    g_guidance_in_use, 0, x, y, vx, vy);
        }
        if (shot >= 0) {
            if (g_weapons[g_current_weapon].fire == leapfrog_hit) {
                g_projectiles[shot].leaps = 2;
                g_projectiles[shot].leap_power = power;
                g_projectiles[shot].leap_angle = radians;
            }
            g_projectiles[shot].split = g_weapons[g_current_weapon].split;
        }
        if (shot >= 0 && g_current_player->tank_type == 6 && g_current_weapon < 2) {
            /* the triple turret: two more shots beside the first */
            if (cfg_play_mode == 0) {
                g_mirv_warheads_left = 1;
                g_projectiles[shot].flags |= 1;
            }
            g_shot_has_trigger = 1;
            for (n = 0; n < 2; n++) {
                double scale;
                int dy;
                int dx;

                dx = dy = 0;
                if (n == 0) {
                    scale = 1.02;
                    if (g_current_player->angle > 75)
                        dx = -g_current_player->facing;
                    else {
                        if (g_current_player->angle < 15)
                            ;
                        else
                            dx = -g_current_player->facing;
                        dy = -1;
                    }
                } else {
                    scale = 0.98;
                    if (g_current_player->angle > 75)
                        dx = g_current_player->facing;
                    else {
                        if (g_current_player->angle < 15)
                            ;
                        else
                            dx = g_current_player->facing;
                        dy = 1;
                    }
                }
                shot = spawn_projectile(g_current_player, g_current_weapon, g_shot_has_trigger,
                                        g_guidance_in_use, 0, x + dx, y + dy,
                                        power * scale * cos(radians),
                                        power * scale * sin(radians));
                if (shot >= 0 && cfg_play_mode == 0) {
                    g_mirv_warheads_left++;
                    g_projectiles[shot].flags |= 1;
                }
            }
        }
    }
    if (cfg_play_mode == 0)
        while (g_projectiles_active > 0)
            update_projectiles();
    return;
}

/* projectile_apex_y (2a4a:06fc) */
int projectile_apex_y(int y, int angle, int power)
{
    double vy;

    vy = sin(angle * 0.017453293) * power;
    return y - (int)(vy * vy / (5000.0 * cfg_gravity));
}

/* spawn_projectile (2a4a:0763) */
int spawn_projectile(Player *owner, int weapon, int trigger, int guidance, int flags,
                     int x, int y, double vx, double vy)
{
    int i;

    if (g_projectiles_active == 100)
        return -1;
    if (g_projectiles_active == g_projectile_slots) {
        i = g_projectile_slots;
        g_projectile_slots++;
    } else {
        for (i = 0; i < g_projectile_slots; i++)
            if (g_projectiles[i].in_use == 0)
                break;
        if (i == g_projectile_slots)
            return -1;
    }
    g_projectiles_active++;
    owner->shots_in_flight++;
    g_shot_drawn_x[i] = 0;
    g_shot_drawn_y[i] = 0;
    g_projectiles[i].drawn = 0;
    g_projectiles[i].vx = vx;
    g_projectiles[i].vy = vy;
    g_projectiles[i].x = x;
    g_projectiles[i].y = y;
    g_projectiles[i].px = x;
    g_projectiles[i].py = y;
    g_projectiles[i].in_use = 1;
    g_projectiles[i].owner = owner;
    g_projectiles[i].weapon = weapon;
    g_projectiles[i].has_trigger = trigger;
    g_projectiles[i].split = 0;
    g_projectiles[i].guidance = guidance == g_item_no_guidance ? 0 : guidance;
    if (guidance != g_item_no_guidance)
        g_projectiles[i].has_trigger = 1;
    g_projectiles[i].target_x = owner->target_x;
    g_projectiles[i].target_y = owner->target_y;
    g_projectiles[i].target = owner->target;
    if (guidance == g_item_lazy_boy)
        g_projectiles[i].step = lazy_boy_step;
    else
        g_projectiles[i].step = 0;
    g_projectiles[i].flags = flags;
    g_projectiles[i].bounce_factor = 0.8;
    g_projectiles[i].bounces = 0;
    if (cfg_trace != 0 || weapon == g_item_smoke_tracer) {
        g_projectiles[i].trace_color = g_projectiles[i].owner->index + 110;
        g_traces_on_screen = 1;
    } else
        g_projectiles[i].trace_color = 120;
    if (g_weapons[weapon].fire == roller_hit || g_weapons[weapon].fire == tracer_hit
        || g_weapons[weapon].fire == dirt_charge_hit)
        g_projectiles[i].in_dirt = 0;
    else
        g_projectiles[i].in_dirt = -1;
    compute_step_rates();
    return i;
}

/* remove_all_projectiles (2a4a:0a90) */
void remove_all_projectiles()
{
    int i;

    for (i = 0; i < g_projectile_slots; i++)
        if (g_projectiles[i].in_use != 0) {
            g_projectile_index = i;
            g_current_weapon = g_projectiles[i].weapon;
            g_shot_trace_color = g_projectiles[i].trace_color;
            g_shot_has_trigger = g_projectiles[i].has_trigger;
            g_current_player = g_projectiles[i].owner;
            erase_shot();
            free_projectile(i);
        }
}

/* update_projectiles (2a4a:0b1f): one step of every shot */
void update_projectiles()
{
    double speed;
    StepHook *hook;
    int i;

    if (g_projectiles_active == 0)
        return;
    g_hit_player = 0;
    g_hit_was_shield = 0;
    g_shot_ended = 0;
    kb_poll_scan();
    for (i = 0; i < g_projectile_slots; i++) {
        if (g_projectiles[i].in_use == 0)
            continue;
        g_projectile_index = i;
        g_current_weapon = g_projectiles[i].weapon;
        g_shot_trace_color = g_projectiles[i].trace_color;
        g_shot_has_trigger = g_projectiles[i].has_trigger;
        g_current_player = g_projectiles[i].owner;
        if (g_projectiles[i].step != 0)
            if ((*g_projectiles[i].step)() == 0 || g_projectiles[i].in_use == 0)
                continue;
        speed = g_projectiles[i].vx * g_projectiles[i].vx + g_projectiles[i].vy * g_projectiles[i].vy;
        if (speed > 1000000.0) {
            speed = sqrt(speed) / 1000.0;
            g_projectiles[i].vx = g_projectiles[i].vx / speed;
            g_projectiles[i].vy = g_projectiles[i].vy / speed;
            speed = 1000000.0;
        }
        if (cfg_fly_sound == 1)
            sound(sqrt(speed) * 1.5 + 1000.0);
        g_projectiles[i].px += g_projectiles[i].vx * g_step_time;
        g_projectiles[i].py -= g_projectiles[i].vy * g_step_time;
        g_shot_vx = g_projectiles[i].vx;
        g_shot_vy = g_projectiles[i].vy;
        if (g_projectiles[i].in_dirt != 1) {
            if (g_air_drag != 1.0) {
                g_projectiles[i].vx = g_projectiles[i].vx * g_air_drag;
                g_projectiles[i].vy = g_projectiles[i].vy * g_air_drag;
            }
            g_projectiles[i].vy = g_projectiles[i].vy - g_step_gravity;
            g_projectiles[i].vx = g_projectiles[i].vx + g_step_wind;
        }
        g_shot_bounce = 0;
        g_shot_in_dirt = 0;
        walk_line(g_projectiles[i].x, g_projectiles[i].y, g_projectiles[i].px,
                  g_projectiles[i].py, flight_check_pixel);
        if (g_shot_in_dirt != 0) {
            g_projectiles[i].vx = g_shot_vx;
            g_projectiles[i].vy = g_shot_vy;
            g_projectiles[i].in_dirt = 1;
        } else if (g_projectiles[i].in_dirt == 1
                   && (g_projectiles[i].x != g_projectiles[i].px
                       || g_projectiles[i].y != g_projectiles[i].py))
            g_projectiles[i].in_dirt = -1;
        if (g_shot_ended != 0) {
            free_projectile(i);
            g_shot_ended = 0;
            continue;
        }
        if (g_shot_bounce != 0) {
            if (g_wall_type == 1) {
                g_projectiles[i].px = g_shot_drawn_x[i];
                g_projectiles[i].py = g_shot_drawn_y[i];
            } else {
                double factor;

                g_projectiles[i].bounces++;
                if (g_shot_bounced_off_shield != 0) {
                    factor = 1.0;
                    g_projectiles[i].vx = g_shot_vx;
                    g_projectiles[i].vy = g_shot_vy;
                    g_shot_bounced_off_shield = 0;
                } else if (g_wall_type == 3)
                    factor = -1.0;
                else if (g_wall_type == 2)
                    factor = -0.5;
                else
                    factor = -2.0;
                if (g_projectiles[i].bounces > 6) {
                    factor *= g_projectiles[i].bounce_factor;
                    g_projectiles[i].bounce_factor = g_projectiles[i].bounce_factor * 0.8;
                }
                beep(1000, 20);
                g_projectiles[i].px = g_shot_drawn_x[i];
                g_projectiles[i].py = g_shot_drawn_y[i];
                if (g_shot_bounce == 1)
                    g_projectiles[i].vx = g_projectiles[i].vx * factor;
                else if (g_shot_bounce == 2)
                    g_projectiles[i].vy = g_projectiles[i].vy * factor;
            }
            g_shot_bounce = 0;
        } else
            move_shot_to(g_projectiles[i].px, g_projectiles[i].py);
        g_projectiles[i].x = g_projectiles[i].px;
        g_projectiles[i].y = g_projectiles[i].py;
        for (hook = g_step_hooks; hook != 0; hook = hook->next)
            (*hook->fn)(i, hook);
        if (g_projectiles[i].split != 0 && (*g_projectiles[i].split)(i) != 0)
            (*g_weapons[g_projectiles[i].weapon].at_split)(i);
    }
    if (g_projectiles_active == 0) {
        if (cfg_fly_sound != 0)
            speaker_off();
        if (cfg_elastic == 7)
            g_wall_type = random_below(6);
        set_wall_color();
        if (g_wall_type == 1)
            g_walls_wrap = 1;
        else
            g_walls_wrap = 0;
        set_draw_color(g_color_black);
        draw_frame(g_field_left - 2, g_field_top - 2, g_field_right + 2, g_field_bottom + 2);
    }
    return;
}

/* flight_check_pixel (2a4a:1349): what the shot meets at this point. Returns 0
 * if the way ends here. */
int flight_check_pixel(int x, int y)
{
    if (x < g_field_left || x > g_field_right) {
        if (g_wall_type == 0) {
            if (g_field_left - cfg_edges_extend > x || g_field_right + cfg_edges_extend < x) {
                erase_shot();
                shot_left_field();
                g_shot_ended = 1;
                return 0;
            }
        } else {
            if (g_wall_type == 5) {
                EXPLODE();
            } else {
                if (g_wall_type == 1) {
                    if (x < g_field_left)
                        move_shot_to(g_field_right, y);
                    else
                        move_shot_to(g_field_left, y);
                } else {
                    if (x < g_field_left)
                        move_shot_to(g_field_left, y);
                    else
                        move_shot_to(g_field_right, y);
                }
                g_shot_bounce = 1;
            }
            return 0;
        }
    }
    if (y < g_field_top) {
        if (g_wall_type != 0 && g_wall_type != 1) {
            if (g_wall_type == 5) {
                EXPLODE();
            } else {
                move_shot_to(x, g_field_top);
                g_shot_bounce = 2;
            }
            return 0;
        } else if (g_is_cavern != 0) {
            EXPLODE();
        }
    }
    if (y >= g_field_bottom) {
        if (g_wall_type != 0 && (g_wall_type == 3 || g_wall_type == 4)) {
            if (y == g_field_bottom && -50.0 < g_shot_vy && g_shot_vy < 50.0) {
                EXPLODE();
                return 0;
            }
            if (y > g_field_bottom) {
                move_shot_to(x, g_field_bottom);
                g_shot_bounce = 2;
                return 0;
            }
        } else {
            EXPLODE();
            return 0;
        }
    }
    if (y >= g_field_top && g_field_left <= x && x <= g_field_right) {
        int c;

        c = (*g_get_pixel)(x, y);
        if (c < 0x69) {
            if (c < 0x50) {
                g_hit_player = &g_players[c / 8];
                if (c % 8 == 5) {
                    g_hit_was_shield = 1;
                    if (g_hit_player != g_current_player
                        && g_hit_player->shield == g_shield_ptrs[1]) {
                        g_hit_player = 0;
                        g_hit_was_shield = 0;
                        return 1;
                    }
                    if (g_hit_player != g_current_player)
                        if (g_hit_player->shield->flags & 1) {
                            Player *p;

                            p = g_hit_player;
                            g_hit_player = 0;
                            g_hit_was_shield = 0;
                            move_shot_to(x, y);
                            return bounce_off_shield(p, x, y);
                        } else if (g_hit_player->shield->flags & 8) {
                            teleport_shot(g_hit_player, g_projectile_index);
                            return 0;
                        }
                }
            }
            if (g_hit_player != g_current_player || g_hit_was_shield != 1) {
                if (cfg_tunnelling == 0 || g_hit_player != 0 || SHOT.in_dirt == 0
                    || g_shot_has_trigger != 0) {
                    EXPLODE();
                    return 0;
                    return 0;
                }
                g_shot_in_dirt = 1;
                g_shot_vx *= 0.75;
                g_shot_vy *= 0.75;
                if (g_shot_vy * g_shot_vy + g_shot_vx * g_shot_vx < 2000.0) {
                    EXPLODE();
                    return 0;
                }
                draw_sky_pixel(x, y);
                mark_dirt_columns(x, x);
                return 1;
            }
            g_hit_player = 0;
            g_hit_was_shield = 0;
        }
    } else if ((x < g_field_left || x > g_field_right)
               && ((x < g_field_left && y > g_ground_y_left)
                   || (x > g_field_right && y > g_ground_y_right))) {
        EXPLODE();
        return 0;
    }
    if (cfg_fly_sound == 2) {
        unsigned pitch;

        pitch = (g_shot_start_y - y) * 8;
        pitch += 1000;
        if (pitch < 50)
            pitch = 50;
        sound(pitch);
    }
    if (SHOT.guidance != 0) {
        if (SHOT.guidance == g_item_horz_guidance) {
            if (SHOT.target_y == y) {
                int side;

                if ((side = horz_guidance_start(g_projectile_index, x, y)) != 0) {
                    SHOT.guidance = 0;
                    SHOT.step = horz_guidance_step;
                    SHOT.side_x = side;
                    SHOT.side_y = 0;
                    SHOT.explode_on_pass = 1;
                    move_shot_to(x, y);
                    return 0;
                }
            }
        } else if (SHOT.guidance == g_item_vert_guidance) {
            if (SHOT.target_x == x) {
                SHOT.guidance = 0;
                SHOT.step = homing_step;
                SHOT.side_x = 0;
                SHOT.side_y = SHOT.target_y > y ? -1 : 1;
                SHOT.explode_on_pass = 1;
                move_shot_to(x, y);
                return 0;
            }
        } else if (SHOT.guidance == g_item_heat_guidance) {
            if (heat_find_target(x, y) != 0) {
                SHOT.guidance = 0;
                SHOT.step = homing_step;
                SHOT.side_x = SHOT.target_x > x ? -1 : 1;
                SHOT.side_y = SHOT.target_y > y ? -1 : 1;
                SHOT.explode_on_pass = 2;
                move_shot_to(x, y);
                return 0;
            }
        }
    } else if (SHOT.step != 0 && SHOT.target_x == x && SHOT.target_y == y) {
        EXPLODE();
        return 0;
    }
    return 1;
}

/* draw_shot_small (2a4a:1a3b) */
void draw_shot_small(int x, int y, int erase)
{
    if (erase == 0) {
        if (y >= g_field_top && x >= g_field_left && x <= g_field_right && g_invisible_shots == 0)
            (*g_put_pixel)(x, y, 0xff);
        if (SHOT.drawn != 0)
            if (g_shot_trace_color == 0x78)
                draw_sky_pixel(DRAWN_X, DRAWN_Y);
            else
                (*g_put_pixel)(DRAWN_X, DRAWN_Y, g_shot_trace_color);
        if (y >= g_field_top && x >= g_field_left && x <= g_field_right && g_invisible_shots == 0)
            SHOT.drawn = 1;
        else
            SHOT.drawn = 0;
    } else {
        if (SHOT.drawn != 0)
            if (g_shot_trace_color == 0x78)
                draw_sky_pixel(DRAWN_X, DRAWN_Y);
            else
                (*g_put_pixel)(DRAWN_X, DRAWN_Y, g_shot_trace_color);
    }
    return;
}

/* draw_shot_big (2a4a:1b74) */
void draw_shot_big(int x, int y, int erase)
{
    if (erase == 0) {
        if (g_invisible_shots != 0)
            return;
        draw_shot_big(x, y, 1);
        plot_shot(x, y);
        plot_shot(x - 1, y);
        plot_shot(x + 1, y);
        plot_shot(x, y - 1);
        plot_shot(x, y + 1);
    } else {
        erase_shot_center(DRAWN_X, DRAWN_Y, g_shot_trace_color);
        erase_shot_edge(DRAWN_X - 1, DRAWN_Y);
        erase_shot_edge(DRAWN_X + 1, DRAWN_Y);
        erase_shot_edge(DRAWN_X, DRAWN_Y - 1);
        erase_shot_edge(DRAWN_X, DRAWN_Y + 1);
    }
    return;
}

/* move_shot_to (2a4a:1f5a) */
void move_shot_to(int x, int y)
{
    int old_y, new_y;
    int old_x, new_x;

    if (DRAWN_Y < g_field_top)
        old_y = g_field_top - 1;
    else
        old_y = DRAWN_Y;
    if (y < g_field_top)
        new_y = g_field_top - 1;
    else
        new_y = y;
    if (DRAWN_X < g_field_left)
        old_x = g_field_left - 1;
    else if (DRAWN_X > g_field_right)
        old_x = g_field_right + 1;
    else
        old_x = DRAWN_X;
    if (x < g_field_left)
        new_x = g_field_left - 1;
    else if (x > g_field_right)
        new_x = g_field_right + 1;
    else
        new_x = x;
    if (g_invisible_shots == 0) {
        if (DRAWN_X == 0 && DRAWN_Y == 0) {
            (*g_put_pixel)(1, new_y, g_color_white);
            (*g_put_pixel)(g_screen_right - 1, new_y, g_color_white);
            (*g_put_pixel)(new_x, g_field_top - 2, g_color_white);
        } else {
            if (old_y != new_y) {
                (*g_put_pixel)(1, new_y, g_color_white);
                (*g_put_pixel)(g_screen_right - 1, new_y, g_color_white);
                (*g_put_pixel)(1, old_y, g_color_black);
                (*g_put_pixel)(g_screen_right - 1, old_y, g_color_black);
            }
            if (old_x != new_x) {
                (*g_put_pixel)(new_x, g_field_top - 2, g_color_white);
                (*g_put_pixel)(old_x, g_field_top - 2, g_color_black);
            }
        }
    }
    if (DRAWN_X == x && DRAWN_Y == y)
        return;
    (*g_draw_shot_fn)(x, y, 0);
    DRAWN_X = x;
    DRAWN_Y = y;
    return;
}

/* erase_shot (2a4a:211c) */
void erase_shot()
{
    if (g_invisible_shots != 0)
        return;
    if (DRAWN_X == 0)
        return;
    if (DRAWN_Y < g_field_top) {
        (*g_put_pixel)(1, g_field_top - 1, g_color_black);
        (*g_put_pixel)(g_screen_right - 1, g_field_top - 1, g_color_black);
    } else {
        (*g_put_pixel)(1, DRAWN_Y, g_color_black);
        (*g_put_pixel)(g_screen_right - 1, DRAWN_Y, g_color_black);
    }
    if (DRAWN_X < g_field_left)
        (*g_put_pixel)(g_field_left - 1, g_field_top - 2, g_color_black);
    else if (DRAWN_X > g_field_right)
        (*g_put_pixel)(g_field_right + 1, g_field_top - 2, g_color_black);
    else
        (*g_put_pixel)(DRAWN_X, g_field_top - 2, g_color_black);
    (*g_draw_shot_fn)(DRAWN_X, DRAWN_Y, 1);
    return;
}

/* detonate_shot (2a4a:2228) */
void detonate_shot(int x, int y)
{
    g_detonation_count++;
    black_sky_show(1);
    erase_shot();
    g_impact_x = DRAWN_X;
    g_impact_y = DRAWN_Y;
    if (SHOT.flags & 1) {
        g_mirv_warheads_left--;
        mirv_hit(x, y);
        if (g_mirv_warheads_left <= 0)
            mirv_apply_damage();
    } else
        (*g_weapons[g_current_weapon].fire)(x, y);
    if (g_mirv_warheads_left <= 0)
        settle_after_shot();
    if (g_projectiles_active > 1 || round_is_over() == 0)
        black_sky_show(0);
    if (cfg_play_mode == 1 && g_current_player->computer_type > 0
        && g_current_player->alive != 0) {
        if (g_ai_types[g_current_player->computer_type - 1].after_shot != 0)
            g_ai_types[g_current_player->computer_type - 1].after_shot(g_current_player);
        g_ai_types[g_current_player->computer_type - 1].aim(g_current_player);
    }
    return;
}

/* shot_left_field (2a4a:2337) */
void shot_left_field()
{
    g_impact_x = DRAWN_X;
    g_impact_y = DRAWN_Y;
    if (SHOT.flags & 1) {
        g_mirv_warheads_left--;
        if (g_mirv_warheads_left <= 0)
            mirv_apply_damage();
    }
    if (g_mirv_warheads_left <= 0)
        settle_after_shot();
    if (cfg_play_mode == 1 && g_current_player->computer_type > 0
        && g_current_player->alive != 0) {
        if (g_ai_types[g_current_player->computer_type - 1].after_shot != 0)
            g_ai_types[g_current_player->computer_type - 1].after_shot(g_current_player);
        g_ai_types[g_current_player->computer_type - 1].aim(g_current_player);
    }
    return;
}

/* settle_after_shot (2a4a:23f8) */
void settle_after_shot()
{
    int cursor;
    Player *p;
    int again;

    cursor = 0;
    draw_all_tanks();
    do {
        settle_dirt();
        drop_tanks();
        settle_dirt();
        again = 0;
        cursor = 0;
        while (next_living_player(&cursor, &p) != 0)
            if (p->health <= 0) {
                tank_dies(p);
                g_living_players--;
                again = 1;
                draw_all_tanks();
                settle_dirt();
                drop_tanks();
                settle_dirt();
            }
    } while (again != 0);
    return;
}

/* bounce_off_shield (2a4a:2487): mirrors the speed at the normal of the shield.
 * Returns 1 if the shot is already on its way out. */
int bounce_off_shield(Player *p, int x, int y)
{
    double normal, angle;
    double c, s;
    double vx;
    int dx, dy;

    g_shot_bounce = 3;
    dx = x - p->x;
    dy = p->y - y;
    draw_sky_pixel(x, y);
    if (SIGN(dx) == SIGN(g_shot_vx) && SIGN(dy) == SIGN(g_shot_vy))
        return 1;
    g_shot_bounced_off_shield = 1;
    normal = atan2(dy, dx);
    angle = atan2(g_shot_vy, g_shot_vx);
    normal = (angle - normal) * 2.0;
    c = cos(normal);
    s = sin(normal);
    g_shot_vx = -g_shot_vx;
    g_shot_vy = -g_shot_vy;
    vx = c * g_shot_vx + s * g_shot_vy;
    g_shot_vy = c * g_shot_vy - s * g_shot_vx;
    g_shot_vx = vx;
    c = sqrt(g_shot_vx * g_shot_vx + g_shot_vy * g_shot_vy) / 100.0;
    damage_shield(p, c);
    g_shot_vx *= 0.7;
    g_shot_vy *= 0.7;
    return 0;
}

/* teleport_shot (2a4a:273e) */
void teleport_shot(Player *p, int i)
{
    double speed;
    int x, y;

    x = random_below(g_field_right - g_field_left + 1) + g_field_left;
    y = random_below(g_field_bottom - g_field_top + 1) + g_field_top;
    speed = g_shot_vx * g_shot_vx + g_shot_vy * g_shot_vy;
    if (speed > 0.001)
        speed = sqrt(speed);
    random_direction(&g_shot_vx, &g_shot_vy);
    g_shot_vx *= speed;
    g_shot_vy *= speed;
    damage_shield(p, 10);
    move_shot_to(x, y);
    g_shot_bounce = 3;
    return;
}

/* free_projectile (2a4a:2827) */
void free_projectile(int i)
{
    g_projectiles[i].owner->shots_in_flight--;
    g_projectiles[i].in_use = 0;
    g_projectiles_active--;
    compute_step_rates();
    g_hit_player = 0;
    g_hit_was_shield = 0;
    if (cfg_play_mode == 1 && g_projectiles[i].owner->shots_in_flight == 0)
        refresh_magnet(g_projectiles[i].owner);
    return;
}

/* deflect_projectile (2a4a:28b4): a magnetic shield pushes the shots above it */
void deflect_projectile(int i, StepHook *hook)
{
    Player *p;
    int dx, dy;

    p = hook->player;
    if (p->alive == 0 || player_get_mag_charge(p) == 0)
        return;
    if (g_projectiles[i].owner == p)
        return;
    dx = g_projectiles[i].px - p->x;
    if (dx < -15 || dx > 15)
        return;
    dy = p->y - g_projectiles[i].py;
    if (dy <= 0 || g_screen_bottom >> 2 < dy)
        return;
    player_use_magnet(p);
    if (g_projectiles[i].vx != 0.0) {
        if (cfg_fire_delay != 0)
            g_projectiles[i].vy = g_projectiles[i].vy + 50.0 / cfg_fire_delay;
        else
            g_projectiles[i].vy = g_projectiles[i].vy + 50.0;
    }
    return;
}

/* refresh_all_magnets (2a4a:2a0e) */
void refresh_all_magnets()
{
    int i;

    for (i = 0; i < cfg_maxplayers; i++)
        refresh_magnet(&g_players[i]);
    return;
}

/* refresh_magnet (2a4a:2a40) */
void refresh_magnet(Player *p)
{
    StepHook *hook;

    if (p->shield_energy > 0 && (p->shield->flags & 6) && p->alive != 0)
        player_set_mag_charge(p, 1000);
    else
        player_set_mag_charge(p, 0);
    for (hook = g_step_hooks; hook != 0; hook = hook->next)
        if (hook->player == p && hook->fn == deflect_projectile)
            break;
    if (hook != 0) {
        if (player_get_mag_charge(p) == 0 || p->alive == 0) {
            if (hook->prev != 0)
                hook->prev->next = hook->next;
            if (hook->next != 0)
                hook->next->prev = hook->prev;
            if (g_step_hooks == hook)
                g_step_hooks = g_step_hooks->next;
            delete hook;
        }
    } else if (player_get_mag_charge(p) != 0 && p->alive != 0) {
        hook = new StepHook;
        if (g_step_hooks != 0)
            g_step_hooks->prev = hook;
        hook->next = g_step_hooks;
        g_step_hooks = hook;
        hook->prev = 0;
        hook->player = p;
        hook->fn = deflect_projectile;
    }
    return;
}
