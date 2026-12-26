/* game.cpp -- the main program and the rounds (Ghidra segment 33a1).
 *
 *     BCC -c -ml -N -v -vi game.cpp
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <dos.h>
#include <math.h>
#include <time.h>
#include <new.h>
#include "player.h"

struct GraphicsMode {                   /* 0x44 bytes */
    char *name;
    char _p04[0x40];
};
struct Weapon {                         /* 0x34 bytes */
    char *name;
    unsigned base_price;
    int  bundle_size, arms_level;
    void (*fire)(int x, int y);         /* +0x0a */
    int  blast_radius;                  /* +0x0e */
    void (*post_step)();
    void (*hit)(int x, int y);
    int  scaled_radius;                 /* +0x18 */
    char _p1a[0x1a];
};


extern char *g_msg_program;             /* 0x206c */
extern char *g_msg_initializing;        /* 0x21f0 */
extern char *g_msg_registered;          /* 0x23a0 */
extern int  g_debug_output;             /* 0x6e64 */
extern int  g_graphics_mode;            /* 0x6e26 */
extern int  g_graphics_mode_count;      /* 0x6dca */
extern GraphicsMode g_video_modes[]; /* 0x6b66 */
extern int  g_nofloat;                  /* 0x1c84 */
extern void (*g_draw_shot_fn)(int x, int y);    /* 0x1c8a */
extern int  g_color_count;              /* 0x6e2c */
extern int  g_use_mouse;                /* 0xef44 */
extern int  g_control_panel_active;     /* 0x1c16 */
extern int  g_shield_kind_count;        /* 0x61e4 */
extern Shield g_shield_types[];         /* 0x616c */
extern Weapon g_weapons[];              /* 0x11f6 */
extern int  g_color_cursor, g_color_text, g_color_disabled, g_color_white,
            g_color_panel, g_color_grey45, g_color_black, g_color_light_edge,
            g_color_dark_edge, g_color_shadow_edge;     /* 0xef20.. */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */
extern int  (*g_get_pixel)(int x, int y);                       /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */

extern int cfg_bios_keyboard;            /* 0x502e */

