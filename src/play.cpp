/* play.cpp -- the turn of a human player: keyboard and mouse, the status
 * lines, and firing (Ghidra segment 38b5). "play.cpp" is the original name.
 *
 *     BCC -c -ml -N -v -vi play.cpp
 */
#include <dos.h>
#include <stdio.h>
#include <string.h>
#include "player.h"

struct Weapon {                         /* 0x34 bytes */
    char *name;
    char _p04[0x30];
};

struct ClickArea {
    int  x1, y1, x2, y2;
    int  left_key, right_key;           /* scan codes */
};

extern Weapon g_weapons[];              /* 0x11f6 */
extern int  g_shot_has_trigger;         /* 0x1c76 */
extern char *g_msg_power;               /* 0x220c */
extern char *g_msg_angle;               /* 0x2210 */
extern char *g_msg_max;                 /* 0x2364 */
extern char *g_msg_shields;              /* 0x2368 */
extern int  cfg_bios_keyboard;          /* 0x502e */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_leave_game;               /* 0x50f6 */
extern int  cfg_talking_tanks;          /* 0x5118 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  g_second_text_row;              /* 0x5144 */
extern int  cfg_suspend_dirt_inv;       /* 0x5158 */
extern Player *g_current_player;        /* 0x5182 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  g_status_y;                 /* 0x518e */
extern Shield g_shield_types[];         /* 0x616c */
extern int  g_shield_kind_count;        /* 0x61e4 */
extern int  g_key_modifiers;            /* 0xd0b2 */
extern int  g_item_no_guidance;         /* 0xd548 */
extern int  g_item_heat_guidance;       /* 0xd54a */
extern int  g_item_bal_guidance;        /* 0xd54c */
extern int  g_item_lazy_boy;            /* 0xd552 */
extern int  g_item_parachute;           /* 0xd554 */
extern int  g_item_contact_trigger;     /* 0xd566 */
extern char g_text_buffer[];            /* 0xe05e */
extern Shield *g_current_shield;        /* 0xe1de */
extern int  g_mass_kill;                /* 0xe1e2 */
extern int  g_living_players;           /* 0xe340 */
extern int  g_current_weapon;           /* 0xe344 */
extern int  g_guidance_in_use;          /* 0xe4ee */
extern int  g_weapon_count;             /* 0xe4f0 */
extern Player *g_player_order[];        /* 0xe4f6 */
extern long g_timer_ticks;              /* 0xee78 */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  cfg_sound;                  /* 0xef46 */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

