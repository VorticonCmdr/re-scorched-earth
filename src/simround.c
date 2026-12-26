/* simround.c -- the Simultaneous play mode (Ghidra segment 4249).
 *
 *     BCC -c -ml -N -v simround.c
 *
 * Module (seg 4249) function list / boundaries:
 *   4249:000f play_round_simultaneous   (leading, this file; len 0x1df)
 *   4249:01ee simultaneous_poll_players
 *   4249:0255 flash_player_colour
 *   4249:02fe simultaneous_player_action
 *   4249:03d6 simultaneous_computer_step
 *   4249:05f2 draw_small_bar
 *   4249:0662 status_draw_power_bar
 *   4249:06b4 status_draw_shield_bar
 *   4249:070f status_draw_health_bar
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/SIMROUND.OBJ SIMROUND_TEXT 4249:000f 0x1df 0x0
 */

struct player {
    char _pad0[0x16];
    int  weapon;                    /* 0x16 */
    int  alive;                     /* 0x18 */
    int  color_index;               /* 0x1a */
    int  r;                         /* 0x1c */
    int  g;                         /* 0x1e */
    int  b;                         /* 0x20 */
    int  control;                   /* 0x22: 0 = human, >0 = computer type */
    char _pad24[0x2e - 0x24];
    int  shot_in_air;               /* 0x2e */
    char _pad30[0x32 - 0x30];
    int  aim_angle;                 /* 0x32 (clamped 0..0xb4) */
    int  aim_power;                 /* 0x34 */
    int  weapon_sel;                /* 0x36 */
    char _pad38[0x9e - 0x38];
    int  want_power;                /* 0x9e */
    int  slot;                      /* 0xa0 */
    long health;                    /* 0xa2 */
    long full_health;               /* 0xa6 */
    char _padAA[0xae - 0xaa];
    struct player far *target;      /* 0xae / 0xb0 */
    int far *inventory;             /* 0xb2 / 0xb4 */
    char _padB6[0xca - 0xb6];
};
extern struct player g_players[];   /* 0xd568 */

struct ai_type {
    char _p00[8];
    void (far *step)();                 /* +0x08 */
    void (far *after_shot)();
};
extern struct ai_type g_ai_types[];     /* 0x0272 */

extern char g_player_keys[][12];        /* 0xe2c8 */
extern int  g_simul_computers[];        /* 0xec8c */
extern int  g_held_keys[];              /* 0xeca2 */
extern struct player far *g_current_player;  /* 0x5182 */

extern int g_timer_ticks;               /* 0xee78 */
extern int cfg_maxplayers;              /* 0x50d4 */
extern int g_simul_computer_count;      /* 0xeca0 */
extern int g_mass_kill;                 /* 0xe1e2 */
extern int g_leave_game;                /* 0x50f6 */
extern int g_living_players;            /* 0xe340 */
extern int cfg_fast_computers;          /* 0x50ee */
extern int g_fast_mode;                 /* 0x50f0 */
extern int g_projectiles_active;        /* 0x1c78 */
extern int g_dirt_settling;        /* 0x50ec */
extern int cfg_sky;                     /* 0x5110 */
extern int g_current_weapon;            /* 0xe344 */
extern int g_simul_computer_turn;               /* 0x6218 */

extern void set_vga_color();              /* 456b:0005 (index, r, g, b) */
extern void player_turn_barrel();              /* 3a16:12e0 (cp, dir) */
extern void player_change_power();             /* 3a16:0abe (cp, delta) */
extern void fire_weapon();              /* 38b5:1102 */
extern void cycle_weapon();             /* 38b5:13c0 (dir) */
extern int  current_aim_angle();             /* 3912:0ad4 */
extern void select_weapon();            /* 38b5:145b (n) */
extern int  player_shield_percent();           /* 3a16:121f (p) */

extern void (far *g_fill_rect)();       /* 0xef14 (x1, y1, x2, y2, colour) */
extern int  g_color_black;              /* 0xef2c */
extern int  g_status_y;                    /* 0x518e */
extern int  g_status_power_x;              /* 0xe9d6 */
extern int  g_status_battery_x;             /* 0xe9ee */
extern int  g_status_max_power_x;             /* 0xe9ea */
extern int  cfg_status_bar;              /* 0x5142 */