int cfg_maxplayers = 2;                 /* 0x50d4 */
int g_turn_active = 0;                  /* 0x50d6 */
int g_is_cavern = 0;                    /* 0x50d8 */
double g_explosion_scale = 1.0;         /* 0x50da */
int g_in_round = 0;                     /* 0x50e2 */
long g_start_health = 100;              /* 0x50e4 */
int g_team_count = 0;                   /* 0x50e8 */
int cfg_team_mode = 0;                  /* 0x50ea */
int g_dirt_settling = 0;                /* 0x50ec */
int cfg_fast_computers = 1;             /* 0x50ee */
int g_fast_mode = 0;                    /* 0x50f0 */
int g_mayhem = 0;                       /* 0x50f2 */
int g_unused_50f4 = 1;                  /* 0x50f4 */
int g_leave_game = 0;                   /* 0x50f6 */
int g_traces_on_screen = 0;             /* 0x50f8 */
int cfg_changing_wind = 0;              /* 0x50fa */
int cfg_extra_dirt = 0;                 /* 0x50fc */
int cfg_useless_items = 0;              /* 0x50fe */
int g_unused_5100 = 1;                  /* 0x5100 */
int g_unused_5102 = 0;                  /* 0x5102: no reference */
char *g_blast_texture = 0;              /* 0x5104 */
int g_auto_defense_panel = 0;           /* 0x5108 */
int cfg_lowmem = 0;                     /* 0x510a */
int g_unused_510c = 1;                  /* 0x510c: no reference */
int g_walls_wrap = 0;                   /* 0x510e */
int cfg_sky = 0;                        /* 0x5110 */
int cfg_explosion_scale = 0;            /* 0x5112 */
int cfg_damage_tanks_on_impact = 0;     /* 0x5114 */
int cfg_falling_delay = 20;             /* 0x5116 */
int cfg_talking_tanks = 0;              /* 0x5118 */
int cfg_talk_probability = 100;         /* 0x511a */
int cfg_talk_delay = 30;                /* 0x511c */
int g_unused_511e = 0;                  /* 0x511e: no reference */
int g_unused_5120 = 0;                  /* 0x5120: no reference */
int g_unused_5122 = 0;                  /* 0x5122: no reference */
int g_unused_5124 = 0;                  /* 0x5124: no reference */
int g_unused_5126 = 0;                  /* 0x5126: no reference */
int g_unused_5128 = 0;                  /* 0x5128: no reference */
double cfg_gravity = 0.2;               /* 0x512a */
double cfg_mtn_percent = 0.2;           /* 0x5132 */
int cfg_tunnelling = 1;                 /* 0x513a */
int cfg_hostile_environment = 1;        /* 0x513c */
int cfg_edges_extend = 75;              /* 0x513e */
int cfg_fire_delay = 100;               /* 0x5140 */
int cfg_status_bar = 0;                 /* 0x5142 */
int g_second_text_row = 0;              /* 0x5144 */
int cfg_fly_sound = 0;                  /* 0x5146 */
int cfg_scoring = 1;                    /* 0x5148 */
int cfg_free_market = 0;                /* 0x514a */
int g_dirt_settle_defer = 0;            /* 0x514c */
int g_invisible_shots = 0;              /* 0x514e */
int cfg_random_land = 0;                /* 0x5150 */
int g_unused_5152 = 15;                 /* 0x5152: no reference */
int g_wall_type = 0;                    /* 0x5154 */
int cfg_elastic = 0;                    /* 0x5156 */
int cfg_suspend_dirt_inv = 100;         /* 0x5158 */
int g_wind = 0;                         /* 0x515a */
int cfg_max_wind = 200;                 /* 0x515c */
int cfg_computers_buy = 1;              /* 0x515e */
int cfg_maxrounds = 10;                 /* 0x5160 */
int cfg_falling_tanks = 1;              /* 0x5162 */
int g_fall_damage_per_step = 2;         /* 0x5164 */
int g_unused_5166 = 0;                  /* 0x5166: no reference */
int cfg_trace = 0;                      /* 0x5168 */
long cfg_initial_cash = 0;              /* 0x516a */
int cfg_land1 = 20;                     /* 0x516e */
int cfg_land2 = 20;                     /* 0x5170 */
int cfg_flatland = 0;                   /* 0x5172 */
int g_dirt_min_x = 1000;                /* 0x5174 */
int g_dirt_max_x = 0;                   /* 0x5176 */
double g_air_drag = 1.0;                /* 0x5178 */
int cfg_air_viscosity = 0;              /* 0x5180 */
Player *g_current_player = 0;           /* 0x5182 */
int g_heat_range = 40;                  /* 0x5186 */
int cfg_play_mode = 0;                  /* 0x5188 */
int cfg_arms = 4;                       /* 0x518a */
int g_max_arms = 4;                     /* 0x518c */
int g_status_y = 5;                     /* 0x518e */
double cfg_interest_rate = 0.05;        /* 0x5190 */
int g_registered = 0;                   /* 0x5198 */
unsigned _stklen = 10240;               /* 0x519a */
int cfg_play_order = 0;                 /* 0x519c */
int g_can_reassign = 0;                 /* 0x519e */
int g_game_running = 0;                 /* 0x51a0 */
int cfg_bomb_icon = 1;                  /* 0x51a2 */
int g_last_first_player = -1;           /* 0x51a4 */
int g_plasma_radius = -1;               /* 0x51a6 */
int g_in_key_hook = 0;                  /* 0x51a8 */
int g_item_smoke_tracer;                /* 0xd546 */
int g_item_no_guidance;                 /* 0xd548 */
int g_item_heat_guidance;               /* 0xd54a */
int g_item_bal_guidance;                /* 0xd54c */
int g_item_horz_guidance;               /* 0xd54e */
int g_item_vert_guidance;               /* 0xd550 */
int g_item_lazy_boy;                    /* 0xd552 */
int g_item_parachute;                   /* 0xd554 */
int g_item_battery;                     /* 0xd556 */
int g_item_mag_deflector;               /* 0xd558 */
int g_item_shield;                      /* 0xd55a */
int g_item_force_shield;                /* 0xd55c */
int g_item_heavy_shield;                /* 0xd55e */
int g_item_super_mag;                   /* 0xd560 */
int g_item_auto_defense;                /* 0xd562 */
int g_item_fuel_tank;                   /* 0xd564 */
int g_item_contact_trigger;             /* 0xd566 */
Player g_players[10];                   /* 0xd568 */
int g_dirt_red;                         /* 0xdd4c */
int g_dirt_green;                       /* 0xdd4e */
int g_dirt_blue;                        /* 0xdd50 */
int g_shot_deflected;                   /* 0xdd52 */
Player *g_deflecting_player;            /* 0xdd54 */
Player *g_dying_tank;                   /* 0xdd58 */
int g_tanks_settling;                   /* 0xdd5c */
unsigned char g_shadow_palette[256][3]; /* 0xdd5e */
char g_text_buffer[256];                /* 0xe05e */
char g_text_buffer2[128];               /* 0xe15e */
Shield *g_current_shield;               /* 0xe1de */
int g_mass_kill;                        /* 0xe1e2 */
Player *g_hit_player;                   /* 0xe1e4 */
int g_hit_was_shield;                   /* 0xe1e8 */
int g_mountains_available;              /* 0xe1ea */
Team g_teams[10];                       /* 0xe1ec */
char g_player_keys[10][12];             /* 0xe2c8 */
int g_living_players;                   /* 0xe340 */
int g_round;                            /* 0xe342 */
int g_current_weapon;                   /* 0xe344 */
int g_impact_x;                         /* 0xe346 */
int g_impact_y;                         /* 0xe348 */
int g_shot_drawn_x[100];                /* 0xe34a */
int g_shot_drawn_y[100];                /* 0xe412 */
int g_projectile_index;                 /* 0xe4da */
double g_shot_vx;                       /* 0xe4dc */
double g_shot_vy;                       /* 0xe4e4 */
int g_shot_trace_color;                 /* 0xe4ec */
int g_guidance_in_use;                  /* 0xe4ee */
int g_weapon_count;                     /* 0xe4f0 */
int g_accessory_count;                  /* 0xe4f2 */
int g_first_turn_slot;                  /* 0xe4f4 */
Player *g_player_order[10];             /* 0xe4f6 */
int g_blast_texture_width;              /* 0xe51e */
int g_blast_texture_height;             /* 0xe520 */

