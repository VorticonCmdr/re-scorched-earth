/* settings.cpp -- reads and writes the settings in scorch.cfg (Ghidra segment
 * 22a5). config.cpp (246a) holds the functions for the file itself.
 *
 *     BCC -c -ml -N -v -vi settings.cpp
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct GraphicsMode {                   /* 0x44 bytes */
    char *name;
    char _p04[0x40];
};

extern char *g_msg_off;                 /* 0x20c8 */
extern char *g_msg_on;                  /* 0x20cc */
extern char *g_msg_basic;               /* 0x20d0 */
extern char *g_msg_greedy;              /* 0x20d4 */
extern char *g_msg_erratic;             /* 0x20d8 */
extern char *g_msg_random;                /* 0x20dc */
extern char *g_msg_wrap;                /* 0x20e0 */
extern char *g_msg_padded;              /* 0x20e4 */
extern char *g_msg_rubber;              /* 0x20e8 */
extern char *g_msg_spring;              /* 0x20ec */
extern char *g_msg_concrete;            /* 0x20f0 */
extern char *g_msg_small;               /* 0x20f4 */
extern char *g_msg_invisible;           /* 0x20fc */
extern char *g_msg_medium;              /* 0x2104 */
extern char *g_msg_large;               /* 0x2108 */
extern char *g_msg_vel;                 /* 0x2110 */
extern char *g_msg_pos;                 /* 0x2114 */
extern char *g_msg_none;            /* 0x2284 */
extern char *g_msg_saving_configuration;                /* 0x2380 */
extern char *g_msg_please_wait;                /* 0x2384 */
extern int  cfg_bios_keyboard;          /* 0x502e */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  cfg_fast_computers;         /* 0x50ee */
extern int  cfg_changing_wind;          /* 0x50fa */
extern int  cfg_extra_dirt;             /* 0x50fc */
extern int  cfg_useless_items;          /* 0x50fe */
extern int  cfg_lowmem;                 /* 0x510a */
extern int  cfg_sky;                    /* 0x5110 */
extern int  cfg_explosion_scale;        /* 0x5112 */
extern int  cfg_damage_tanks_on_impact; /* 0x5114 */
extern int  cfg_falling_delay;          /* 0x5116 */
extern int  cfg_talking_tanks;          /* 0x5118 */
extern int  cfg_talk_probability;       /* 0x511a */
extern int  cfg_talk_delay;             /* 0x511c */
extern double cfg_gravity;              /* 0x512a */
extern double cfg_mtn_percent;          /* 0x5132 */
extern int  cfg_tunnelling;             /* 0x513a */
extern int  cfg_hostile_environment;    /* 0x513c */
extern int  cfg_edges_extend;           /* 0x513e */
extern int  cfg_fire_delay;             /* 0x5140 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  cfg_fly_sound;              /* 0x5146 */
extern int  cfg_scoring;                /* 0x5148 */
extern int  cfg_free_market;            /* 0x514a */
extern int  cfg_random_land;            /* 0x5150 */
extern int  cfg_elastic;                /* 0x5156 */
extern int  cfg_suspend_dirt_inv;       /* 0x5158 */
extern int  cfg_max_wind;               /* 0x515c */
extern int  cfg_computers_buy;          /* 0x515e */
extern int  cfg_maxrounds;              /* 0x5160 */
extern int  cfg_falling_tanks;          /* 0x5162 */
extern int  cfg_trace;                  /* 0x5168 */
extern long cfg_initial_cash;           /* 0x516a */
extern int  cfg_land1;                  /* 0x516e */
extern int  cfg_land2;                  /* 0x5170 */
extern int  cfg_flatland;               /* 0x5172 */
extern double g_air_drag;               /* 0x5178 */
extern int  cfg_air_viscosity;          /* 0x5180 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  cfg_arms;                   /* 0x518a */
extern int  g_max_arms;                 /* 0x518c */
extern double cfg_interest_rate;        /* 0x5190 */
extern int  cfg_play_order;             /* 0x519c */
extern int  cfg_bomb_icon;              /* 0x51a2 */
extern char *g_sky_names[];             /* 0x621c */
extern int  g_sky_random;               /* 0x624e */
extern char *g_names_scoring[];         /* 0x6288 */
extern char *g_names_walls[];           /* 0x6294 */
extern char *g_names_flight_sounds[];   /* 0x62b4 */
extern char *g_names_bomb_icon[];       /* 0x62c0 */
extern char *g_names_scale[];           /* 0x62cc */
extern char *g_names_talking[];         /* 0x62d8 */
extern char *g_names_play_order[];      /* 0x62e4 */
extern char *g_names_play_mode[];       /* 0x62f4 */
extern char *g_names_teams[];           /* 0x6300 */
extern int  cfg_graphics_mode_saved;    /* 0x6312 */
extern GraphicsMode g_video_modes[]; /* 0x6b66 */
extern int  g_graphics_mode_count;      /* 0x6dca */
extern int  g_graphics_mode;            /* 0x6e26 */
extern int  g_color_count;              /* 0x6e2c */
extern double cfg_mouse_rate;           /* 0x6e2e */
extern double g_mouse_scale_x;          /* 0x6e36 */
extern int  g_mouse_present;            /* 0x6e3e */
extern int  g_joystick_present;         /* 0x6e40 */
extern int  g_use_joystick;             /* 0x6e42 */
extern int  g_joy_dead_zone;            /* 0x6e44 */
extern double g_pixel_aspect;           /* 0x6e5a */
extern char cfg_attack_comments[];      /* 0xecd8 */
extern char cfg_die_comments[];         /* 0xed18 */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_use_mouse;                /* 0xef44 */
extern int  cfg_sound;                  /* 0xef46 */

