/* mainmenu.cpp -- the main menu and its settings menus (Ghidra segment 44ed).
 *
 *     BCC -c -ml -N -v -vi mainmenu.cpp
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "dialog.h"
#include "land.h"

struct GraphicsMode {                   /* 0x44 bytes */
    char *name;
    char _p04[0x40];
};

extern int  cfg_bios_keyboard;          /* 0x502e */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  cfg_fast_computers;         /* 0x50ee */
extern int  g_unused_50f4;              /* 0x50f4 */
extern int  cfg_changing_wind;          /* 0x50fa */
extern int  cfg_extra_dirt;             /* 0x50fc */
extern int  cfg_useless_items;          /* 0x50fe */
extern int  cfg_lowmem;                 /* 0x510a */
extern int  cfg_sky;                    /* 0x5110 */
extern int  cfg_explosion_scale;        /* 0x5112 */
extern int  cfg_falling_delay;          /* 0x5116 */
extern int  cfg_talking_tanks;          /* 0x5118 */
extern int  cfg_talk_probability;       /* 0x511a */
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
extern int  g_invisible_shots;          /* 0x514e */
extern int  cfg_random_land;            /* 0x5150 */
extern int  cfg_elastic;                /* 0x5156 */
extern int  cfg_suspend_dirt_inv;       /* 0x5158: 100 - Suspend Dirt */
extern int  cfg_max_wind;               /* 0x515c */
extern int  cfg_computers_buy;          /* 0x515e */
extern int  cfg_maxrounds;              /* 0x5160 */
extern int  cfg_falling_tanks;          /* 0x5162 */
extern int  cfg_trace;                  /* 0x5168 */
extern long cfg_initial_cash;           /* 0x516a */
extern int  cfg_land1, cfg_land2;       /* 0x516e */
extern int  cfg_flatland;               /* 0x5172 */
extern double g_air_drag;               /* 0x5178 */
extern int  cfg_air_viscosity;          /* 0x5180 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  cfg_arms;                   /* 0x518a */
extern double cfg_interest_rate;        /* 0x5190 */
extern int  cfg_play_order;             /* 0x519c */
extern int  cfg_bomb_icon;              /* 0x51a2 */
extern char *g_sky_names[];             /* 0x621c */
extern int  g_sky_random;               /* 0x624e */
extern GraphicsMode g_video_modes[]; /* 0x6b66 */
extern int  g_graphics_mode_count;      /* 0x6dca */
extern int  g_graphics_mode;            /* 0x6e26 */
extern int  g_color_count;              /* 0x6e2c */
extern double cfg_mouse_rate;           /* 0x6e2e */
extern double g_mouse_scale_x;          /* 0x6e36 */
extern int  g_mouse_present;            /* 0x6e3e */
extern int  g_joystick_present;         /* 0x6e40 */
extern int  g_use_joystick;             /* 0x6e42 */
extern double g_pixel_aspect;           /* 0x6e5a */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_mountains_available;          /* 0xe1ea */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_use_mouse;                /* 0xef44 */
extern int  cfg_sound;                  /* 0xef46 */