extern void run_first_shopping();                               /* 0x0dbc:0306 */
extern void computer_turn();                                    /* 0x11b5:0003 */
extern void load_config(char *name, int ask);                   /* 0x12a5:0005 */
extern void mark_dirt_columns(int x1, int x2);                  /* 0x162c:0104 */
extern void settle_dirt();                                      /* 0x162c:0238 */
extern void print_exit_quote();                                 /* 0x169a:0001 */
extern void setup_items();                                      /* 0x16b3:00a4 */
extern void tank_fly_apart(Player *p);                          /* 0x171b:081b */
extern void tank_control_panel();                               /* 0x17a8:0930 */
extern void screen_wipe(int x1, int y1, int x2, int y2);        /* 0x1917:000b */
extern void alloc_projectiles();                                /* 0x1a4a:000d */
extern void remove_all_projectiles();                           /* 0x1a4a:0a90 */
extern void draw_shot_small(int x, int y);                      /* 0x1a4a:1a3b */
extern void draw_shot_big(int x, int y);                        /* 0x1a4a:1b74 */
extern void refresh_all_magnets();                              /* 0x1a4a:2a0e */
extern void debug_reopen_log();                                 /* 0x1d0b:0043 */
extern void firewall_summary();                                 /* 0x1d0b:005f */
extern void setup_players();                                    /* 0x2014:00d2 */
extern void set_all_player_palettes();                          /* 0x2014:1a52 */
extern void kb_set_hook(int (*hook)(int key, int shift));       /* 0x21e6:0006 */
extern void kb_poll_scan();                                     /* 0x21e6:0220 */
extern void kb_install();                                       /* 0x21e6:03f3 */
extern void kb_restore();                                       /* 0x21e6:0451 */
extern void setup_play_field();                                 /* 0x223a:02bd */
extern void setup_round_environment();                          /* 0x223a:04de */
extern void draw_dirt_pixel(int x, int y);                      /* 0x223a:0c20 */
extern void save_market();                                      /* 0x24e0:0252 */
extern char *make_plasma_texture(int width, int height, int n); /* 0x2869:0081 */
extern void human_turn();                                       /* 0x28b5:0000 */
extern void layout_status_simultaneous();                       /* 0x28b5:067b */
extern void layout_status_bar();                                /* 0x28b5:096e */
extern void draw_player_status(Player *p);                      /* 0x28b5:0c62 */
extern void player_start_round(Player *p);                      /* 0x2a16:0245 */
extern void player_set_angle(Player *p, int facing, int angle); /* 0x2a16:135d */
extern int  next_player(int *cursor, Player **p);               /* 0x2a16:1606 */
extern int  next_living_player(int *cursor, Player **p);        /* 0x2a16:1648 */
extern void player_set_palette();                               /* 0x2a16:18d0 */
extern void adjust_tank_contrast();                             /* 0x2a16:1ad8 */
extern void random_init(int seed);                              /* 0x2bf9:0004 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern int  mountain_count();                                   /* 0x2c44:07ec */
extern void sort_players_by_rank(int *order, int f);            /* 0x2cc4:0184 */
extern void show_rankings();                                    /* 0x2cc4:0983 */
extern void roller_hit(int x, int y);                           /* 0x2fbd:0003 */
extern void riot_bomb_hit(int x, int y);                        /* 0x2f76:03bd */
extern void missile_hit(int x, int y);                          /* 0x3d1e:0021 */
extern void award_survivors();                                  /* 0x3098:0001 */
extern void award_round_win();                                  /* 0x3098:00f3 */
extern void play_round_simultaneous();                          /* 0x3249:000f */
extern void black_sky_show(int f);                              /* 0x32c2:0a79 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */
extern void hostile_sky_event(int f);                           /* 0x32c2:1789 */
extern void free_sky();                                         /* 0x32c2:17eb */
extern void run_main_menu();                                    /* 0x34ed:1870 */
extern void play_round_synchronous(int first);                  /* 0x3855:000e */
extern void system_menu();                                      /* 0x3891:01e8 */
extern void draw_tank(Player *p, int mode, int f);              /* 0x3912:0007 */
extern void update_barrel(Player *p);                           /* 0x3912:021f */
extern void draw_shield(Player *p, int f);                      /* 0x3912:091b */
extern void timer_set_rate(int rate);                           /* 0x3b59:0063 */
extern void draw_raised_box(int x1, int y1, int x2, int y2, int color); /* 0x3dab:000b */
extern void offset_to_screen(int x, int y, int dx, int dy, int *sx, int *sy);   /* 0x3dcc:00a1 */
extern void debug_printf(char *format, ...);                    /* 0x3e60:000d */
extern void init_graphics();                                    /* 0x3ea1:0003 */
extern void exit_graphics();                                    /* 0x3ea1:0198 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void out_of_memory();                                    /* 0x3f15:0004 */
extern void pointer_set_colors(int white, int c1, int c2, int c3, int c4, int c5);      /* 0x44e7:0009 */
extern void pointer_init();                                     /* 0x44e7:00bf */
extern void pointer_exit();                                     /* 0x44e7:05e5 */
extern int  mouse_get_type();                                   /* 0x44e7:069c */
extern void detect_pointers();                                  /* 0x44e7:074d */
extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */
extern void set_overscan_color(int index);                      /* 0x456b:003f */
extern void set_hotkey_color(int color);                        /* 0x4589:0679 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  text_width(char *s);                                /* 0x4589:0b87 */