/* masked external/forward calls (names do not affect the bytes) */
extern void kb_clear_key_owners();                   /* 21e6:0498 */
extern void kb_assign_key();                /* 21e6:04bb */
extern void kb_finish_key_owners();                    /* 21e6:04e8 */
extern int  kb_set_mode();                   /* 21e6:0039 */
extern void kb_set_player_keys();                    /* 21e6:0525 */
extern void draw_status_simultaneous();                /* 28b5:0734 */
extern void refresh_all_magnets();                       /* 1a4a:2a0e */
extern void update_projectiles();                        /* 1a4a:0b1f */
extern void mass_kill_everyone();                 /* 23a1:0e84 */
extern int  human_is_alive();                  /* 23a1:06aa */
extern int  round_is_over();                  /* 23a1:0ff5 */
extern void system_menu();                  /* 3891:01e8 */
extern void simultaneous_poll_players();        /* 01ee (forward) */
extern void simultaneous_player_action();       /* 02fe (forward) */
extern void simultaneous_computer_step();       /* 03d6 (forward) */

void play_round_simultaneous()
{
    int saved;
    int counter;
    int saved_ticks;
    register int i, j;

    saved_ticks = g_timer_ticks;
    kb_clear_key_owners();

    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].control == 0 && g_players[i].alive != 0) {
            for (j = 0; j < 6; j++)
                kb_assign_key(g_player_keys[i][j], i);
        }
    }

    kb_finish_key_owners(10);
    saved = kb_set_mode(2);
    memset((void far *)g_held_keys, 0, 0x16);
    kb_set_player_keys((char far *)g_held_keys);
    g_mass_kill = 0;
    draw_status_simultaneous();

    g_simul_computer_count = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].control > 0) {
            g_simul_computers[g_simul_computer_count++] = i;
            g_current_player = &g_players[i];
            g_ai_types[g_players[i].control - 1].step(g_current_player);
        }
    }

    counter = 0;
    refresh_all_magnets();

    while (round_is_over() == 0) {
        if (g_mass_kill != 0 || g_leave_game != 0) {
            if (g_mass_kill != 0)
                mass_kill_everyone();
            return;
        }
        if (g_held_keys[10] == 0x3b) {
            system_menu();
            memset((void far *)g_held_keys, 0, 0x16);
            continue;
        }
        if (saved_ticks + 0x14 <= g_timer_ticks) {
            saved_ticks = g_timer_ticks;
            simultaneous_poll_players();
        }
        update_projectiles();
        if (g_simul_computer_count > 0 && g_living_players > 1) {
            if (cfg_fast_computers != 0 && human_is_alive() == 0)
                g_fast_mode = 1;
            else
                g_fast_mode = 0;
            if (g_fast_mode != 0 || 40 / g_simul_computer_count < ++counter) {
                counter = 0;
                g_dirt_settling = 0;
                simultaneous_computer_step();
            }
        }
    }

    while (g_projectiles_active > 0)
        update_projectiles();
    kb_set_player_keys((char far *)0);
    return kb_set_mode(saved);
}

/* simultaneous_poll_players (4249:01ee): run the action bound to the key each
 * living human currently holds down. */
void simultaneous_poll_players()
{
    register int i, j;

    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_held_keys[i] != 0 && g_players[i].alive != 0) {
            for (j = 0; j < 6; j++) {
                if (g_player_keys[i][j] == g_held_keys[i]) {
                    g_dirt_settling = 0;
                    simultaneous_player_action(i, j);
                }
            }
        }
    }
    return;
}

/* flash_player_colour (4249:0255): briefly flash a player's palette colour
 * (0 black, 1 white, else the inverted colour) then restore it. */
void flash_player_colour(i, mode)
int i;
int mode;
{
    if (cfg_sky == 6)
        return;
    switch (mode) {
    case 0:
        set_vga_color(g_players[i].color_index, 0, 0, 0);
        break;
    case 1:
        set_vga_color(g_players[i].color_index, 0x3f, 0x3f, 0x3f);
        break;
    default:
        set_vga_color(g_players[i].color_index,
                    0x3f - g_players[i].r,
                    0x3f - g_players[i].g,
                    0x3f - g_players[i].b);
    }
    set_vga_color(g_players[i].color_index,
                g_players[i].r, g_players[i].g, g_players[i].b);
}

/* simultaneous_player_action (4249:02fe): run one action for a player's key:
 * 0/1 turn the barrel, 2/3 power +2/-2, 4 fire (if no shot is airborne),
 * 5 next weapon. */
void simultaneous_player_action(player, key)
int player;
int key;
{
    int n;
    int m;

    g_current_player = &g_players[player];
    g_current_weapon = g_current_player->weapon;
    switch (key) {
    case 0:
        player_turn_barrel(g_current_player, 1);
        break;
    case 1:
        player_turn_barrel(g_current_player, -1);
        break;
    case 2:
        player_change_power(g_current_player, 2);
        flash_player_colour(player, 1);
        break;
    case 3:
        player_change_power(g_current_player, -2);
        flash_player_colour(player, 0);
        break;
    case 4:
        n = player;
        g_held_keys[n] = 0;
        if (g_current_player->shot_in_air == 0)
            fire_weapon();
        break;
    case 5:
        m = player;
        g_held_keys[m] = 0;
        cycle_weapon(1);
        flash_player_colour(player, 2);
        break;
    }
    return;
}