extern char *g_msg_program;             /* 0x206c */
extern char *g_msg_subtitle;            /* 0x2070 */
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
extern char *g_msg_big;                 /* 0x20f8 */
extern char *g_msg_invisible;           /* 0x20fc */
extern char *g_msg_normal;              /* 0x2100 */
extern char *g_msg_medium;              /* 0x2104 */
extern char *g_msg_large;               /* 0x2108 */
extern char *g_msg_standard;            /* 0x210c */
extern char *g_msg_vel;                 /* 0x2110 */
extern char *g_msg_pos;                 /* 0x2114 */
extern char *g_msg_corporate;           /* 0x2118 */
extern char *g_msg_vicious;             /* 0x211c */
extern char *g_msg_sequential;          /* 0x2120 */
extern char *g_msg_simultaneous;        /* 0x2124 */
extern char *g_msg_synchronous;         /* 0x2128 */
extern char *g_msg_start;               /* 0x212c */
extern char *g_msg_players;             /* 0x2130 */
extern char *g_msg_rounds;              /* 0x2134 */
extern char *g_msg_sound_menu;          /* 0x2138 */
extern char *g_msg_hardware_menu;       /* 0x213c */
extern char *g_msg_economics_menu;      /* 0x2140 */
extern char *g_msg_landscape_menu;      /* 0x2144 */
extern char *g_msg_physics_menu;        /* 0x2148 */
extern char *g_msg_options_menu;        /* 0x214c */
extern char *g_msg_weapons_menu;        /* 0x2150 */
extern char *g_msg_save_changes;        /* 0x2154 */
extern char *g_msg_sound;               /* 0x2158 */
extern char *g_msg_flight_sounds;       /* 0x215c */
extern char *g_msg_graphics_mode;       /* 0x2160 */
extern char *g_msg_bios_keyboard;       /* 0x2164 */
extern char *g_msg_small_memory;        /* 0x2168 */
extern char *g_msg_firing_delay;        /* 0x2170 */
extern char *g_msg_interest_rate;       /* 0x2178 */
extern char *g_msg_initial_cash;        /* 0x217c */
extern char *g_msg_computers_buy;       /* 0x2180 */
extern char *g_msg_free_market;         /* 0x2184 */
extern char *g_msg_scoring_mode;        /* 0x2188 */
extern char *g_msg_bumpiness;           /* 0x218c */
extern char *g_msg_slope;               /* 0x2190 */
extern char *g_msg_flatten;             /* 0x2194 */
extern char *g_msg_random_land;         /* 0x2198 */
extern char *g_msg_air_viscosity;       /* 0x219c */
extern char *g_msg_gravity;             /* 0x21a0 */
extern char *g_msg_borders_extend;      /* 0x21a4 */
extern char *g_msg_effect_of_walls;               /* 0x21a8 */
extern char *g_msg_suspend_dirt;        /* 0x21ac */
extern char *g_msg_sky;                 /* 0x21b0 */
extern char *g_msg_max_wind;            /* 0x21b4 */
extern char *g_msg_changing_wind;       /* 0x21b8 */
extern char *g_msg_talking_tanks;       /* 0x21bc */
extern char *g_msg_attack_file;         /* 0x21c0 */
extern char *g_msg_die_file;            /* 0x21c4 */
extern char *g_msg_tanks_fall;          /* 0x21c8 */
extern char *g_msg_arms_level;          /* 0x21d0 */
extern char *g_msg_bomb_icon;           /* 0x21d4 */
extern char *g_msg_tunneling;           /* 0x21d8 */
extern char *g_msg_scale;               /* 0x21dc */
extern char *g_msg_trace_paths;         /* 0x21e0 */
extern char *g_msg_extra_dirt;          /* 0x21e4 */
extern char *g_msg_useless_items;       /* 0x21e8 */
extern char *g_msg_none;            /* 0x2284 */
extern char *g_msg_hostile;             /* 0x2290 */
extern char *g_msg_status_bar;          /* 0x2298 */
extern char *g_msg_losers_first;        /* 0x22b0 */
extern char *g_msg_winners_first;       /* 0x22b4 */
extern char *g_msg_round_robin;         /* 0x22b8 */
extern char *g_msg_computers;           /* 0x22bc */
extern char *g_msg_all;                 /* 0x22c0 */
extern char *g_msg_mouse;               /* 0x22c4 */
extern char *g_msg_joystick;            /* 0x22c8 */
extern char *g_msg_pointer;             /* 0x22cc */
extern char *g_msg_mouse_rate;          /* 0x22d0 */
extern char *g_msg_falling_delay;       /* 0x22dc */
extern char *g_msg_fast_computers;      /* 0x22e4 */
extern char *g_msg_talk_probability;    /* 0x22e8 */
extern char *g_msg_mode;                /* 0x22ec */
extern char *g_msg_play_order;          /* 0x22f0 */
extern char *g_msg_teams;               /* 0x22f4 */
extern char *g_msg_version;             /* 0x23fc */

extern void save_config();                                      /* 0x12a5:141a */
extern int  kb_set_mode(int mode);                              /* 0x21e6:0039 */
extern void pick_dirt_color();                                  /* 0x223a:049c */
extern void set_dirt_color_mask(int mask);                      /* 0x223a:0bcb */
extern void sky_restore_random();                               /* 0x32c2:00da */
extern void draw_raised_box(int x, int y, int width, int height, int color);    /* 0x3dab:000b */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern void debug_printf(char *format, ...);                    /* 0x3e60:000d */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void menu_fatal_error(char *format, ...);                /* 0x3f19:000c */
extern void pointer_enable(int on);                             /* 0x44e7:0097 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  text_width(char *s);                                /* 0x4589:0b87 */
extern void draw_title_text(int x, int y, char *s);             /* 0x4589:0c6d */