void quit_program();
void play_all_rounds();
void place_tanks();
void sequential_round_loop();
void auto_defense_setup();
void mass_kill_everyone();
int  round_is_over();
void startup_stub();
void prepare_weapon_settings();
int  system_menu_key_hook(int key, int shift);

inline int is_dirt(int color)
{
    return color >= 0x50 && color <= 0x68;
}

inline void swap_players(Player *&a, Player *&b)
{
    Player *t;

    t = a;
    a = b;
    b = t;
}

inline void redraw_tank(Player *p)
{
    draw_tank(p, 1, 0);
}

/* ctrl_break_handler (33a1:0004) */
int ctrl_break_handler()
{
    quit_program();
    return 0;
}

/* game_main (33a1:001d) */
void game_main(int argc, char **argv)
{
    int ask;
    char *config;
    int i, j;

    ask = 1;
    {
        char *s;

        s = getenv("ASGARD");
        if (s == 0 || strcmp(s, "frondheim") != 0)
            g_debug_output = 0;
        if (strcmp(s, "ragnarok") == 0)
            g_debug_output = 2;
    }
    config = "scorch.cfg";
    debug_reopen_log();
    set_new_handler(out_of_memory);
    timer_set_rate(200);
    printf("%s %s Copyright (c) 1991-1995 Wendell Hicken\n", g_msg_program, "1.50");
    for (i = 1; i < argc; i++) {
        int found;

        found = 0;
        for (j = 0; j < g_graphics_mode_count; j++)
            if (stricmp(argv[i], g_video_modes[j].name) == 0) {
                g_graphics_mode = j;
                ask = 0;
                found = 1;
                break;
            }
        if (found != 0)
            continue;
        if (stricmp(argv[i], "mayhem") == 0)
            g_mayhem = 1;
        else if (stricmp(argv[i], "nofloat") == 0)
            g_nofloat = 1;
        else if (found == 0)
            config = argv[i];
    }
    debug_printf("");
    detect_pointers();
    load_config(config, ask);
    if (g_registered == 0)
        startup_stub();
    else
        puts(g_msg_registered);
    random_init(time(0));
    ctrlbrk(ctrl_break_handler);
    alloc_projectiles();
    g_mountains_available = mountain_count();
    init_graphics();
    kb_set_hook(system_menu_key_hook);
    if (g_color_count < 256)
        cfg_sky = 0;
    g_color_grey45 = 0x97;
    g_color_black = 0x98;
    g_color_disabled = 0x99;
    g_color_white = 0x9b;
    g_color_shadow_edge = 0x9c;
    g_color_dark_edge = 0x9e;
    g_color_light_edge = 0x9f;
    g_color_cursor = 0xa2;
    g_color_text = g_color_black;
    g_color_panel = g_color_grey45;
    set_vga_color(g_color_black, 0, 0, 0);
    set_overscan_color(g_color_black);
    set_vga_color(0x50, 20, 63, 20);
    set_vga_color(g_color_dark_edge, 5, 5, 5);
    set_vga_color(g_color_shadow_edge, 15, 15, 15);
    set_vga_color(g_color_disabled, 30, 30, 30);
    set_vga_color(g_color_grey45, 45, 45, 45);
    set_vga_color(g_color_light_edge, 55, 55, 55);
    set_vga_color(g_color_white, 63, 63, 63);
    set_vga_color(0x78, 9, 9, 31);
    set_vga_color(0x9a, 40, 40, 63);
    set_vga_color(0x57, 40, 40, 63);
    set_vga_color(0x96, 50, 50, 50);
    set_vga_color(0x9d, 50, 50, 50);
    set_vga_color(0xa1, 10, 63, 63);
    set_hotkey_color(0xa1);
    player_set_palette();
    (*g_put_pixel)(0x130, 0x1c2, g_color_black);
    (*g_put_pixel)(0x131, 0x1c2, g_color_black);
    (*g_put_pixel)(0x132, 0x1c2, g_color_black);
    (*g_put_pixel)(0x133, 0x1c2, g_color_black);
    if (g_use_mouse != 0 && mouse_get_type() == 4)
        cfg_bios_keyboard = 1;
    pointer_set_colors(g_color_white, g_color_disabled, g_color_light_edge, g_color_dark_edge,
                       g_color_shadow_edge, g_color_grey45);
    kb_install();
    pointer_init();
    g_leave_game = 0;
    do {
        g_can_reassign = 0;
        g_game_running = 0;
        if (g_leave_game != 0)
            screen_wipe(0, 0, g_screen_right, g_screen_bottom);
        g_field_left = 0;
        g_field_top = 0;
        g_field_right = g_screen_right;
        g_field_bottom = g_screen_bottom;
        if (g_leave_game != 2) {
            int width, x;

            g_leave_game = 0;
            run_main_menu();
            g_game_running = 1;
            width = text_width(g_msg_initializing);
            x = 120;
            if (x + width + 10 > g_screen_right)
                x = g_screen_right - width - 15;
            draw_raised_box(x, 110, width + 10, 22, g_color_panel);
            set_draw_color(g_color_text);
            draw_text(x + 5, 115, g_msg_initializing);
            prepare_weapon_settings();
            if (g_leave_game != 2) {
                setup_players();
                g_round = 0;
            }
            if (g_leave_game != 0)
                continue;
        }
        g_can_reassign = 1;
        g_game_running = 1;
        g_leave_game = 0;
        setup_play_field();
        if (cfg_initial_cash > 3000) {
            set_all_player_palettes();
            screen_wipe(g_field_left, g_field_top, g_field_right, g_field_bottom);
            run_first_shopping();
        }
        if (g_leave_game == 0)
            play_all_rounds();
        g_unused_50f4 = 0;
    } while (g_leave_game != 0);
    quit_program();
}

