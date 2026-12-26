/* syncround.c -- the Synchronous play mode (Ghidra segment 4855).
 *
 *     BCC -c -ml -N -v syncround.c
 *
 * Synchronous mode: all players aim in turn, then all shots fly together.
 * Also the "tank outline" overlay (a white border round a tank), drawn and
 * erased per pixel through a neighbour-walking driver.
 *
 */

struct player {
    char _pad0[0x16];
    int  weapon;                        /* 0x16 */
    int  alive;                         /* 0x18 */
    char _pad1a[0x22 - 0x1a];
    int  control;                       /* 0x22: 0 = human, >0 = computer type */
    char _pad24[0xca - 0x24];
};
extern struct player far *g_player_order[];    /* array of player far*, stride 4 */

struct ai_type {
    char _p00[8];
    void (far *step)();                 /* +0x08 */
    void (far *after_fire)();           /* +0x0c */
};
extern struct ai_type g_ai_types[];     /* 0x0272 */

extern struct player far *g_current_player;  /* 0x5182 */
extern int g_current_weapon;            /* 0xe344 */
extern int cfg_maxplayers;              /* 0x50d4 */
extern int g_turn_active;               /* 0x50d6 */
extern int g_dirt_settling;        /* 0x50ec */
extern int cfg_fast_computers;          /* 0x50ee */
extern int g_fast_mode;                 /* 0x50f0 */
extern int g_leave_game;                /* 0x50f6 */
extern int g_mass_kill;                 /* 0xe1e2 */
extern int g_projectiles_active;        /* 0x1c78 */
extern int g_screen_right;              /* 0xef3e */
extern int g_status_y;                  /* 0x518e */
extern int g_color_panel;               /* 0xef28 */
extern void (far *g_fill_rect)();       /* 0xef14 (x1, y1, x2, y2, colour) */

extern int  kb_poll_scan();                  /* 31e6:0220 */
extern int  human_is_alive();          /* 33a1:06aa */
extern void mass_kill_everyone();         /* 33a1:0e84 */
extern int  round_is_over();               /* 33a1:0ff5 */
extern void draw_player_status();         /* 38b5:0c62 (tank) */
extern void computer_turn();             /* 21b5:0003 */
extern int  pointer_get();          /* 54e7:0533 (a, b, c, d) */
extern void human_turn();                /* 38b5:0000 */
extern void apply_guidance();               /* 38b5:0fe1 */
extern void fire_weapon();              /* 38b5:1102 */
extern void refresh_all_magnets();               /* 2a4a:2a0e */
extern void update_projectiles();                /* 2a4a:0b1f */
extern int  next_living_player();               /* 3a16:1648 (&idx, &tank) */
extern void draw_wind();            /* 323a:017d */
extern void hostile_sky_event();             /* 42c2:1789 (flag) */
extern int  g_field_top;                /* 0xef40 */
extern void tank_outline();             /* 4855:0373 (defined below) */

/* play_round_synchronous (4855:000e): PLAY_MODE Synchronous -- all players aim
 * in turn, then all shots fly together. */
void play_round_synchronous(start)
int start;
{
    struct player far *cur;
    int idx;
    int j;
    int i;

    idx = 0;
    g_mass_kill = 0;
    while (round_is_over() == 0) {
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

        /* aiming phase: each player aims in turn */
        i = start;
        g_turn_active = 1;
        for (j = 0; j < cfg_maxplayers; j++) {
            cur = g_player_order[i];
            if (cur->alive != 0) {
                draw_player_status(cur);
                if (cur->control > 0) {
                    computer_turn();
                } else {
                    while (kb_poll_scan() != 0x80)
                        ;
                    while (pointer_get(0, 0, 0, 0) != 0)
                        ;
                    human_turn();
                    apply_guidance();
                }
                if (cur->alive != 0)
                    tank_outline(cur, 0);
            }
            if (g_mass_kill != 0) {
                int k;
                for (k = 0; k <= j; k++)
                    tank_outline(g_player_order[k], 1);
                mass_kill_everyone();
                g_turn_active = 0;
                return;
            }
            if (g_leave_game != 0) {
                g_turn_active = 0;
                return;
            }
            if (++i == cfg_maxplayers)
                i = 0;
        }

        /* firing phase */
        g_turn_active = 0;
        g_dirt_settling = 0;
        g_current_player = 0;
        (*g_fill_rect)(5, g_status_y, g_screen_right - 5, g_field_top - 8,
                       g_color_panel);
        refresh_all_magnets();
        idx = 0;
        while (next_living_player(&idx, &cur) != 0)
            tank_outline(cur, 1);
        i = start;
        for (j = 0; j < cfg_maxplayers; j++) {
            cur = g_player_order[i];
            if (cur->alive != 0) {
                g_current_player = cur;
                g_current_weapon = g_current_player->weapon;
                fire_weapon();
            }
            if (++i == cfg_maxplayers)
                i = 0;
        }
        while (g_projectiles_active > 0)
            update_projectiles();
        idx = 0;
        while (next_living_player(&idx, &cur) != 0) {
            if (cur->control > 0) {
                g_current_player = cur;
                if (g_ai_types[g_current_player->control - 1].after_fire != 0)
                    g_ai_types[g_current_player->control - 1].after_fire
                        (g_current_player);
                g_ai_types[g_current_player->control - 1].step(g_current_player);
            }
        }
        draw_wind();
        hostile_sky_event(1);
        if (++start >= cfg_maxplayers)
            start = 0;
    }
    g_current_player = 0;
    return;
}

extern int g_field_left;                /* 0xef42 */
extern int g_field_right;               /* 0xef3c */
extern int g_field_top;                 /* 0xef40 */
extern int g_field_bottom;              /* 0xef38 */
extern unsigned (far *g_get_pixel)();   /* 0xeef8 (x, y) -> colour */
extern void (far *g_put_pixel)();       /* 0xeef4 (x, y, colour) */
extern int cfg_sky;                     /* 0x5110 */

extern void draw_sky_pixel();           /* 42c2:1519 (x, y) */
extern void set_vga_color();              /* 456b:0005 (index, r, g, b) */
extern void walk_tank_outline();        /* 49d4:0636 (tank, fn) */

/* tank_outline_draw_pixel (4855:02dd): outline callback -- paint colour 0xff on
 * a field pixel that is currently sky. */
void tank_outline_draw_pixel(x, y)
int x;
int y;
{
    if (g_field_left <= x && x <= g_field_right &&
        g_field_top <= y && y <= g_field_bottom &&
        (*g_get_pixel)(x, y) > 0x69)
        (*g_put_pixel)(x, y, 0xff);
}

/* tank_outline_erase_pixel (4855:0329): outline callback -- restore the sky
 * where the outline colour 0xff was painted. */
void tank_outline_erase_pixel(x, y)
int x;
int y;
{
    if (g_field_left <= x && x <= g_field_right &&
        g_field_top <= y && y <= g_field_bottom &&
        (*g_get_pixel)(x, y) == 0xff)
        draw_sky_pixel(x, y);
}

/* tank_outline (4855:0373): white outline of a tank; mode 0 draws it, otherwise
 * removes it; never with the black sky. */
void tank_outline(tank, mode)
struct player far *tank;
int mode;
{
    if (cfg_sky == 6)
        return;
    if (mode == 0) {
        set_vga_color(0xff, 0x3f, 0x3f, 0x3f);
        walk_tank_outline(tank, tank_outline_draw_pixel);
    } else {
        walk_tank_outline(tank, tank_outline_erase_pixel);
    }
    return;
}