char *g_names_off_on[2] = { g_msg_off, g_msg_on };              /* 0x6280 */
char *g_names_scoring[3] = { g_msg_basic, g_msg_standard, g_msg_greedy };       /* 0x6288 */
char *g_names_walls[8] = {                                      /* 0x6294 */
    g_msg_none, g_msg_wrap, g_msg_padded, g_msg_rubber,
    g_msg_spring, g_msg_concrete, g_msg_random, g_msg_erratic
};
char *g_names_flight_sounds[3] = { g_msg_off, g_msg_vel, g_msg_pos };           /* 0x62b4 */
char *g_names_bomb_icon[3] = { g_msg_small, g_msg_big, g_msg_invisible };       /* 0x62c0 */
char *g_names_scale[3] = { g_msg_normal, g_msg_medium, g_msg_large };           /* 0x62cc */
char *g_names_talking[3] = { g_msg_off, g_msg_computers, g_msg_all };           /* 0x62d8 */
char *g_names_play_order[4] = {                                 /* 0x62e4 */
    g_msg_random, g_msg_losers_first, g_msg_winners_first, g_msg_round_robin
};
char *g_names_play_mode[3] = {                                  /* 0x62f4 */
    g_msg_sequential, g_msg_simultaneous, g_msg_synchronous
};
char *g_names_teams[4] = {                                      /* 0x6300 */
    g_msg_none, g_msg_standard, g_msg_corporate, g_msg_vicious
};
int  g_quiet_sky = 1;                   /* 0x6310: 1 = no box while the sky is made */
int  cfg_graphics_mode_saved = 0;       /* 0x6312 */
int  g_settings_unsaved = 0;            /* 0x6314 */
int  g_menu_spacing[2] = { 25, 17 };    /* 0x6316 */

char *g_pointer_names[3];               /* 0xecc8 */
int  g_menu_ecd4;                       /* 0xecd4 */
int  g_menu_ecd6;                       /* 0xecd6 */
char cfg_attack_comments[64];               /* 0xecd8 */
char cfg_die_comments[64];                  /* 0xed18 */
int  g_small_menu;                      /* 0xed58 */
void (*g_icon_draw)(int i, int x1, int y1, int x2, int y2);     /* 0xed5a */
int  g_icon_count;                      /* 0xed5e */

/* pointer_option_enabled (44ed:0000) */
int pointer_option_enabled()
{
    return g_mouse_present != 0 || g_joystick_present != 0;
}

/* mouse_present (44ed:0027) */
int mouse_present()
{
    return g_mouse_present;
}

/* joystick_present (44ed:003c) */
int joystick_present()
{
    return g_joystick_present;
}

/* get_unused_flag_50f4 (44ed:0051) */
int get_unused_flag_50f4()
{
    return g_unused_50f4;
}

/* is_filename_char (44ed:0066) */
int is_filename_char(int c)
{
    if (isalnum(c) || c == '.')
        return 1;
    return 0;
}

/* main_menu_changed (44ed:0090) */
int main_menu_changed(Dialog *menu)
{
    Dialog *w;
    int changed;

    changed = 0;
    w = menu;
    if (w->widgets[1]->number != cfg_maxplayers) {
        cfg_maxplayers = w->widgets[1]->number;
        changed = 1;
    }
    if (w->widgets[2]->number != cfg_maxrounds) {
        cfg_maxrounds = w->widgets[2]->number;
        changed = 1;
    }
    if (changed != 0 && g_settings_unsaved == 0) {
        g_settings_unsaved = 1;
        dialog_update_enabled(menu);
    }
    return 0;
}

/* menu_start_clicked (44ed:014c) */
int menu_start_clicked()
{
    return 1;
}

/* menu_save_clicked (44ed:0161) */
int menu_save_clicked(Dialog *menu)
{
    save_config();
    g_settings_unsaved = 0;
    dialog_update_enabled(menu);
    return 0;
}

/* sky_option_enabled (44ed:018e) */
int sky_option_enabled()
{
    return g_color_count >= 256;
}