/* quit_program (33a1:054a) */
void quit_program()
{
    timer_set_rate(0);
    pointer_exit();
    kb_restore();
    exit_graphics();
    save_market();
    delete[] g_blast_texture;
    free_sky();
    print_exit_quote();
    printf("<<Press any key>>");
    fflush(stdout);
    while (kbhit())
        getch();
    getch();
    printf("\b\b\b\b\b\b\b\b\b\b\b\b\b\b\b\b\b");
    printf("                 ");
    fflush(stdout);
    firewall_summary();
    exit(0);
}

/* play_all_rounds (33a1:05ee) */
void play_all_rounds()
{
    while (g_round < cfg_maxrounds) {
        switch (cfg_play_mode) {
        case 0:
        case 2:
            layout_status_bar();
            break;
        case 1:
            layout_status_simultaneous();
            break;
        }
        setup_round_environment();
        place_tanks();
        g_in_round = 1;
        black_sky_show(0);
        auto_defense_setup();
        switch (cfg_play_mode) {
        case 1:
            play_round_simultaneous();
            break;
        case 2:
            play_round_synchronous(g_first_turn_slot);
            break;
        case 0:
            sequential_round_loop();
            break;
        }
        award_round_win();
        if (g_leave_game != 0)
            break;
        g_traces_on_screen = 0;
        g_in_round = 0;
        g_round++;
        show_rankings();
        if (g_leave_game != 0)
            break;
    }
    g_in_round = 0;
}