/* simultaneous_computer_step (4249:03d6): advance one living computer player's
 * aim/power toward its chosen target, then fire when lined up.
 * (The power-adjust step has a historical bug: it moves by a fixed +/-15 in a
 * direction keyed off a -15 threshold, so power can step away from the goal.) */
void simultaneous_computer_step()
{
    if (g_simul_computer_count == 0)
        return;

    do {
        g_simul_computer_turn++;
        if (g_simul_computer_turn >= g_simul_computer_count)
            g_simul_computer_turn = 0;
        if (g_players[g_simul_computers[g_simul_computer_turn]].alive == 0) {
            g_simul_computer_count--;
            g_simul_computers[g_simul_computer_turn] =
                g_simul_computers[g_simul_computer_count];
        }
    } while (g_players[g_simul_computers[g_simul_computer_turn]].alive == 0);

    g_current_player = &g_players[g_simul_computers[g_simul_computer_turn]];
    g_current_weapon = g_current_player->weapon;
    if (g_current_player->shot_in_air != 0)
        return;

    if (g_current_player->target == 0 ||
        g_current_player->target->alive == 0) {
        g_ai_types[g_current_player->control - 1].step(g_current_player);
        if (g_current_player->aim_angle < 0)
            g_current_player->aim_angle = 0;
        if (g_current_player->aim_power < 0)
            g_current_player->aim_power = 0;
        if (g_current_player->aim_angle > 0xb4)
            g_current_player->aim_angle = 0xb4;
        if (g_current_player->inventory[g_current_player->weapon_sel] == 0)
            g_current_player->weapon_sel = 0;
    }

    if (g_current_player->want_power != g_current_player->aim_power) {
        register int want, diff;

        want = g_current_player->want_power;
        diff = want - g_current_player->aim_power;
        if (diff < -15)
            diff = -15;
        else
            diff = 15;
        player_change_power(g_current_player, diff);
        if (diff > 0)
            flash_player_colour(g_current_player->slot, 1);
        else
            flash_player_colour(g_current_player->slot, 0);
        if (g_current_player->want_power == want)
            g_current_player->aim_power = want;
        return;
    }

    while (current_aim_angle() != g_current_player->aim_angle) {
        if (current_aim_angle() > g_current_player->aim_angle)
            player_turn_barrel(g_current_player, -1);
        else
            player_turn_barrel(g_current_player, 1);
        return;
    }

    select_weapon(g_current_player->weapon_sel);
    flash_player_colour(g_current_player->slot, 2);
    return fire_weapon();
}

/* draw_small_bar (4249:05f2): a 6-wide bar 0..10 pixels tall; the empty part is
 * filled with the background colour and the used part with `color`. */
void draw_small_bar(x, y, value, color)
int x;
int y;
int value;
int color;
{
    if (value > 10)
        value = 10;
    else if (value < 0)
        value = 0;
    if (value != 10)
        (*g_fill_rect)(x, y, x + 5, y + 9 - value, g_color_black);
    if (value > 0)
        (*g_fill_rect)(x, y + 10 - value, x + 5, y + 9, color);
    return;
}

/* status_draw_power_bar (4249:0662): simultaneous mode -- power / 100 as a bar. */
void status_draw_power_bar(p)
struct player far *p;
{
    int v;

    v = p->want_power;
    if (v <= 0)
        v = 0;
    else
        v /= 100;
    return draw_small_bar(p->slot * 6 + g_status_power_x, g_status_y + 1, v, p->color_index);
}

/* status_draw_shield_bar (4249:06b4): shield percent / 10. */
void status_draw_shield_bar(p)
struct player far *p;
{
    int v;

    if (cfg_status_bar == 0)
        return;
    v = player_shield_percent(p) / 10;
    return draw_small_bar(p->slot * 6 + g_status_battery_x, g_status_y + 13, v, p->color_index);
}

/* status_draw_health_bar (4249:070f): health * 10 / full health. */
void status_draw_health_bar(p)
struct player far *p;
{
    int v;

    if (cfg_status_bar == 0)
        return;
    if (p->health <= 0)
        v = 0;
    else
        v = p->health * 10 / p->full_health;
    return draw_small_bar(p->slot * 6 + g_status_max_power_x, g_status_y + 13, v, p->color_index);
}