/* run_settings_submenu (44ed:01af) */
int run_settings_submenu(Dialog *menu, int button)
{
    Dialog *w;
    int count, i, step;
    int changed;
    char *names[20];

    changed = 0;
    step = 15;
    if (g_graphics_mode_count > 20)
        menu_fatal_error("Too many drivers in SubMenu.\n");
    for (i = 0; i < g_graphics_mode_count; i++)
        names[i] = g_video_modes[i].name;
    dialog_dim_others(menu, button, 1);
    w = dialog_create(110, 50, 310, 140);
    switch (menu->widgets[button]->value) {
    case 0:
        dialog_add_choice(w, 10, 5, g_msg_sound, dialog_ok, cfg_sound, 2, g_names_off_on);
        dialog_add_choice(w, 10, step + 5, g_msg_flight_sounds, dialog_ok, cfg_fly_sound, 3, g_names_flight_sounds);
        break;
    case 1:
        dialog_add_choice(w, 10, 5, g_msg_graphics_mode, dialog_ok, cfg_graphics_mode_saved, g_graphics_mode_count, names);
        dialog_add_checkbox(w, 10, step + 5, g_msg_bios_keyboard, dialog_ok, cfg_bios_keyboard);
        dialog_add_checkbox(w, 10, step * 2 + 5, g_msg_small_memory, dialog_ok, cfg_lowmem);
        g_pointer_names[0] = g_msg_none;
        count = 1;
        if (g_mouse_present != 0) {
            g_pointer_names[count] = g_msg_mouse;
            count++;
        }
        if (g_joystick_present != 0) {
            g_pointer_names[count] = g_msg_joystick;
            count++;
        }
        i = 0;
        if (g_use_mouse != 0)
            i = 1;
        if (g_use_joystick != 0)
            i = count - 1;
        dialog_add_choice(w, 10, step * 3 + 5, g_msg_pointer, pointer_option_enabled, i, count, g_pointer_names);
        dialog_add_spinner(w, 10, step * 4 + 5, g_msg_mouse_rate, mouse_present,
                           cfg_mouse_rate, 0.1, 5.0, 0.5, 1);
        dialog_add_spinner(w, 10, step * 5 + 5, g_msg_firing_delay, dialog_ok,
                           cfg_fire_delay, 0.0, 500.0, 5.0, 0);
        dialog_add_spinner(w, 10, step * 6 + 5, g_msg_falling_delay, dialog_ok,
                           cfg_falling_delay, 0.0, 1000.0, 5.0, 0);
        break;
    case 2:
        dialog_add_spinner(w, 10, 5, g_msg_interest_rate, dialog_ok,
                           cfg_interest_rate, 0.0, 0.3, 0.01, 2);
        dialog_add_spinner(w, 10, step + 5, g_msg_initial_cash, dialog_ok,
                           cfg_initial_cash, 0.0, 1000000.0, 5000.0, 0);
        dialog_add_checkbox(w, 10, step * 2 + 5, g_msg_computers_buy, dialog_ok, cfg_computers_buy);
        dialog_add_checkbox(w, 10, step * 3 + 5, g_msg_free_market, dialog_ok, cfg_free_market);
        dialog_add_choice(w, 10, step * 4 + 5, g_msg_scoring_mode, dialog_ok, cfg_scoring, 3, g_names_scoring);
        break;
    case 3:
        dialog_add_spinner(w, 10, 5, g_msg_air_viscosity, dialog_ok,
                           cfg_air_viscosity, 0.0, 20.0, 1.0, 0);
        dialog_add_spinner(w, 10, step + 5, g_msg_gravity, dialog_ok,
                           cfg_gravity, 0.05, 10.0, 0.1, 1);
        dialog_add_spinner(w, 10, step * 2 + 5, g_msg_suspend_dirt, dialog_ok,
                           100.0 - cfg_suspend_dirt_inv, 0.0, 100.0, 5.0, 0);
        dialog_add_checkbox(w, 10, step * 3 + 5, g_msg_tanks_fall, dialog_ok, cfg_falling_tanks);
        dialog_add_spinner(w, 10, step * 4 + 5, g_msg_borders_extend, dialog_ok,
                           cfg_edges_extend, 0.0, 10000.0, 5.0, 0);
        dialog_add_choice(w, 10, step * 5 + 5, g_msg_effect_of_walls, dialog_ok, cfg_elastic, 8, g_names_walls);
        break;
    case 4:
        dialog_add_choice(w, 10, 5, g_msg_sky, sky_option_enabled, cfg_sky, g_sky_random + 1, g_sky_names);
        dialog_add_spinner(w, 10, step + 5, g_msg_max_wind, dialog_ok,
                           cfg_max_wind, 0.0, 500.0, 5.0, 0);
        dialog_add_checkbox(w, 10, step * 2 + 5, g_msg_changing_wind, dialog_ok, cfg_changing_wind);
        dialog_add_checkbox(w, 10, step * 3 + 5, g_msg_hostile, dialog_ok, cfg_hostile_environment);
        dialog_add_spinner(w, 10, step * 4 + 5, g_msg_bumpiness, dialog_ok,
                           cfg_land1, 0.0, 100.0, 2.0, 0);
        dialog_add_spinner(w, 10, step * 5 + 5, g_msg_slope, dialog_ok,
                           cfg_land2, 0.0, 100.0, 2.0, 0);
        dialog_add_checkbox(w, 10, step * 6 + 5, g_msg_flatten, dialog_ok, cfg_flatland);
        dialog_add_checkbox(w, 10, step * 7 + 5, g_msg_random_land, dialog_ok, cfg_random_land);
        dialog_add_spinner(w, 10, step * 8 + 5, "~Percent Scanned Mountains:", dialog_ok,
                           cfg_mtn_percent, 0.0, 100.0, 2.0, 0);
        break;
    case 5:
        dialog_add_choice(w, 10, 5, g_msg_mode, dialog_ok, cfg_play_mode, 3, g_names_play_mode);
        dialog_add_choice(w, 10, step + 5, g_msg_teams, dialog_ok, cfg_team_mode, 4, g_names_teams);
        dialog_add_checkbox(w, 10, step * 2 + 5, g_msg_status_bar, dialog_ok, cfg_status_bar);
        dialog_add_choice(w, 10, step * 3 + 5, g_msg_play_order, dialog_ok, cfg_play_order, 4, g_names_play_order);
        dialog_add_checkbox(w, 10, step * 4 + 5, g_msg_fast_computers, dialog_ok, cfg_fast_computers);
        dialog_add_choice(w, 10, step * 5 + 5, g_msg_talking_tanks, dialog_ok, cfg_talking_tanks, 3, g_names_talking);
        dialog_add_spinner(w, 10, step * 6 + 5, g_msg_talk_probability, dialog_ok,
                           cfg_talk_probability, 0.0, 100.0, 5.0, 0);
        dialog_add_text_field(w, 10, step * 7 + 5, g_msg_attack_file, dialog_ok, cfg_attack_comments, is_filename_char, 12);
        dialog_add_text_field(w, 10, step * 8 + 5, g_msg_die_file, dialog_ok, cfg_die_comments, is_filename_char, 12);
        dialog_align_text_fields(w);
        break;
    case 6:
        dialog_add_spinner(w, 10, 5, g_msg_arms_level, dialog_ok,
                           cfg_arms, 0.0, 4.0, 1.0, 0);
        dialog_add_choice(w, 10, step + 5, g_msg_bomb_icon, dialog_ok, cfg_bomb_icon, 3, g_names_bomb_icon);
        dialog_add_checkbox(w, 10, step * 2 + 5, g_msg_tunneling, dialog_ok, cfg_tunnelling);
        dialog_add_choice(w, 10, step * 3 + 5, g_msg_scale, dialog_ok, cfg_explosion_scale, 3, g_names_scale);
        dialog_add_checkbox(w, 10, step * 4 + 5, g_msg_trace_paths, dialog_ok, cfg_trace);
        dialog_add_checkbox(w, 10, step * 5 + 5, g_msg_extra_dirt, dialog_ok, cfg_extra_dirt);
        dialog_add_checkbox(w, 10, step * 6 + 5, g_msg_useless_items, dialog_ok, cfg_useless_items);
        break;
    }
    dialog_fit_size(w, 10);
    dialog_center(w, 100, 0, g_screen_right, g_screen_bottom);
    dialog_align_right_column(w);
    dialog_set_0c(w);
    dialog_run(w, 1);
    switch (menu->widgets[button]->value) {
    case 0:
        if (w->widgets[0]->value != cfg_sound) {
            cfg_sound = w->widgets[0]->value;
            changed = 1;
        }
        if (w->widgets[1]->value != cfg_fly_sound) {
            cfg_fly_sound = w->widgets[1]->value;
            changed = 1;
        }
        break;
    case 1:
        if (w->widgets[0]->value != cfg_graphics_mode_saved) {
            cfg_graphics_mode_saved = w->widgets[0]->value;
            changed = 1;
        }
        if (w->widgets[1]->value != cfg_bios_keyboard) {
            cfg_bios_keyboard = w->widgets[1]->value;
            changed = 1;
        }
        if (w->widgets[2]->value != cfg_lowmem) {
            cfg_lowmem = w->widgets[2]->value;
            changed = 1;
        }
        if (w->widgets[3]->value != i) {
            changed = 1;
            g_use_mouse = g_use_joystick = 0;
            if (w->widgets[3]->value > 0) {
                if (w->widgets[3]->value == 1 && g_mouse_present != 0)
                    g_use_mouse = 1;
                else
                    g_use_joystick = 1;
                pointer_enable(1);
            } else
                pointer_enable(0);
        }
        if (w->widgets[4]->number != cfg_mouse_rate) {
            cfg_mouse_rate = w->widgets[4]->number;
            changed = 1;
        }
        g_mouse_scale_x = cfg_mouse_rate * g_pixel_aspect;
        if (w->widgets[5]->number != cfg_fire_delay) {
            cfg_fire_delay = w->widgets[5]->number;
            changed = 1;
        }
        if (w->widgets[6]->number != cfg_falling_delay) {
            cfg_falling_delay = w->widgets[6]->number;
            changed = 1;
        }
        break;
    case 2:
        if (w->widgets[0]->number != cfg_interest_rate) {
            cfg_interest_rate = w->widgets[0]->number;
            changed = 1;
        }
        if (w->widgets[1]->number != cfg_initial_cash) {
            cfg_initial_cash = w->widgets[1]->number;
            changed = 1;
        }
        if (w->widgets[2]->value != cfg_computers_buy) {
            cfg_computers_buy = w->widgets[2]->value;
            changed = 1;
        }
        if (w->widgets[3]->value != cfg_free_market) {
            cfg_free_market = w->widgets[3]->value;
            changed = 1;
        }
        if (w->widgets[4]->value != cfg_scoring) {
            cfg_scoring = w->widgets[4]->value;
            changed = 1;
        }
        break;
    case 3:
        if (w->widgets[0]->number != cfg_air_viscosity) {
            cfg_air_viscosity = w->widgets[0]->number;
            g_air_drag = 1.0 - cfg_air_viscosity / 10000.0;
            changed = 1;
        }
        if (w->widgets[1]->number != cfg_gravity) {
            cfg_gravity = w->widgets[1]->number;
            changed = 1;
        }
        if (w->widgets[2]->number != 100.0 - cfg_suspend_dirt_inv) {
            cfg_suspend_dirt_inv = 100.0 - w->widgets[2]->number;
            changed = 1;
        }
        if (w->widgets[3]->value != cfg_falling_tanks) {
            cfg_falling_tanks = w->widgets[3]->value;
            changed = 1;
        }
        if (w->widgets[4]->number != cfg_edges_extend) {
            cfg_edges_extend = w->widgets[4]->number;
            changed = 1;
        }
        if (w->widgets[5]->value != cfg_elastic) {
            cfg_elastic = w->widgets[5]->value;
            changed = 1;
        }
        break;
    case 4:
        if (w->widgets[0]->value != cfg_sky) {
            cfg_sky = w->widgets[0]->value;
            changed = 1;
        }
        if (w->widgets[1]->number != cfg_max_wind) {
            cfg_max_wind = w->widgets[1]->number;
            changed = 1;
        }
        if (w->widgets[2]->value != cfg_changing_wind) {
            cfg_changing_wind = w->widgets[2]->value;
            changed = 1;
        }
        if (w->widgets[3]->value != cfg_hostile_environment) {
            cfg_hostile_environment = w->widgets[3]->value;
            changed = 1;
        }
        if (w->widgets[4]->number != cfg_land1) {
            cfg_land1 = w->widgets[4]->number;
            changed = 1;
        }
        if (w->widgets[5]->number != cfg_land2) {
            cfg_land2 = w->widgets[5]->number;
            changed = 1;
        }
        if (w->widgets[6]->value != cfg_flatland) {
            cfg_flatland = w->widgets[6]->value;
            changed = 1;
        }
        if (w->widgets[7]->value != cfg_random_land) {
            cfg_random_land = w->widgets[7]->value;
            changed = 1;
        }
        if (w->widgets[8]->number != cfg_mtn_percent) {
            cfg_mtn_percent = w->widgets[8]->number;
            changed = 1;
        }
        break;
    case 5:
        if (w->widgets[0]->value != cfg_play_mode) {
            cfg_play_mode = w->widgets[0]->value;
            changed = 1;
        }
        if (w->widgets[1]->value != cfg_team_mode) {
            cfg_team_mode = w->widgets[1]->value;
            changed = 1;
        }
        if (w->widgets[2]->value != cfg_status_bar) {
            cfg_status_bar = w->widgets[2]->value;
            changed = 1;
        }
        if (w->widgets[3]->value != cfg_play_order) {
            cfg_play_order = w->widgets[3]->value;
            changed = 1;
        }
        if (w->widgets[4]->value != cfg_fast_computers) {
            cfg_fast_computers = w->widgets[4]->value;
            changed = 1;
        }
        if (w->widgets[5]->value != cfg_talking_tanks) {
            cfg_talking_tanks = w->widgets[5]->value;
            changed = 1;
        }
        if (w->widgets[6]->number != cfg_talk_probability) {
            cfg_talk_probability = w->widgets[6]->number;
            changed = 1;
        }
        if (strcmp(w->widgets[7]->text, cfg_attack_comments) != 0) {
            strcpy(cfg_attack_comments, w->widgets[7]->text);
            changed = 1;
        }
        if (strcmp(w->widgets[8]->text, cfg_die_comments) != 0) {
            strcpy(cfg_die_comments, w->widgets[8]->text);
            changed = 1;
        }
        break;
    case 6:
        if (w->widgets[0]->number != cfg_arms) {
            cfg_arms = w->widgets[0]->number;
            changed = 1;
        }
        if (w->widgets[1]->value != cfg_bomb_icon) {
            cfg_bomb_icon = w->widgets[1]->value;
            changed = 1;
        }
        if (w->widgets[2]->value != cfg_tunnelling) {
            cfg_tunnelling = w->widgets[2]->value;
            changed = 1;
        }
        if (w->widgets[3]->value != cfg_explosion_scale) {
            cfg_explosion_scale = w->widgets[3]->value;
            changed = 1;
        }
        if (w->widgets[4]->value != cfg_trace) {
            cfg_trace = w->widgets[4]->value;
            changed = 1;
        }
        if (w->widgets[5]->value != cfg_extra_dirt) {
            cfg_extra_dirt = w->widgets[5]->value;
            changed = 1;
        }
        if (w->widgets[6]->value != cfg_useless_items) {
            cfg_useless_items = w->widgets[6]->value;
            changed = 1;
        }
        break;
    }
    dialog_destroy(w);
    dialog_dim_others(menu, button, 0);
    if (changed != 0 && g_settings_unsaved == 0) {
        g_settings_unsaved = 1;
        dialog_update_enabled(menu);
    }
    if (cfg_graphics_mode_saved != g_graphics_mode)
        debug_printf("Graphics mode changed!\n");
    return 0;
}