/* human_is_alive (33a1:06aa) */
int human_is_alive()
{
    int cursor;
    Player *p;

    cursor = 0;
    while (next_living_player(&cursor, &p) != 0)
        if (p->computer_type == 0)
            return 1;
    return 0;
}

/* sequential_round_loop (33a1:06eb) */
void sequential_round_loop()
{
    Player *p;
    int i;

    g_mass_kill = 0;
    i = g_first_turn_slot;
    while (round_is_over() == 0) {
        refresh_all_magnets();
        kb_poll_scan();
        if (cfg_fast_computers != 0 && human_is_alive() == 0)
            g_fast_mode = 1;
        else
            g_fast_mode = 0;
        if (g_mass_kill != 0) {
            mass_kill_everyone();
            return;
        }
        if (g_leave_game != 0)
            return;
        while ((p = g_player_order[i], p->alive) == 0)
            if (++i == cfg_maxplayers)
                i = 0;
        g_dirt_settling = 0;
        g_turn_active = 1;
        draw_player_status(p);
        if (p->computer_type > 0)
            computer_turn();
        else
            human_turn();
        g_current_player = 0;
        g_turn_active = 0;
        if (g_mass_kill == 0 && g_leave_game == 0)
            hostile_sky_event(1);
        if (++i == cfg_maxplayers)
            i = 0;
    }
    g_current_player = 0;
    return;
}

/* drop_tank_on_land (33a1:07f2) */
void drop_tank_on_land(Player *p)
{
    int ground[21];
    int i, landed;

    p->y = g_field_top;
    landed = 0;
    while (landed == 0) {
        landed = 1;
        p->y++;
        for (i = -p->half_width; p->half_width >= i; i++) {
            if (!is_dirt((*g_get_pixel)(p->x + i, p->y + 1))) {
                landed = 0;
                ground[p->half_width + i] = 0;
            } else
                ground[p->half_width + i] = 1;
        }
        if (landed == 0)
            for (i = 0; p->half_width * 2 >= i; i++)
                if (ground[i] != 0)
                    draw_sky_pixel(p->x + i - p->half_width, p->y + 1);
    }
}