extern "C" {
void config_open(char *file);                                   /* 0x146a:000b */
void config_close();                                            /* 0x146a:009f */
char *config_get_value(char *key);                              /* 0x146a:00d4 */
FILE *config_create();                                          /* 0x146a:049d */
}
extern void draw_raised_box(int x, int y, int w, int h, int color);     /* 0x3dab:000b */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern char *save_screen_area(int x1, int y1, int x2, int y2);  /* 0x3ed0:000d */
extern void restore_screen_area(char *area);                    /* 0x3ed0:01f4 */
extern void pointer_show();                                     /* 0x44e7:0147 */
extern void pointer_hide();                                     /* 0x44e7:01c5 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  text_width(char *s);                                /* 0x4589:0b87 */

/* What a setting is, or the default if it is not in the file. */
inline int config_int(char *key, int def)
{
    char *s = config_get_value(key);

    return strlen(s) > 0 ? atoi(s) : def;
}

inline long config_long(char *key, long def)
{
    char *s = config_get_value(key);

    return strlen(s) > 0 ? atol(s) : def;
}

inline double config_double(char *key, double def)
{
    char *s = config_get_value(key);

    return strlen(s) > 0 ? atof(s) : def;
}

inline int config_flag(char *key, int def)
{
    char *s = config_get_value(key);

    return stricmp(s, g_msg_on) == 0 ? 1 : stricmp(s, g_msg_off) == 0 ? 0 : def;
}

/* These should have kept the settings in range, but they only change their own
 * copy of the value. */
inline void limit(int value, int low, int high)
{
    value = value < low ? low : value > high ? high : value;
}

inline void limit(long value, long low, long high)
{
    value = value < low ? low : value > high ? high : value;
}

inline void limit(double value, double low, double high)
{
    value = value < low ? low : value > high ? high : value;
}