/* settings_unsaved (44ed:16ec) */
int settings_unsaved()
{
    return g_settings_unsaved;
}

/* icon_grid_draw (44ed:1701) */
void icon_grid_draw(Dialog *w)
{
    int i;
    int dx, dy;

    dx = dy = 5;
    for (i = 0; i < g_icon_count; i++)
        (*g_icon_draw)(i, w->widgets[i]->x1 + dx, w->widgets[i]->y1 + dy,
                       w->widgets[i]->x2 - dx, w->widgets[i]->y2 - dy);
    return;
}

/* icon_grid_dialog (44ed:1789): not used. The sizes are never set. */
Dialog *icon_grid_dialog(char *unused, int count, int columns,
                         void (*draw)(int i, int x1, int y1, int x2, int y2), Action on_press)
{
    Dialog *w;
    int width, height, gap, left, top;
    int column, row, rows;
    int i;

    g_icon_draw = draw;
    g_icon_count = count;
    rows = (count + columns - 1) / columns;
    w = dialog_create(0, 0, 100, g_screen_bottom);
    dialog_set_on_draw(w, icon_grid_draw);
    for (i = 0; i < count; i++) {
        column = i % rows;
        row = i / rows;
        dialog_add_button(w, (width + columns) * column + left, (height + gap) * row + top,
                          width, height, "", dialog_ok, i, on_press);
    }
    return w;
}