/* place_tank_in_cavern (33a1:08e7) */
void place_tank_in_cavern(Player *p)
{
    int found, middle;
    int y, i;

    middle = (g_field_top + g_field_bottom) / 2;
    for (y = g_field_bottom; y >= middle; y--)
        if (!is_dirt((*g_get_pixel)(p->x, y)))
            break;
    p->y = y;
    found = 1;
    for (y = p->y; y >= middle && found != 0; y--) {
        found = 0;
        for (i = -p->half_width; p->half_width >= i; i++)
            if (is_dirt((*g_get_pixel)(p->x + i, y))) {
                found = 1;
                draw_sky_pixel(p->x + i, y);
            }
    }
    found = 1;
    for (y = p->y + 1; y <= g_field_bottom && found != 0; y++) {
        found = 0;
        for (i = -p->half_width; p->half_width >= i; i++)
            if (!is_dirt((*g_get_pixel)(p->x + i, y))) {
                draw_dirt_pixel(p->x + i, y);
                found = 1;
            }
    }
    return;
}

/* place_tanks (33a1:0a43) */
void place_tanks()
{
    int i, a;
    Player *p;
    int b;
    int angle, facing;
    int width, x;
    int rank[10];

    switch (cfg_play_order) {
    case 0:                             /* random */
        for (i = 0; i < cfg_maxplayers; i++)
            g_player_order[i] = &g_players[i];
        for (i = random_below(2); i < 50; i++) {
            a = random_below(cfg_maxplayers);
            do
                b = random_below(cfg_maxplayers);
            while (a == b);
            swap_players(g_player_order[a], g_player_order[b]);
        }
        g_first_turn_slot = random_below(cfg_maxplayers);
        break;
    case 3:                             /* round robin */
        for (i = 0; i < cfg_maxplayers; i++)
            g_player_order[i] = &g_players[i];
        for (i = random_below(2); i < 50; i++) {
            a = random_below(cfg_maxplayers);
            do
                b = random_below(cfg_maxplayers);
            while (a == b);
            swap_players(g_player_order[a], g_player_order[b]);
        }
        if (g_last_first_player == -1)
            g_first_turn_slot = random_below(cfg_maxplayers);
        else {
            g_first_turn_slot = g_last_first_player + 1;
            if (g_first_turn_slot >= cfg_maxplayers)
                g_first_turn_slot = 0;
            for (i = 0; i < cfg_maxplayers; i++)
                if (g_player_order[i] == &g_players[g_first_turn_slot]) {
                    g_first_turn_slot = i;
                    break;
                }
        }
        g_last_first_player = g_player_order[g_first_turn_slot]->index;
        break;
    case 1:                             /* losers first */
        g_first_turn_slot = random_below(cfg_maxplayers);
        sort_players_by_rank(rank, 1);
        for (i = 0; i < cfg_maxplayers; i++)
            if (i + g_first_turn_slot < cfg_maxplayers)
                g_player_order[i + g_first_turn_slot] = &g_players[rank[cfg_maxplayers - i - 1]];
            else
                g_player_order[i + g_first_turn_slot - cfg_maxplayers] =
                    &g_players[rank[cfg_maxplayers - i - 1]];
        break;
    case 2:                             /* winners first */
        g_first_turn_slot = random_below(cfg_maxplayers);
        sort_players_by_rank(rank, 1);
        for (i = 0; i < cfg_maxplayers; i++)
            if (i + g_first_turn_slot < cfg_maxplayers)
                g_player_order[i + g_first_turn_slot] = &g_players[rank[i]];
            else
                g_player_order[i + g_first_turn_slot - cfg_maxplayers] = &g_players[rank[i]];
        break;
    }
    set_all_player_palettes();
    g_living_players = cfg_maxplayers;
    width = (g_field_right - g_field_left + 1) / g_living_players;
    x = width / 2 + g_field_left;
    for (i = 0; i < cfg_maxplayers; i++) {
        p = g_player_order[i];
        player_start_round(p);
        p->x = x;
        x += width;
        if (g_is_cavern != 0)
            place_tank_in_cavern(p);
        else
            drop_tank_on_land(p);
        angle = atan2(p->y - g_field_top, g_screen_right / 2 - p->x) * 57.29577951;
        if (angle > 90) {
            angle = 180 - angle;
            facing = -1;
        } else
            facing = 1;
        player_set_angle(p, facing, angle);
        update_barrel(p);
        redraw_tank(p);
        g_current_player = p;
        adjust_tank_contrast();
        g_current_player = 0;
    }
    return;
}