/* load_config (22a5:0005) */
void load_config(char *file, int graphics)
{
    char *s;
    int i;

    config_open(file);
    cfg_maxplayers = config_int("MAXPLAYERS", 2);
    limit(cfg_maxplayers, 2, 10);
    cfg_maxrounds = config_int("MAXROUNDS", 10);
    limit(cfg_maxrounds, 1, 1000);
    cfg_sound = config_flag("SOUND", 1);
    s = config_get_value("FLY_SOUND");
    if (stricmp(s, g_msg_pos) == 0)
        cfg_fly_sound = 2;
    else if (stricmp(s, g_msg_vel) == 0)
        cfg_fly_sound = 1;
    else
        cfg_fly_sound = 0;
    if (graphics != 0) {
        s = config_get_value("GRAPHICS_MODE");
        for (i = 0; i < g_graphics_mode_count; i++)
            if (stricmp(s, g_video_modes[i].name) == 0)
                g_graphics_mode = i;
    }
    cfg_bios_keyboard = config_flag("BIOS_KEYBOARD", 0);
    cfg_lowmem = config_flag("LOWMEM", 0);
    g_use_mouse = g_use_joystick = 0;
    s = config_get_value("POINTER");
    if (*s == 0)
        g_use_mouse = 1;
    if (stricmp(s, "mouse") == 0)
        g_use_mouse = 1;
    else if (stricmp(s, "joystick") == 0)
        g_use_joystick = 1;
    if (g_use_mouse != 0 && g_mouse_present == 0) {
        g_use_mouse = 0;
        if (g_joystick_present != 0)
            g_use_joystick = 1;
    }
    if (g_use_joystick != 0 && g_joystick_present == 0) {
        g_use_joystick = 0;
        if (g_mouse_present != 0)
            g_use_mouse = 1;
    }
    cfg_mouse_rate = config_double("MOUSE_RATE", 0.5);
    limit(cfg_mouse_rate, 0.5, 5.0);
    g_mouse_scale_x = cfg_mouse_rate * g_pixel_aspect;
    g_joy_dead_zone = 32;
    cfg_fire_delay = config_int("FIRE_DELAY", 100);
    limit(cfg_fire_delay, 0, 500);
    cfg_falling_delay = config_int("FALLING_DELAY", 10);
    limit(cfg_falling_delay, 0, 1000);
    cfg_interest_rate = config_double("INTEREST_RATE", 0.05);
    limit(cfg_interest_rate, 0.0, 0.3);
    cfg_initial_cash = config_long("INITIAL_CASH", 0L);
    limit(cfg_initial_cash, 0L, 1000000L);
    cfg_computers_buy = config_flag("COMPUTERS_BUY", 1);
    cfg_free_market = config_flag("FREE_MARKET", 0);
    s = config_get_value("SCORING");
    if (stricmp(s, g_msg_basic) == 0)
        cfg_scoring = 0;
    else if (stricmp(s, g_msg_greedy) == 0)
        cfg_scoring = 2;
    else
        cfg_scoring = 1;
    s = config_get_value("AIR_VISCOSITY");
    if (strlen(s) > 0) {
        double viscosity = atof(s);

        limit(viscosity, 0.0, 20.0);
        cfg_air_viscosity = viscosity;
        g_air_drag = 1.0 - cfg_air_viscosity / 10000.0;
    }
    cfg_gravity = config_double("GRAVITY", 0.2);
    limit(cfg_gravity, 0.05, 10.0);
    cfg_suspend_dirt_inv = 100 - config_int("SUSPEND_DIRT", 0);
    limit(cfg_suspend_dirt_inv, 0, 100);
    cfg_falling_tanks = config_flag("FALLING_TANKS", 1);
    cfg_edges_extend = config_int("EDGES_EXTEND", 75);
    limit(cfg_edges_extend, 0, 10000);
    s = config_get_value("ELASTIC");
    if (stricmp(s, g_msg_none) == 0)
        cfg_elastic = 0;
    else if (stricmp(s, g_msg_wrap) == 0)
        cfg_elastic = 1;
    else if (stricmp(s, g_msg_padded) == 0)
        cfg_elastic = 2;
    else if (stricmp(s, g_msg_rubber) == 0)
        cfg_elastic = 3;
    else if (stricmp(s, g_msg_spring) == 0)
        cfg_elastic = 4;
    else if (stricmp(s, g_msg_concrete) == 0)
        cfg_elastic = 5;
    else if (stricmp(s, g_msg_erratic) == 0)
        cfg_elastic = 7;
    else if (stricmp(s, g_msg_random) == 0)
        cfg_elastic = 6;
    if (g_color_count < 256)
        cfg_sky = 0;
    else {
        cfg_sky = g_sky_random;
        s = config_get_value("SKY");
        for (i = 0; i <= g_sky_random; i++)
            if (stricmp(s, g_sky_names[i]) == 0) {
                cfg_sky = i;
                break;
            }
    }
    cfg_max_wind = config_int("MAX_WIND", 200);
    limit(cfg_max_wind, 0, 500);
    cfg_changing_wind = config_flag("CHANGING_WIND", 0);
    cfg_hostile_environment = config_flag("HOSTILE_ENVIRONMENT", 1);
    cfg_land1 = config_int("LAND1", 20);
    limit(cfg_land1, 0, 100);
    cfg_land2 = config_int("LAND2", 20);
    limit(cfg_land2, 0, 100);
    cfg_flatland = config_flag("FLATLAND", 0);
    cfg_random_land = config_flag("RANDOM_LAND", 0);
    cfg_mtn_percent = config_double("MTN_PERCENT", 20.0);
    limit(cfg_mtn_percent, 0.0, 100.0);
    cfg_fast_computers = config_flag("FAST_COMPUTERS", 0);
    s = config_get_value("TALKING_TANKS");
    if (stricmp(s, "computers") == 0)
        cfg_talking_tanks = 1;
    else if (stricmp(s, "all") == 0)
        cfg_talking_tanks = 2;
    else
        cfg_talking_tanks = 0;
    cfg_talk_probability = config_int("TALK_PROBABILITY", 100);
    limit(cfg_talk_probability, 0, 100);
    cfg_talk_delay = config_int("TALK_DELAY", 18);
    limit(cfg_talk_delay, 0, 100);
    strcpy(cfg_attack_comments, config_get_value("ATTACK_COMMENTS"));
    if (cfg_attack_comments[0] == 0)
        strcpy(cfg_attack_comments, "talk1.cfg");
    strcpy(cfg_die_comments, config_get_value("DIE_COMMENTS"));
    if (cfg_die_comments[0] == 0)
        strcpy(cfg_die_comments, "talk2.cfg");
    cfg_play_mode = 0;
    s = config_get_value("PLAY_MODE");
    for (i = 0; i <= 3; i++)
        if (stricmp(s, g_names_play_mode[i]) == 0) {
            cfg_play_mode = i;
            break;
        }
    cfg_status_bar = config_flag("STATUS_BAR", 0);
    cfg_play_order = 0;
    s = config_get_value("PLAY_ORDER");
    for (i = 0; i <= 4; i++)
        if (stricmp(s, g_names_play_order[i]) == 0) {
            cfg_play_order = i;
            break;
        }
    cfg_team_mode = 0;
    s = config_get_value("TEAM_MODE");
    for (i = 0; i <= 4; i++)
        if (stricmp(s, g_names_teams[i]) == 0) {
            cfg_team_mode = i;
            break;
        }
    cfg_arms = config_int("ARMS", g_max_arms);
    limit(cfg_arms, 0, g_max_arms);
    s = config_get_value("BOMB_ICON");
    if (stricmp(s, g_msg_small) == 0)
        cfg_bomb_icon = 0;
    else if (stricmp(s, g_msg_invisible) == 0)
        cfg_bomb_icon = 2;
    else
        cfg_bomb_icon = 1;
    cfg_tunnelling = config_flag("TUNNELLING", 1);
    s = config_get_value("EXPLOSION_SCALE");
    if (stricmp(s, g_msg_medium) == 0)
        cfg_explosion_scale = 1;
    else if (stricmp(s, g_msg_large) == 0)
        cfg_explosion_scale = 2;
    else
        cfg_explosion_scale = 0;
    cfg_trace = config_flag("TRACE", 0);
    cfg_extra_dirt = config_flag("EXTRA_DIRT", 0);
    cfg_useless_items = config_flag("USELESS_ITEMS", 0);
    cfg_damage_tanks_on_impact = config_flag("DAMAGE_TANKS_ON_IMPACT", 1);
    config_close();
    return;
}