extern void assert_failed_msg(char *file, long line, char *msg);        /* 0x1d0b:0108 */
extern void choose_target_dialog();                             /* 0x0a69:0002 */
extern void say_attack_comment(Player *p);                      /* 0x1144:0361 */
extern void mark_dirt_radius(int x, int r);                     /* 0x162c:0078 */
extern void settle_dirt();                                      /* 0x162c:0238 */
extern void tank_control_panel();                               /* 0x17a8:0930 */
extern void toggle_contact_trigger(int in_bar);                 /* 0x17a8:0e45 */
extern void toggle_parachute(int in_bar);                       /* 0x17a8:11d5 */
extern void use_battery(int in_bar);                            /* 0x17a8:13dd */
extern void fire_shot(int x, int y, int power, int angle);      /* 0x1a4a:02f2 */
extern int  solve_power(Player *p, int x, int y, int wind);     /* 0x1e50:05e9 */
extern void draw_item_icon(int x, int y, int item, int color);  /* 0x1f71:00c7 */
extern void identify_tank(int x, int y);                        /* 0x1fa0:041d */
extern int  kb_poll_scan();                                     /* 0x21e6:0220 */
extern void draw_wind();                                        /* 0x223a:017d */
extern void tank_move_panel();                                  /* 0x2667:0004 */
extern int  tank_can_move(Player *p);                           /* 0x2a16:06be */
extern int  player_fuel(Player *p);                             /* 0x2a16:06e9 */
extern void player_change_power(Player *p, int d);              /* 0x2a16:0abe */
extern void player_update_max_power(Player *p);                 /* 0x2a16:0b03 */
extern void player_draw_max_power(Player *p);                   /* 0x2a16:0d78 */
extern void player_turn_barrel(Player *p, int d);               /* 0x2a16:12e0 */
extern void player_set_angle(Player *p, int facing, int angle); /* 0x2a16:135d */
extern void player_set_guidance(Player *p, int item);           /* 0x2a16:14e9 */
extern int  player_use_guidance(Player *p);                     /* 0x2a16:1530 */
extern int  next_player(int *cursor, Player **p);               /* 0x2a16:1606 */
extern void adjust_tank_contrast();                             /* 0x2a16:1ad8 */
extern void retreat_dialog();                                   /* 0x2ef5:0031 */
extern void shield_activate(Player *p, Shield *s, void *w);     /* 0x3191:0455 */
extern void status_draw_power_bar(Player *p);                   /* 0x3249:0662 */
extern void status_draw_shield_bar(Player *p);                  /* 0x3249:06b4 */
extern void status_draw_health_bar(Player *p);                  /* 0x3249:070f */
extern void status_draw_shield(Player *p);                      /* 0x3713:0000 */
extern void status_draw_guidance(Player *p);                    /* 0x3713:0164 */
extern void status_draw_trigger(Player *p);                     /* 0x3713:0229 */
extern void status_draw_fuel(Player *p, int erase);             /* 0x3713:0265 */
extern void status_draw_parachute(Player *p);                   /* 0x3713:032e */
extern void status_draw_battery(Player *p);                     /* 0x3713:036b */
extern void inventory_panel(Player *p, int sell);               /* 0x3755:0395 */
extern void show_update(int in_shop);                           /* 0x3c2f:0230 */
extern void show_no_kibitzing();                                /* 0x3c2f:0390 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void pointer_reset_show();                               /* 0x44e7:0133 */
extern void pointer_show();                                     /* 0x44e7:0147 */
extern void pointer_hide();                                     /* 0x44e7:01c5 */
extern void pointer_update();                                   /* 0x44e7:0213 */
extern int  pointer_get(int *x, int *y);                        /* 0x44e7:0533 */
extern void set_vga_color(int n, int red, int green, int blue); /* 0x456b:0005 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void draw_text(int x, int y, char *fmt, ...);            /* 0x4589:0684 */
extern int  text_width(const char *s);                          /* 0x4589:0b87 */
extern "C" int fg_getmaxx();                                    /* 0x480a:0004 */
extern "C" int fg_getmaxy();                                    /* 0x480a:0009 */
extern "C" int fg_makepcx(int x1, int x2, int y1, int y2, char *file);  /* 0x4847:0002 */

void fire_weapon();
void cycle_weapon(int step);
void select_weapon(int item);
void cycle_shield();
void cycle_guidance();

/* The places of the status lines that work like buttons. The positions are
 * filled in by layout_status_bar. */
ClickArea g_status_areas[11] = {        /* 0x56ae */
    { 0, 0, 0, 0, 0x50, 0x48 },         /* power: down, up */
    { 0, 0, 0, 0, 0x4b, 0x4d },         /* angle: left, right */
    { 0, 0, 0, 0, 0x14, 0x17 },         /* name: control panel, inventory */
    { 0, 0, 0, 0, 0x0f, 0x0f },         /* weapon */
    { 0, 0, 0, 0, 0x30, 0x30 },         /* batteries */
    { 0, 0, 0, 0, 0x19, 0x19 },         /* parachutes */
    { 0, 0, 0, 0, 0x1f, 0x1f },         /* shields */
    { 0, 0, 0, 0, 0x12, 0x12 },         /* energize shield */
    { 0, 0, 0, 0, 0x22, 0x22 },         /* guidance */
    { 0, 0, 0, 0, 0x21, 0x21 },         /* fuel */
    { 0, 0, 0, 0, 0x0c, 0x0c }          /* contact trigger */
};