/* mass_kill_everyone (33a1:0e84) */
void mass_kill_everyone()
{
    int cursor;
    Player *p;

    cursor = 0;
    remove_all_projectiles();
    award_survivors();
    g_current_player = 0;
    while (next_living_player(&cursor, &p) != 0) {
        if (p->shield_energy > 0)
            draw_shield(p, 1);
        tank_fly_apart(p);
        mark_dirt_columns(p->x - 10, p->x + 10);
        p->alive = 0;
    }
    settle_dirt();
    g_living_players = 0;
    return;
}

/* auto_defense_setup (33a1:0f25) */
void auto_defense_setup()
{
    Player *p;
    int cursor;
    int j;

    cursor = 0;
    g_auto_defense_panel = 1;
    while (next_player(&cursor, &p) != 0)
        if (p->inventory[g_item_auto_defense] != 0 && p->computer_type == 0) {
            int has_shield;

            has_shield = 0;
            for (j = 1; j <= g_shield_kind_count; j++)
                if (p->inventory[g_shield_types[j].item] != 0)
                    has_shield = 1;
            if (has_shield != 0) {
                g_current_player = p;
                g_current_shield = g_current_player->shield;
                tank_control_panel();
            }
        }
    g_auto_defense_panel = 0;
    return;
}

/* startup_stub (33a1:0fe5) */
void startup_stub()
{
}

/* round_is_over (33a1:0ff5) */
int round_is_over()
{
    Player *p;
    int cursor;
    int team;

    cursor = 0;
    if (cfg_team_mode == 0 || cfg_team_mode == 3) {
        if (g_living_players <= 1)
            return 1;
        return 0;
    }
    team = -1;
    while (next_living_player(&cursor, &p) != 0)
        if (team == -1)
            team = p->team;
        else if (p->team != team)
            return 0;
    return 1;
}

/* prepare_weapon_settings (33a1:1061) */
void prepare_weapon_settings()
{
    int x1, x2, y2, y1;
    int i, radius;

    if (cfg_bomb_icon == 0)
        g_draw_shot_fn = draw_shot_small;
    else
        g_draw_shot_fn = draw_shot_big;
    setup_items();
    g_explosion_scale = 1.0;
    switch (g_screen_right) {
    case 319:
        switch (cfg_explosion_scale) {
        case 0:
            g_explosion_scale = 0.5;
            break;
        case 1:
            g_explosion_scale = 0.75;
            break;
        }
        break;
    default:
        switch (cfg_explosion_scale) {
        case 1:
            g_explosion_scale = 2.0;
            break;
        case 2:
            g_explosion_scale = 3.0;
            break;
        }
        break;
    }
    for (i = 0; i < g_weapon_count; i++)
        if (g_weapons[i].fire == roller_hit || g_weapons[i].fire == missile_hit
            || g_weapons[i].fire == riot_bomb_hit)
            g_weapons[i].scaled_radius = g_weapons[i].blast_radius * g_explosion_scale;
        else
            g_weapons[i].scaled_radius = g_weapons[i].blast_radius;
    radius = g_weapons[3].scaled_radius;
    if (radius != g_plasma_radius && cfg_lowmem == 0 && g_color_count >= 256) {
        offset_to_screen(100, 100, -radius, -radius, &x1, &y1);
        offset_to_screen(100, 100, radius, radius, &x2, &y2);
        g_blast_texture_width = x2 - x1 + 1;
        g_blast_texture_height = y2 - y1 + 1;
        delete[] g_blast_texture;
        g_blast_texture = make_plasma_texture(g_blast_texture_width, g_blast_texture_height, 40);
        g_plasma_radius = radius;
    } else if (cfg_lowmem != 0 && g_blast_texture != 0) {
        delete[] g_blast_texture;
        g_blast_texture = 0;
        g_plasma_radius = -1;
    }
    return;
}

/* system_menu_key_hook (33a1:1241): F1, Alt-S, Ctrl-C and Ctrl-Q open the
 * System Menu */
int system_menu_key_hook(int key, int shift)
{
    if (g_in_key_hook != 0)
        return key;
    g_in_key_hook = 1;
    if (key == 0x3b) {
        system_menu();
        key = 0x80;
    } else if (key == 0x1f && (shift & 8) && g_control_panel_active == 0) {
        system_menu();
        key = 0x80;
    } else if ((shift & 4) && (key == 0x2e || key == 0x10)) {
        system_menu();
        key = 0x80;
    }
    g_in_key_hook = 0;
    return key;
}