/* save_config (22a5:141a) */
void save_config()
{
    int width, x;
    char *area;
    int height, text, y;
    FILE *f;

    pointer_hide();
    height = 65;
    text = text_width(g_msg_saving_configuration);
    width = text + 40;
    x = (g_screen_right - width) >> 1;
    y = (g_screen_bottom - height) >> 1;
    f = config_create();
    if (f == 0)
        return;
    area = save_screen_area(x, y, x + width, y + height);
    draw_raised_box(x, y, width, height, g_color_panel);
    set_draw_color(g_color_text);
    draw_text(((width - text) >> 1) + x, y + 12, g_msg_saving_configuration);
    draw_text(((width - text_width(g_msg_please_wait)) >> 1) + x, y + 29, g_msg_please_wait);
    fprintf(f, ";\n");
    fprintf(f, "; scorch.cfg\n");
    fprintf(f, "; Configuration File for Scorched Earth Version %s\n", "1.50");
    fprintf(f, "; Copyright (c) 1991-1995 Wendell Hicken\n");
    fprintf(f, "; Feel free to copy and modify this file for your own use.\n");
    fprintf(f, ";\n");
    fprintf(f, "; Lines beginning with a semicolon (like this one) are comments.\n");
    fprintf(f, "; Numbers in brackets, like [3] represent the default value of a given\n");
    fprintf(f, "; option, numbers like 2..10 represent the valid range (2 thru 10 inclusive)\n");
    fprintf(f, "; You don't need to know this, though, just use the Scorched Earth menus!\n");
    fprintf(f, ";\n");
    fprintf(f, "MAXPLAYERS=%d\n", cfg_maxplayers);
    fprintf(f, "MAXROUNDS=%d\n", cfg_maxrounds);
    fprintf(f, "SOUND=%s\n", cfg_sound == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "FLY_SOUND=%s\n", g_names_flight_sounds[cfg_fly_sound]);
    fprintf(f, "GRAPHICS_MODE=%s\n", g_video_modes[cfg_graphics_mode_saved].name);
    fprintf(f, "BIOS_KEYBOARD=%s\n", cfg_bios_keyboard == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "LOWMEM=%s\n", cfg_lowmem == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "POINTER=%s\n", 
            g_use_mouse == 1 ? "mouse" : g_use_joystick == 1 ? "joystick" : "none");
    fprintf(f, "MOUSE_RATE=%.2lf\n", cfg_mouse_rate);
    fprintf(f, "FIRE_DELAY=%d\n", cfg_fire_delay);
    fprintf(f, "FALLING_DELAY=%d\n", cfg_falling_delay);
    fprintf(f, "INTEREST_RATE=%lf\n", cfg_interest_rate);
    fprintf(f, "INITIAL_CASH=%ld\n", cfg_initial_cash);
    fprintf(f, "COMPUTERS_BUY=%s\n", cfg_computers_buy == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "FREE_MARKET=%s\n", cfg_free_market == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "SCORING=%s\n", g_names_scoring[cfg_scoring]);
    fprintf(f, "AIR_VISCOSITY=%d\n", cfg_air_viscosity);
    fprintf(f, "GRAVITY=%lf\n", cfg_gravity);
    fprintf(f, "SUSPEND_DIRT=%d\n", 100 - cfg_suspend_dirt_inv);
    fprintf(f, "FALLING_TANKS=%s\n", cfg_falling_tanks == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "EDGES_EXTEND=%d\n", cfg_edges_extend);
    fprintf(f, "ELASTIC=%s\n", g_names_walls[cfg_elastic]);
    fprintf(f, "SKY=%s\n", g_sky_names[cfg_sky]);
    fprintf(f, "MAX_WIND=%d\n", cfg_max_wind);
    fprintf(f, "CHANGING_WIND=%s\n", cfg_changing_wind == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "HOSTILE_ENVIRONMENT=%s\n", cfg_hostile_environment == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "LAND1=%d\n", cfg_land1);
    fprintf(f, "LAND2=%d\n", cfg_land2);
    fprintf(f, "FLATLAND=%s\n", cfg_flatland == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "RANDOM_LAND=%s\n", cfg_random_land == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "MTN_PERCENT=%f\n", cfg_mtn_percent);
    fprintf(f, "FAST_COMPUTERS=%s\n", cfg_fast_computers == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "TALKING_TANKS=%s\n", g_names_talking[cfg_talking_tanks]);
    fprintf(f, "TALK_PROBABILITY=%d\n", cfg_talk_probability);
    fprintf(f, "TALK_DELAY=%d\n", cfg_talk_delay);
    fprintf(f, "ATTACK_COMMENTS=%s\n", cfg_attack_comments);
    fprintf(f, "DIE_COMMENTS=%s\n", cfg_die_comments);
    fprintf(f, "PLAY_MODE=%s\n", g_names_play_mode[cfg_play_mode]);
    fprintf(f, "STATUS_BAR=%s\n", cfg_status_bar == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "PLAY_ORDER=%s\n", g_names_play_order[cfg_play_order]);
    fprintf(f, "TEAM_MODE=%s\n", g_names_teams[cfg_team_mode]);
    fprintf(f, "ARMS=%d\n", cfg_arms);
    fprintf(f, "BOMB_ICON=%s\n", g_names_bomb_icon[cfg_bomb_icon]);
    fprintf(f, "TUNNELLING=%s\n", cfg_tunnelling == 0 ? g_msg_off : g_msg_on);
    fprintf(f, "EXPLOSION_SCALE=%s\n", g_names_scale[cfg_explosion_scale]);
    fprintf(f, "TRACE=%s\n", cfg_trace == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "EXTRA_DIRT=%s\n", cfg_extra_dirt == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "USELESS_ITEMS=%s\n", cfg_useless_items == 1 ? g_msg_on : g_msg_off);
    fprintf(f, "DAMAGE_TANKS_ON_IMPACT=%s\n", cfg_damage_tanks_on_impact == 1 ? g_msg_on : g_msg_off);
    fclose(f);
    restore_screen_area(area);
    pointer_show();
    return;
}