/* run_main_menu (44ed:1870) */
void run_main_menu()
{
    int y, top, right;
    Dialog *menu;
    int left, x, old_mode, two_lines;
    int i;

    two_lines = 0;
    if (g_screen_bottom <= 200) {
        g_small_menu = 1;
        g_menu_ecd4 = 4;
        g_menu_ecd6 = 0;
        left = 5;
        top = 5;
    } else {
        g_small_menu = 0;
        left = 12;
        g_menu_ecd4 = 5;
        g_menu_ecd6 = 4;
        top = 15;
    }
    cfg_graphics_mode_saved = g_graphics_mode;
    menu = dialog_create(0, 0, 100, g_screen_bottom);
    menu->f0e = 0;
    dialog_set_after_action(menu, main_menu_changed);
    dialog_add_button(menu, left, top, 80, -1, g_msg_start, dialog_ok, 1,
                      (Action)menu_start_clicked);
    dialog_add_spinner(menu, left, g_menu_spacing[g_small_menu] + top, g_msg_players, dialog_ok,
                       cfg_maxplayers, 2.0, 10.0, 1.0, 0);
    dialog_add_spinner(menu, left, g_menu_spacing[g_small_menu] * 2 + top, g_msg_rounds, dialog_ok,
                       cfg_maxrounds, 5.0, 1000.0, 5.0, 0);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 3 + top, -1, -1,
                      g_msg_sound_menu, dialog_ok, 0, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 4 + top, -1, -1,
                      g_msg_hardware_menu, dialog_ok, 1, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 5 + top, -1, -1,
                      g_msg_economics_menu, dialog_ok, 2, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 6 + top, -1, -1,
                      g_msg_physics_menu, dialog_ok, 3, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 7 + top, -1, -1,
                      g_msg_landscape_menu, dialog_ok, 4, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 8 + top, -1, -1,
                      g_msg_options_menu, dialog_ok, 5, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 9 + top, -1, -1,
                      g_msg_weapons_menu, dialog_ok, 6, (Action)run_settings_submenu);
    dialog_add_button(menu, left, g_menu_spacing[g_small_menu] * 10 + top, -1, -1,
                      g_msg_save_changes, settings_unsaved, 1, (Action)menu_save_clicked);
    right = 0;
    for (i = 0; i < menu->count; i++) {
        if (menu->widgets[i]->kind == 9)
            continue;
        if (menu->widgets[i]->x2 > right)
            right = menu->widgets[i]->x2;
    }
    menu->x2 = menu->x1 + right + left;
    x = menu->x2;
    if (text_width("Copyright (c) 1991-1995 Wendell Hicken") > g_screen_right - x - 10)
        two_lines = 1;
    draw_raised_box(0, 0, g_screen_right, g_screen_bottom, g_color_panel);
    draw_sunken_frame(x, 6, g_screen_right - 6, g_screen_bottom - (two_lines != 0 ? 50 : 36));
    {
        ScannedMountain mountain;
        LandGenerator *land;
        int land1, land2, flatland, sky;
        DefaultLand plain;

        if (g_mountains_available != 0) {
            land = &mountain;
            mountain.choose_random();
        } else {
            land = &plain;
            pick_dirt_color();
            set_dirt_color_mask(0);
        }
        land1 = cfg_land1;
        land2 = cfg_land2;
        flatland = cfg_flatland;
        cfg_land1 = 20;
        cfg_land2 = 20;
        cfg_flatland = 1;
        sky = cfg_sky;
        if (g_color_count >= 256)
            cfg_sky = 4;
        g_quiet_sky = 1;
        land->paint(x + 1, g_screen_bottom - (two_lines != 0 ? 51 : 37), g_screen_right - 7, 7);
        cfg_land1 = land1;
        cfg_land2 = land2;
        cfg_flatland = flatland;
        cfg_sky = sky;
        g_quiet_sky = 0;
        sky_restore_random();
    }
    if (g_screen_bottom < 200)
        y = 2;
    else
        y = 11;
    i = text_width(g_msg_program) * 2 + 4;
    draw_title_text((g_screen_right - x - i) / 2 + x, y, g_msg_program);
    if (g_screen_bottom < 210)
        y = 27;
    else
        y = 41;
    i = text_width(g_msg_subtitle);
    draw_text((g_screen_right - x - i) / 2 + x, y, g_msg_subtitle);
    if (g_screen_bottom < 210)
        y = 52;
    else
        y = 71;
    i = text_width("** Shareware Version **");
    draw_text((g_screen_right - x - i) / 2 + x, y, "** Shareware Version **");
    set_draw_color(g_color_black);
    y = g_screen_bottom - 20;
    strcpy(g_text_buffer, "Copyright (c) 1991-1995 Wendell Hicken");
    i = text_width(g_text_buffer);
    if (g_screen_right - x - 10 < i) {
        y -= 13;
        strcpy(g_text_buffer, "Copyright (c) 1991-1995");
        i = text_width(g_text_buffer);
        draw_text((g_screen_right - x - i) / 2 + x, y, g_text_buffer);
        strcpy(g_text_buffer, "Wendell Hicken");
        i = text_width(g_text_buffer);
        draw_text((g_screen_right - x - i) / 2 + x, y + 13, g_text_buffer);
    } else
        draw_text((g_screen_right - x - i) / 2 + x, y, g_text_buffer);
    y -= 13;
    sprintf(g_text_buffer, "%s %s", g_msg_version, "1.50");
    i = text_width(g_text_buffer);
    draw_text((g_screen_right - x - i) / 2 + x, y, g_text_buffer);
    dialog_set_0c(menu);
    dialog_set_0a(menu);
    old_mode = kb_set_mode(1);
    dialog_run(menu, 0);
    kb_set_mode(old_mode);
    dialog_destroy(menu);
    if (cfg_sound == 0)
        cfg_fly_sound = 0;
    if (cfg_bomb_icon == 2) {
        cfg_bomb_icon = 0;
        g_invisible_shots = 1;
    }
    return;
}

/* init_option_strings (44ed:2058) is made by the compiler for the name lists. */