int  g_status_x[10];                    /* 0xe9d4: columns of the first line */
int  g_status2_x[20];                   /* 0xe9e8: columns of the second line */
int  g_status_click_areas;              /* 0xea10 */

/* human_turn (38b5:0000) */
void human_turn()
{
    int key, n, shift, x, y, buttons, time;
    int i;

    adjust_tank_contrast();
    shift = 0;
    if (g_current_player->inventory[g_current_player->weapon] <= 0) {
        assert_failed_msg("play.cpp", 75L, "Current weapon <= 0 in TankPlays");
        select_weapon(0);
    }
    pointer_reset_show();
    time = 0;
    for (;;) {
        pointer_show();
        pointer_update();
        if (shift == 2) {
            while (kb_poll_scan() != 0x80)
                ;
            while (pointer_get(0, 0) != 0)
                ;
        }
        do {
            if (g_leave_game != 0 || g_mass_kill != 0) {
                pointer_hide();
                return;
            }
            pointer_update();
            key = kb_poll_scan();
            if (key == 0x80)
                key = 0;
            else if (shift == 0 && (int)g_timer_ticks >= time && (int)g_timer_ticks - time < 15)
                key = 0;
            else if (shift == 1 && (int)g_timer_ticks >= time && (int)g_timer_ticks - time < 30)
                key = 0;
            else
                time = g_timer_ticks;
            if (key == 0 && (buttons = pointer_get(&x, &y)) != 0) {
                if ((buttons & 3) == 3)
                    key = 0x39;
                for (i = 0; key == 0 && i < g_status_click_areas; i++)
                    if (g_status_areas[i].x1 <= x && g_status_areas[i].x2 >= x
                        && g_status_areas[i].y1 <= y && g_status_areas[i].y2 >= y)
                        key = buttons & 1 ? g_status_areas[i].left_key
                                          : g_status_areas[i].right_key;
                if (key == 0x0f && (buttons & 1) == 1)
                    g_key_modifiers = 1;
                if (key == 0)
                    identify_tank(x, y);
                if (shift == 0 && (int)g_timer_ticks >= time && (int)g_timer_ticks - time < 15)
                    key = 0;
                else if (shift == 1 && (int)g_timer_ticks >= time
                         && (int)g_timer_ticks - time < 30)
                    key = 0;
            }
        } while (key == 0);
        if (g_key_modifiers & 3)
            shift = 1;
        else if (g_key_modifiers & 8)
            shift = 2;
        else
            shift = 0;
        pointer_hide();
        switch (key) {
        case 0x02: case 0x03: case 0x04: case 0x05: case 0x06:      /* 1 to 0 */
        case 0x07: case 0x08: case 0x09: case 0x0a: case 0x0b:
            n = key - 1;
            for (i = 0; i < cfg_maxplayers; i++)
                if (g_player_order[i]->alive != 0 && --n <= 0) {
                    identify_tank(g_player_order[i]->x, g_player_order[i]->y);
                    i = cfg_maxplayers;
                }
            break;
        case 0x25:                      /* K */
            show_no_kibitzing();
            break;
        case 0x16:                      /* U */
            show_update(0);
            break;
        case 0x13:                      /* R */
            retreat_dialog();
            if (g_current_player->alive == 0)
                return;
            break;
        case 0x14:                      /* T */
            tank_control_panel();
            break;
        case 0x17:                      /* I */
            inventory_panel(g_current_player, 0);
            break;
        case 0x30:                      /* B */
            if (cfg_status_bar != 0) {
                use_battery(1);
                if (cfg_bios_keyboard == 0)
                    while (kb_poll_scan() != 0x80)
                        ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 0x19:                      /* P */
            if (cfg_status_bar != 0) {
                toggle_parachute(1);
                if (cfg_bios_keyboard == 0)
                    while (kb_poll_scan() != 0x80)
                        ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 0x0c:                      /* - */
            if (cfg_status_bar != 0) {
                toggle_contact_trigger(1);
                if (cfg_bios_keyboard == 0)
                    while (kb_poll_scan() != 0x80)
                        ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 0x33:                      /* , */
            if (g_current_player->facing == 1)
                player_set_angle(g_current_player, -1, g_current_player->angle);
            break;
        case 0x34:                      /* . */
            if (g_current_player->facing == -1)
                player_set_angle(g_current_player, 1, g_current_player->angle);
            break;
        case 0x1f:                      /* S */
            if (cfg_status_bar != 0) {
                cycle_shield();
                if (cfg_bios_keyboard == 0)
                    while (kb_poll_scan() != 0x80)
                        ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 0x12:                      /* E */
            if (cfg_status_bar != 0) {
                shield_activate(g_current_player, g_current_shield, 0);
                if (cfg_bios_keyboard == 0)
                    while (kb_poll_scan() != 0x80)
                        ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 0x22:                      /* G */
            if (cfg_status_bar != 0) {
                cycle_guidance();
                if (cfg_bios_keyboard == 0)
                    while (kb_poll_scan() != 0x80)
                        ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 0x21:                      /* F */
            if (tank_can_move(g_current_player) == 0 || player_fuel(g_current_player) == 0)
                beep(200, 40);
            else
                tank_move_panel();
            if (cfg_bios_keyboard == 0)
                while (kb_poll_scan() != 0x80)
                    ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        case 0x0f:                      /* Tab */
            if (g_key_modifiers & 3)
                cycle_weapon(-1);
            else
                cycle_weapon(1);
            if (cfg_bios_keyboard == 0)
                while (kb_poll_scan() != 0x80)
                    ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        case 0x48:                      /* up */
            player_change_power(g_current_player, 1);
            break;
        case 0x50:                      /* down */
            player_change_power(g_current_player, -1);
            break;
        case 0x49:                      /* page up */
            player_change_power(g_current_player, 15);
            break;
        case 0x51:                      /* page down */
            player_change_power(g_current_player, -15);
            break;
        case 0x4b:                      /* left */
            player_turn_barrel(g_current_player, 1);
            break;
        case 0x4d:                      /* right */
            player_turn_barrel(g_current_player, -1);
            break;
        case 0x1c:                      /* Enter */
        case 0x39:                      /* space */
            if (cfg_play_mode == 0)
                fire_weapon();
            return;
        case 0x44:                      /* F10 */
            fg_makepcx(0, fg_getmaxx(), 0, fg_getmaxy(), "scorch.pcx");
            break;
        default:
            break;
        }
        if (g_current_player->alive == 0 || g_living_players < 2)
            return;
        player_update_max_power(g_current_player);
    }
}

/* layout_status_simultaneous (38b5:067b) */
void layout_status_simultaneous()
{
    int n, m;

    g_status_x[0] = 5;
    n = text_width(g_msg_power) + 8;
    m = text_width(g_msg_max) + text_width(":");
    if (m > n)
        n = m;
    g_status_x[1] = g_status_x[0] + n;
    n = 62;
    g_status_x[2] = g_status_x[1] + n + 10;
    g_status_x[3] = g_status_x[2];
    g_status2_x[0] = g_status_x[0];
    g_status2_x[1] = g_status_x[1];
    n = 62;
    g_status2_x[2] = g_status2_x[1] + n + 10;
    n = text_width(g_msg_shields) + text_width(": ");
    g_status2_x[3] = g_status2_x[2] + n;
    return;
}

/* draw_status_simultaneous (38b5:0734) */
void draw_status_simultaneous()
{
    Player *p;
    int i;

    i = 0;
    (*g_fill_rect)(5, g_status_y, g_screen_right - 5, g_field_top - 7, g_color_panel);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, "%s:", g_msg_power);
    draw_text(g_status_x[0], g_status_y, g_text_buffer);
    draw_sunken_frame(g_status_x[1] - 1, g_status_y, cfg_maxplayers * 6 + g_status_x[1], g_status_y + 11);
    (*g_fill_rect)(g_status_x[1], g_status_y + 1, cfg_maxplayers * 6 + g_status_x[1] - 1, g_status_y + 10,
                   g_color_black);
    if (cfg_status_bar != 0) {
        set_draw_color(g_color_text);
        sprintf(g_text_buffer, "%s:", g_msg_max);
        draw_text(g_status2_x[0], g_status_y + 12, g_text_buffer);
        draw_sunken_frame(g_status2_x[1] - 1, g_status_y + 12, cfg_maxplayers * 6 + g_status2_x[1],
                          g_status_y + 23);
        (*g_fill_rect)(g_status2_x[1], g_status_y + 13, cfg_maxplayers * 6 + g_status2_x[1] - 1, g_status_y + 22,
                       g_color_black);
        sprintf(g_text_buffer, "%s:", g_msg_shields);
        draw_text(g_status2_x[2], g_status_y + 12, g_text_buffer);
        draw_sunken_frame(g_status2_x[3] - 1, g_status_y + 12, cfg_maxplayers * 6 + g_status2_x[3],
                          g_status_y + 23);
        (*g_fill_rect)(g_status2_x[3], g_status_y + 13, cfg_maxplayers * 6 + g_status2_x[3] - 1, g_status_y + 22,
                       g_color_black);
    }
    while (next_player(&i, &p) != 0) {
        status_draw_power_bar(p);
        draw_item_icon(p->index * 11 + g_status_x[3], g_status_y, p->weapon, p->color);
        if (cfg_status_bar != 0) {
            status_draw_shield_bar(p);
            status_draw_health_bar(p);
        }
    }
    return;
}

/* layout_status_bar (38b5:096e) */
void layout_status_bar()
{
    int n, i;

    if (cfg_status_bar == 0)
        g_status_click_areas = 4;
    else
        g_status_click_areas = 11;
    g_status_x[0] = 5;
    n = text_width(g_msg_power) + 8;
    g_status_x[1] = g_status_x[0] + n;
    n = text_width("8888 ");
    g_status_x[2] = g_status_x[1] + n;
    n = text_width(g_msg_angle) + 8;
    g_status_x[3] = g_status_x[2] + n;
    n = text_width("99  ");
    g_status_x[4] = g_status_x[3] + n;
    n = text_width("MMMMMMMMMMMMMMM");
    g_status_x[5] = g_status_x[4] + n + 2;
    g_status_x[6] = g_status_x[5] + 15;
    g_status2_x[0] = g_status_x[0];
    n = text_width(g_msg_max) + text_width(":");
    g_status2_x[1] = g_status2_x[0] + n;
    if (g_status2_x[1] < g_status_x[1])
        g_status2_x[1] = g_status_x[1];
    n = text_width("8888 ");
    g_status2_x[2] = g_status2_x[1] + n;
    n = text_width("99 ");
    g_status2_x[3] = g_status2_x[2] + n;
    g_status2_x[4] = g_status2_x[3] + 25;
    n = text_width("99 ");
    g_status2_x[5] = g_status2_x[4] + n;
    g_status2_x[6] = g_status2_x[5] + 25;
    g_status2_x[7] = g_status2_x[6] + n;
    g_status2_x[8] = g_status2_x[7] + 20;
    n = text_width("100% ");
    g_status2_x[9] = g_status2_x[8] + n;
    n = text_width("99 ");
    g_status2_x[10] = g_status2_x[9] + n;
    g_status2_x[11] = g_status2_x[10] + 20;
    g_status2_x[12] = g_status2_x[11] + n;
    if (g_screen_right > 320) {
        g_status2_x[13] = g_status2_x[12] + 20;
        n = text_width("999 ");
        g_status2_x[14] = g_status2_x[13] + 20;
    } else
        g_status2_x[13] = 0;
    for (i = 0; i < 4; i++) {
        g_status_areas[i].y1 = g_status_y;
        g_status_areas[i].y2 = g_status_y + 11;
    }
    g_status_areas[0].x1 = g_status_x[0];
    g_status_areas[0].x2 = g_status_x[2] - 2;
    g_status_areas[1].x1 = g_status_x[2];
    g_status_areas[1].x2 = g_status_x[4] - 2;
    g_status_areas[2].x1 = g_status_x[4];
    g_status_areas[2].x2 = g_status_x[5] - 2;
    g_status_areas[3].x1 = g_status_x[5];
    g_status_areas[3].x2 = g_field_right;
    for (; i < 11; i++) {
        g_status_areas[i].y1 = g_status_y + 12;
        g_status_areas[i].y2 = g_status_y + 23;
    }
    g_status_areas[4].x1 = g_status2_x[2];
    g_status_areas[4].x2 = g_status2_x[4] - 5;
    g_status_areas[4].left_key = g_status_areas[4].right_key = 0x30;
    g_status_areas[5].x1 = g_status2_x[4];
    g_status_areas[5].x2 = g_status2_x[6] - 5;
    g_status_areas[5].left_key = g_status_areas[5].right_key = 0x19;
    g_status_areas[6].x1 = g_status2_x[6];
    g_status_areas[6].x2 = g_status2_x[8] - 1;
    g_status_areas[6].left_key = g_status_areas[6].right_key = 0x1f;
    g_status_areas[7].x1 = g_status2_x[8];
    g_status_areas[7].x2 = g_status2_x[9] - 5;
    g_status_areas[7].left_key = g_status_areas[7].right_key = 0x12;
    g_status_areas[8].x1 = g_status2_x[9];
    g_status_areas[8].x2 = g_status2_x[11] - 5;
    g_status_areas[8].left_key = g_status_areas[8].right_key = 0x22;
    g_status_areas[9].x1 = g_status2_x[13];
    g_status_areas[9].x2 = g_status2_x[14] + 20;
    g_status_areas[9].left_key = g_status_areas[9].right_key = 0x21;
    g_status_areas[10].x1 = g_status2_x[11];
    g_status_areas[10].x2 = g_status2_x[12] + 15;
    /* [9] should be [10]: the left button on the fuel gauge works the trigger */
    g_status_areas[10].left_key = g_status_areas[9].right_key = 0x0c;
    return;
}

/* draw_player_status (38b5:0c62) */
void draw_player_status(Player *p)
{
    g_current_player = p;
    g_current_shield = g_current_player->shield;
    if (g_current_player->inventory[g_current_player->weapon] <= 0)
        g_current_player->weapon = 0;
    g_current_weapon = p->weapon;
    (*g_fill_rect)(5, g_status_y, g_screen_right - 5, g_field_top - 8, g_color_panel);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, "%s:", g_msg_power);
    draw_text(g_status_x[0], g_status_y, g_text_buffer);
    sprintf(g_text_buffer, "%4d", p->power);
    draw_text(g_status_x[1], g_status_y, g_text_buffer);
    sprintf(g_text_buffer, "%s:", g_msg_angle);
    draw_text(g_status_x[2], g_status_y, g_text_buffer);
    sprintf(g_text_buffer, "%2d", p->angle);
    draw_text(g_status_x[3], g_status_y, g_text_buffer);
    set_draw_color(163);
    set_vga_color(163, p->red, p->green, p->blue);
    draw_text(g_status_x[4], g_status_y, p->name);
    set_draw_color(g_color_text);
    draw_item_icon(g_status_x[5], g_status_y, g_current_weapon, g_color_text);
    if (g_current_weapon == 0)
        sprintf(g_text_buffer, "%s", g_weapons[g_current_weapon].name);
    else
        sprintf(g_text_buffer, "%d: %s", p->inventory[g_current_weapon],
                g_weapons[g_current_weapon].name);
    draw_text(g_status_x[6], g_status_y, g_text_buffer);
    if (cfg_status_bar != 0) {
        set_draw_color(g_color_text);
        sprintf(g_text_buffer, "%s:", g_msg_max);
        draw_text(g_status2_x[0], g_status_y + 12, g_text_buffer);
        player_draw_max_power(p);
        status_draw_battery(p);
        sprintf(g_text_buffer, "%2d", p->inventory[g_item_parachute]);
        if (p->inventory[g_item_parachute] > 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_text(g_status2_x[4], g_status_y + 12, g_text_buffer);
        status_draw_parachute(p);
        status_draw_shield(p);
        status_draw_guidance(p);
        if (p->inventory[g_item_contact_trigger] > 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        sprintf(g_text_buffer, "%2d", p->inventory[g_item_contact_trigger]);
        draw_text(g_status2_x[11], g_status_y + 12, g_text_buffer);
        status_draw_trigger(p);
        status_draw_fuel(p, 0);
    }
    if (g_second_text_row != 0)
        ;
    return;
}

/* apply_guidance (38b5:0fe1) */
void apply_guidance()
{
    int want, old, d;

    g_guidance_in_use = player_use_guidance(g_current_player);
    if (g_guidance_in_use == g_item_no_guidance)
        return;
    if (g_guidance_in_use != g_item_heat_guidance && cfg_play_mode != 1) {
        choose_target_dialog();
        if (g_guidance_in_use == g_item_bal_guidance) {
            g_current_player->aim_angle = g_current_player->facing == -1
                ? 180 - g_current_player->angle : g_current_player->angle;
            want = solve_power(g_current_player, g_current_player->target_x,
                               g_current_player->target_y, 0);
            while (g_current_player->power != want) {
                old = g_current_player->power;
                d = old - want;
                if (d < -15)
                    d = -15;
                else if (d > 15)
                    d = 15;
                player_change_power(g_current_player, d);
                if (g_current_player->power == old)
                    break;
                delay(15);
            }
            g_guidance_in_use = g_item_no_guidance;
        }
    } else
        g_current_player->target = 0;
    return;
}

/* fire_weapon (38b5:1102) */
void fire_weapon()
{
    if (cfg_talking_tanks > 1 || g_current_player->computer_type != 0)
        say_attack_comment(g_current_player);
    if (g_current_weapon != 0)
        g_current_player->inventory[g_current_weapon]--;
    if (g_current_player->trigger_on != 0) {
        g_current_player->inventory[g_item_contact_trigger]--;
        if (g_current_player->inventory[g_item_contact_trigger] <= 0)
            g_current_player->trigger_on = 0;
        g_shot_has_trigger = 1;
    } else
        g_shot_has_trigger = 0;
    g_guidance_in_use = g_current_player->guidance;
    if (g_guidance_in_use != g_item_no_guidance) {
        if (cfg_play_mode != 2)
            apply_guidance();
        if (g_guidance_in_use == g_item_bal_guidance)
            g_guidance_in_use = g_item_no_guidance;
    }
    player_set_guidance(g_current_player, g_item_no_guidance);
    if (g_current_player->facing == 1)
        fire_shot(g_current_player->barrel_x, g_current_player->barrel_y,
                  g_current_player->power, g_current_player->angle);
    else
        fire_shot(g_current_player->barrel_x, g_current_player->barrel_y,
                  g_current_player->power, 180 - g_current_player->angle);
    if (g_current_player->inventory[g_current_player->weapon] <= 0) {
        g_current_player->inventory[g_current_player->weapon] = 0;
        select_weapon(0);
    }
    if (cfg_play_mode == 0)
        draw_wind();
    if (cfg_play_mode == 0 && cfg_suspend_dirt_inv == 100) {
        mark_dirt_radius(g_current_player->x, 16);
        settle_dirt();
    }
    return;
}

/* status_draw_weapon (38b5:1298) */
void status_draw_weapon()
{
    if (cfg_play_mode != 1) {
        (*g_fill_rect)(g_status_x[5], g_status_y, g_screen_right - 5, g_status_y + 11, g_color_panel);
        set_draw_color(g_color_text);
        if (g_current_weapon == 0)
            sprintf(g_text_buffer, "%s", g_weapons[g_current_weapon].name);
        else
            sprintf(g_text_buffer, "%d: %s", g_current_player->inventory[g_current_weapon],
                    g_weapons[g_current_weapon].name);
        draw_text(g_status_x[6], g_status_y, g_text_buffer);
        draw_item_icon(g_status_x[5], g_status_y, g_current_weapon, g_color_text);
    } else {
        (*g_fill_rect)(g_current_player->index * 11 + g_status_x[3], g_status_y,
                       (g_current_player->index + 1) * 11 + g_status_x[3] - 1, g_status_y + 11,
                       g_color_panel);
        draw_item_icon(g_current_player->index * 11 + g_status_x[3], g_status_y, g_current_weapon,
                       g_current_player->color);
    }
}

/* cycle_weapon (38b5:13c0) */
void cycle_weapon(int step)
{
    do {
        g_current_player->weapon += step;
        if (g_current_player->weapon == g_weapon_count)
            g_current_player->weapon = 0;
        else if (g_current_player->weapon == -1)
            g_current_player->weapon = g_weapon_count - 1;
    } while (g_current_player->inventory[g_current_player->weapon] == 0);
    if (g_current_player->weapon != g_current_weapon) {
        g_current_weapon = g_current_player->weapon;
        if (cfg_sound == 1)
            beep(20, 100);
        status_draw_weapon();
    }
}

/* select_weapon (38b5:145b) */
void select_weapon(int item)
{
    if (g_current_player->inventory[item] <= 0) {
        beep(200, 40);
        if (g_current_player->inventory[g_current_weapon] <= 0) {
            if (g_current_weapon == 0)
                g_current_player->inventory[g_current_weapon] = 99;
            select_weapon(0);
        }
        return;
    }
    g_current_weapon = item;
    if (g_current_player->weapon == g_current_weapon)
        return;
    g_current_player->weapon = g_current_weapon;
    if (cfg_sound == 1)
        beep(20, 100);
    status_draw_weapon();
    return;
}

/* cycle_shield (38b5:1505) */
void cycle_shield()
{
    int kind, ok;

    kind = g_current_shield->kind;
    do {
        kind++;
        if (kind > g_shield_kind_count)
            kind = 0;
        if (kind == 0)
            ok = 1;
        else
            ok = g_current_player->inventory[g_shield_types[kind].item] > 0;
    } while (g_current_shield->kind != kind && ok == 0);
    if (g_current_shield->kind != kind) {
        g_current_shield = &g_shield_types[kind];
        status_draw_shield(g_current_player);
    } else
        beep(200, 40);
    return;
}

/* cycle_guidance (38b5:15a0) */
void cycle_guidance()
{
    int item, ok;

    item = g_current_player->guidance;
    ok = 0;
    do {
        item++;
        if (item > g_item_lazy_boy)
            item = g_item_no_guidance;
        if (item == g_item_no_guidance)
            ok = 1;
        else
            ok = g_current_player->inventory[item] > 0;
    } while (g_current_player->guidance != item && ok == 0);
    player_set_guidance(g_current_player, item);
    return;
}
