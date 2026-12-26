/* playersetup.cpp -- the setup screen of each player (Ghidra segment 3014).
 *
 *     BCC -c -ml -N -v -vi playersetup.cpp
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"
#include "dialog.h"

struct TankType {                       /* 0x12 bytes */
    char *name;
    int  barrel_length;                 /* +0x04 */
    int  turret_dx, turret_dy;
    int  half_width, height;
    void (*draw)(Player *p);
};

extern Player g_players[];              /* 0xd568 */
extern Player *g_current_player;        /* 0x5182 */
extern TankType g_tank_types[];         /* 0x6730 */
extern int  g_tank_type_count;          /* 0x67ae */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_in_round;                 /* 0x50e2 */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  g_leave_game;               /* 0x50f6 */
extern int  cfg_sky;                    /* 0x5110 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  g_registered;               /* 0x5198 */
extern int  g_use_joystick;             /* 0x6e42 */
extern char g_player_keys[10][12];      /* 0xe2c8 */
extern char g_text_buffer[];            /* 0xe05e */
extern char g_text_buffer2[];           /* 0xe15e */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_screen_right;             /* 0xef3e */
extern char *g_msg_moron_button, *g_msg_shooter_button, *g_msg_poolshark_button, *g_msg_tosser_button,
            *g_msg_chooser_button, *g_msg_spoiler_button, *g_msg_cyborg_button, *g_msg_unknown_button;      /* 0x209c.. */
extern char *g_msg_player;              /* 0x21f4 */
extern char *g_msg_name;                /* 0x2204 */
extern char *g_msg_done;                /* 0x2278 */
extern char *g_msg_of_players;          /* 0x2400 */
extern void (*g_palette_upload)(int first, int count);          /* 0xeefc */
extern void (*g_palette_rotate)(int first, int count);          /* 0xef04 */
extern void (*g_palette_set_entry)(int index, int red, int green, int blue);    /* 0xef08 */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

int  g_setup_last_tank_type = 3;        /* 0x4fe0 */
int  g_setup_last_page = 1;             /* 0x4fe2 */
int  g_setup_last_computer_type = 3;    /* 0x4fe4 */
char *g_setup_type_names[8] = {         /* 0x4fe6 */
    g_msg_moron_button, g_msg_shooter_button, g_msg_poolshark_button, g_msg_tosser_button,
    g_msg_chooser_button, g_msg_spoiler_button, g_msg_cyborg_button, g_msg_unknown_button
};
int  g_setup_done_enabled = 0;          /* 0x5006 */
int  g_setup_idle_count = 0;            /* 0x5008 */
int  g_setup_first_page = 1;            /* 0x500a */
int  g_setup_is_edit = 0;               /* 0x500c */
int  g_setup_done;                      /* 0xd088: widget numbers */
int  g_setup_height;                    /* 0xd08a */
int  g_setup_type;                      /* 0xd08c */
int  g_setup_keys[6];                   /* 0xd08e */
int  g_setup_tank;                      /* 0xd09a */
int  g_setup_page_slider;               /* 0xd09c */
int  g_setup_name;                      /* 0xd09e */
Dialog *g_setup_dialogs[3];             /* 0xd0a0 */
int  g_setup_page;                      /* 0xd0ac: 0 = computer, 1 = human */

extern void draw_small_icon(int x, int y, int icon, int color); /* 0x1f71:0210 */
extern void screen_wipe(int x1, int y1, int x2, int y2);        /* 0x1917:000b */
extern int  kb_set_mode(int mode);                              /* 0x21e6:0039 */
extern char *random_name();                                     /* 0x26e4:0004 */
extern void player_init(Player *p, int index);                  /* 0x2a16:0320 */
extern void player_set_name(Player *p, char *name);             /* 0x2a16:09bf */
extern void player_set_angle(Player *p, int facing, int angle); /* 0x2a16:135d */
extern int  next_player(int *cursor, Player **p);               /* 0x2a16:1606 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void set_shadow_color(int index, int red, int green, int blue, int f);   /* 0x32c2:0a26 */
extern void draw_tank(Player *p, int mode, int f);              /* 0x3912:0007 */
extern void erase_tank(Player *p);                              /* 0x3912:015d */
extern void update_barrel(Player *p);                           /* 0x3912:021f */
extern void draw_tank_icon(Player *p, int x, int y, int color); /* 0x39d4:0007 */
extern void init_teams();                                       /* 0x3a4c:0152 */
extern void configure_teams_dialog();                           /* 0x3a4c:0646 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  font_has_char(int c);                               /* 0x4589:0a1f */
extern int  text_width(char *s);                                /* 0x4589:0b87 */

void player_setup_run();
Dialog *player_setup_create(int page);
void set_all_player_palettes();
int  player_name_taken(Player *p);
double barrel_scale_stub();

/* key_has_glyph (3014:000e) */
int key_has_glyph(int key)
{
    return font_has_char(key);
}

/* set_setup_background_palette (3014:0029) */
void set_setup_background_palette(Player *p)
{
    int i, level;

    for (i = 0; i < 20; i++) {
        level = i + 5;
        (*g_palette_set_entry)(i, p->red * level / 24, p->green * level / 24,
                               p->blue * level / 24);
    }
    for (i = 0; i < 20; i++) {
        level = 24 - i;
        (*g_palette_set_entry)(i + 20, p->red * level / 24, p->green * level / 24,
                               p->blue * level / 24);
    }
    return;
}

/* setup_players (3014:00d2) */
void setup_players()
{
    int cursor;
    Player *p;
    int i, j;

    cursor = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        p = &g_players[i];
        player_init(p, i);
    }
    set_all_player_palettes();
    set_setup_background_palette(&g_players[0]);
    (*g_palette_rotate)(180, 40);
    j = 180;
    for (i = 0; i <= g_screen_right; i += 9) {
        (*g_fill_rect)(i, 0, i + 8 < g_screen_right ? i + 8 : g_screen_right, g_screen_bottom, j++);
        if (j >= 220)
            j = 180;
    }
    cursor = 0;
    while (next_player(&cursor, &p) != 0)
        for (j = 0; j < 6; j++)
            g_player_keys[p->index][j] = 0;
    cursor = 0;
    while (next_player(&cursor, &p) != 0) {
        if (p->index > 0)
            set_setup_background_palette(p);
        g_current_player = p;
        if (p->tank_type == g_tank_type_count - 1)
            p->tank_type = 3;
        player_setup_run();
        if (g_leave_game != 0)
            return;
        p->barrel_length = barrel_scale_stub() * g_tank_types[p->tank_type].barrel_length;
        p->turret_dx = g_tank_types[p->tank_type].turret_dx;
        p->turret_dy = g_tank_types[p->tank_type].turret_dy;
        p->half_width = g_tank_types[p->tank_type].half_width;
        p->height = g_tank_types[p->tank_type].height;
    }
    cursor = 0;
    while (next_player(&cursor, &p) != 0)
        while (p->computer_type > 0 && player_name_taken(p) != 0)
            player_set_name(p, random_name());
    if (cfg_team_mode != 0) {
        (*g_fill_rect)(0, 0, g_screen_right, g_screen_bottom, g_color_disabled);
        init_teams();
        configure_teams_dialog();
    }
}

/* player_setup_done_enabled (3014:02fe) */
int player_setup_done_enabled()
{
    return g_setup_done_enabled;
}

/* player_setup_draw (3014:0330) */
void player_setup_draw(Dialog *w)
{
    Player tank;
    int key_x, key_y;
    int in_round;
    int i;

    set_draw_color(g_color_text);
    sprintf(g_text_buffer2, g_msg_of_players, cfg_maxplayers);
    sprintf(g_text_buffer, "%s %d %s", g_msg_player, g_current_player->index + 1,
            g_text_buffer2);
    i = text_width(g_text_buffer);
    draw_text((w->x2 - w->x1 - i >> 1) + w->x1, w->y1 + 2, g_text_buffer);
    draw_sunken_frame(w->x1 + 10, w->y1 + 15, w->x2 - 10, w->y1 + g_setup_height);
    switch (g_setup_page) {
    case 0:
        break;
    case 1:
        if (cfg_play_mode == 1) {
            draw_text(w->widgets[g_setup_keys[0]]->x1 + w->x1 - 8,
                      w->y1 + w->widgets[g_setup_keys[0]]->y1 + 1, "~S");
            for (i = 0; i < 6; i++) {
                key_y = w->y1 + w->widgets[g_setup_keys[0]]->y1 - 14;
                key_x = w->widgets[g_setup_keys[i]]->x1 + w->x1 - 2;
                draw_sunken_frame(key_x, key_y, key_x + 13, key_y + 12);
                (*g_fill_rect)(key_x + 1, key_y + 1, key_x + 12, key_y + 11, g_color_black);
                draw_small_icon(key_x + 2, key_y + 2, i, g_color_white);
            }
        }
        break;
    case 2:
        break;
    }
    tank = *g_current_player;
    in_round = g_in_round;
    g_in_round = 0;
    player_set_angle(&tank, 1, 45);
    g_in_round = in_round;
    draw_text(w->widgets[g_setup_tank]->x1 + w->x1 - 8,
              w->y1 + w->widgets[g_setup_tank]->y1 + 15, "~I");
    set_vga_color(0xa4, g_current_player->red, g_current_player->green, g_current_player->blue);
    for (i = 0; i < g_tank_type_count; i++) {
        int x, y;

        x = w->widgets[g_setup_tank]->positions[i] + w->x1;
        y = w->y1 + w->widgets[g_setup_tank]->y1 + 11;
        draw_sunken_frame(x - 6, y - 12, x + 7, y + 2);
        if (w->widgets[g_setup_tank]->positions[g_tank_type_count + i] == 1)
            (*g_fill_rect)(x - 5, y - 11, x + 6, y + 1, g_color_black);
        else
            (*g_fill_rect)(x - 5, y - 11, x + 6, y + 1, g_color_disabled);
        tank.x = x;
        tank.y = y;
        tank.barrel_x = tank.barrel_y = 0;
        tank.tank_type = i;
        tank.barrel_length = barrel_scale_stub() * g_tank_types[i].barrel_length;
        tank.turret_dx = g_tank_types[i].turret_dx;
        tank.turret_dy = g_tank_types[i].turret_dy;
        tank.half_width = g_tank_types[i].half_width;
        update_barrel(&tank);
        draw_tank_icon(&tank, x, y, 0xa4);
    }
    for (i = 0; i < 2; i++) {
        int x, y;
        int enabled, color;

        x = w->widgets[g_setup_page_slider]->positions[i] + w->x1;
        y = w->y1 + w->widgets[g_setup_page_slider]->y1 + 12;
        draw_sunken_frame(x - 7, y - 12, x + 7, y + 2);
        enabled = w->widgets[g_setup_page_slider]->positions[i + 2];
        (*g_fill_rect)(x - 6, y - 11, x + 6, y + 1, enabled ? g_color_black : g_color_disabled);
        color = enabled ? g_color_white : g_color_black;
        switch (i) {
        case 0:
            draw_small_icon(x - 5, y - 10, 11, color);
            break;
        case 1:
            draw_small_icon(x - 5, y - 10, 10, color);
            break;
        case 2:
            draw_small_icon(x - 5, y - 10, 9, color);
            break;
        }
    }
    return;
}

/* player_setup_idle (3014:0860) */
int player_setup_idle()
{
    if (++g_setup_idle_count > 100 || g_use_joystick != 0) {
        (*g_palette_rotate)(180, 40);
        g_setup_idle_count = 0;
    }
    return 0;
}

/* player_setup_keys_complete (3014:0899) */
int player_setup_keys_complete()
{
    int i;

    for (i = 0; i < 6; i++)
        if (g_setup_dialogs[1]->widgets[g_setup_keys[i]]->value == 0)
            return 0;
    return 1;
}

/* is_unregistered (3014:08d8): humans cannot take the last tank type then */
int is_unregistered()
{
    if (g_registered == 0)
        return 1;
    return 0;
}

/* player_setup_after_action (3014:08f8) */
int player_setup_after_action(Dialog *w)
{
    int i, enabled;
    int old_page;

    enabled = 0;
    if (w->widgets[g_setup_page_slider]->value != g_setup_page) {
        old_page = g_setup_page;
        g_setup_page = w->widgets[g_setup_page_slider]->value;
        w = g_setup_dialogs[g_setup_page];
        w->x1 = g_setup_dialogs[old_page]->x1;
        w->x2 = g_setup_dialogs[old_page]->x2;
        w->y1 = g_setup_dialogs[old_page]->y1;
        w->y2 = g_setup_dialogs[old_page]->y2;
        if (is_unregistered()) {
            if (g_setup_page == 0) {
                if (w->widgets[g_setup_tank]->positions[g_tank_type_count + g_tank_type_count - 1]
                    == 0)
                    w->widgets[g_setup_tank]->positions[g_tank_type_count + g_tank_type_count - 1]
                        = 1;
            } else if (g_setup_page == 1) {
                if (w->widgets[g_setup_tank]->positions[g_tank_type_count + g_tank_type_count - 1]
                    == 1) {
                    w->widgets[g_setup_tank]->positions[g_tank_type_count + g_tank_type_count - 1]
                        = 0;
                    if (w->widgets[g_setup_tank]->value == g_tank_type_count - 1) {
                        if (old_page == 0)
                            slider_animate_knob(
                                w->widgets[g_setup_tank]->positions[g_tank_type_count - 1] + w->x1,
                                w->widgets[g_setup_tank]->positions[g_tank_type_count - 2] + w->x1,
                                w->y1 + w->widgets[g_setup_tank]->y2 - 7);
                        w->widgets[g_setup_tank]->value = g_tank_type_count - 2;
                    }
                }
            }
        }
        (*g_fill_rect)(w->x1 + 11, w->y1 + 14, w->x2 - 11, w->y1 + g_setup_height - 1,
                       g_color_panel);
        dialog_switch_to(w);
        player_setup_draw(w);
        for (i = 0; w->count > i; i++) {
            w->widgets[i]->enabled = (*w->widgets[i]->is_enabled)();
            widget_draw(w, i);
        }
    }
    switch (g_setup_page) {
    case 0:
        enabled = 1;
        break;
    case 1:
        if (strlen(w->widgets[g_setup_name]->text) > 0
            && (cfg_play_mode != 1 || player_setup_keys_complete() != 0))
            enabled = 1;
        break;
    case 2:
        enabled = 1;
        break;
    }
    if (enabled != g_setup_done_enabled) {
        g_setup_done_enabled = enabled;
        dialog_update_enabled(w);
    }
    return 0;
}

/* player_setup_key_allowed (3014:0c11): refuses a key that is in use */
int player_setup_key_allowed(int key)
{
    int i, j;

    for (i = 0; i < cfg_maxplayers; i++)
        if (g_players[i].computer_type == 0)
            for (j = 0; j < 6; j++)
                if (g_player_keys[i][j] == key) {
                    beep(200, 40);
                    return 0;
                }
    for (j = 0; j < 6; j++)
        if (g_setup_dialogs[1]->widgets[g_setup_keys[j]]->value == key) {
            beep(200, 40);
            return 0;
        }
    return 1;
}

/* widest_computer_type_name (3014:0ca5) */
int widest_computer_type_name(char **names, int count)
{
    int width;
    int i, widest;

    widest = 0;
    for (i = 0; i < count; i++) {
        width = text_width(names[i]);
        if (width > widest)
            widest = width;
    }
    return widest;
}

/* player_setup_run (3014:0cee) */
void player_setup_run()
{
    int i, widest;
    int width;
    int pair[2];
    int old_mode;

    g_setup_height = 73;
    if (g_setup_first_page == 0)
        g_setup_done_enabled = 1;
    else
        g_setup_done_enabled = 0;
    g_setup_page = g_setup_first_page;
    width = 0;
    widest = 0;
    for (i = 0; i < 2; i++) {
        Dialog *w;

        g_setup_dialogs[i] = player_setup_create(i);
        w = g_setup_dialogs[i];
        w->f0c = 1;
        if (g_setup_dialogs[i]->x2 - g_setup_dialogs[i]->x1 > width) {
            width = g_setup_dialogs[i]->x2 - g_setup_dialogs[i]->x1;
            widest = i;
        }
    }
    for (i = 0; i < 2; i++)
        dialog_copy_rect(g_setup_dialogs[i], g_setup_dialogs[widest]);
    dialog_center_widget_exact(g_setup_dialogs[0], g_setup_tank);
    pair[0] = g_setup_page_slider;
    pair[1] = g_setup_done;
    dialog_spread_widgets(g_setup_dialogs[0], pair, 2);
    if (cfg_play_mode == 1)
        dialog_spread_widgets(g_setup_dialogs[1], g_setup_keys, 6);
    if (g_setup_page == 1)
        dialog_push_key(g_setup_dialogs[1]->widgets[g_setup_name]->hotkey);
    old_mode = kb_set_mode(1);
    dialog_run(g_setup_dialogs[g_setup_page], 0);
    kb_set_mode(old_mode);
    screen_wipe(g_setup_dialogs[0]->x1 + 3, g_setup_dialogs[0]->y1 + 3,
                g_setup_dialogs[0]->x2 - 3, g_setup_dialogs[0]->y2 - 3);
    g_setup_first_page = g_setup_page;
    if (g_setup_page == 0) {
        g_current_player->computer_type = g_setup_dialogs[0]->widgets[g_setup_type]->value + 1;
        if (g_current_player->computer_type == 8) {
            g_current_player->type_hidden = -2;
            g_current_player->computer_type = random_below(7) + 1;
        } else
            g_current_player->type_hidden = g_current_player->computer_type - 1;
        if (*g_setup_dialogs[1]->widgets[g_setup_name]->text != 0)
            player_set_name(g_current_player, g_setup_dialogs[1]->widgets[g_setup_name]->text);
        else
            player_set_name(g_current_player, random_name());
        g_current_player->target = 0;
    }
    if (g_setup_page == 1) {
        player_set_name(g_current_player, g_setup_dialogs[1]->widgets[g_setup_name]->text);
        g_current_player->computer_type = 0;
        if (cfg_play_mode == 1)
            for (i = 0; i < 6; i++)
                g_player_keys[g_current_player->index][i] =
                    g_setup_dialogs[1]->widgets[g_setup_keys[i]]->value;
    }
    if (g_setup_page != 2) {
        g_current_player->tank_type = g_setup_dialogs[0]->widgets[g_setup_tank]->value;
        g_setup_last_tank_type = g_current_player->tank_type;
    }
    g_setup_last_page = g_setup_dialogs[0]->widgets[g_setup_page_slider]->value;
    if (g_setup_page == 0)
        g_setup_last_computer_type = g_setup_dialogs[0]->widgets[g_setup_type]->value;
    delete[] g_setup_dialogs[0]->widgets[g_setup_page_slider]->positions;
    delete[] g_setup_dialogs[0]->widgets[g_setup_tank]->positions;
    delete[] g_setup_dialogs[0]->widgets[g_setup_type]->positions;
    dialog_destroy(g_setup_dialogs[0]);
    dialog_destroy(g_setup_dialogs[1]);
}

/* player_setup_edit (3014:10bd): the same screen for Reassign Players */
void player_setup_edit(Player *p)
{
    int i, widest;
    int width;
    int pair[2];
    Player *old;

    old = g_current_player;
    g_current_player = p;
    g_setup_is_edit = 1;
    g_setup_height = 73;
    g_setup_done_enabled = 1;
    g_setup_page = p->computer_type == 0;
    width = 0;
    widest = 0;
    for (i = 0; i < 2; i++) {
        g_setup_dialogs[i] = player_setup_create(i);
        if (g_setup_dialogs[i]->x2 - g_setup_dialogs[i]->x1 > width) {
            width = g_setup_dialogs[i]->x2 - g_setup_dialogs[i]->x1;
            widest = i;
        }
    }
    for (i = 0; i < 2; i++)
        dialog_copy_rect(g_setup_dialogs[i], g_setup_dialogs[widest]);
    dialog_center_widget_exact(g_setup_dialogs[0], g_setup_tank);
    pair[0] = g_setup_page_slider;
    pair[1] = g_setup_done;
    dialog_spread_widgets(g_setup_dialogs[0], pair, 2);
    if (cfg_play_mode == 1)
        dialog_spread_widgets(g_setup_dialogs[1], g_setup_keys, 6);
    kb_set_mode(1);
    dialog_run(g_setup_dialogs[g_setup_page], 1);
    kb_set_mode(0);
    player_set_name(g_current_player, g_setup_dialogs[1]->widgets[g_setup_name]->text);
    if (g_setup_page == 0) {
        g_setup_last_computer_type = g_setup_dialogs[0]->widgets[g_setup_type]->value;
        g_current_player->computer_type = g_setup_dialogs[0]->widgets[g_setup_type]->value + 1;
        if (g_current_player->computer_type == 8) {
            if (g_current_player->type_hidden != -2) {
                g_current_player->type_hidden = -2;
                g_current_player->computer_type = random_below(7) + 1;
            }
        } else
            g_current_player->type_hidden = g_current_player->computer_type - 1;
        g_current_player->target = 0;
    }
    if (g_setup_page == 1) {
        g_current_player->computer_type = 0;
        if (cfg_play_mode == 1)
            for (i = 0; i < 6; i++)
                g_player_keys[g_current_player->index][i] =
                    g_setup_dialogs[1]->widgets[g_setup_keys[i]]->value;
    }
    if (g_setup_dialogs[0]->widgets[g_setup_tank]->value != g_current_player->tank_type
        && g_current_player->alive != 0 && g_in_round != 0) {
        erase_tank(g_current_player);
        g_current_player->tank_type = g_setup_dialogs[0]->widgets[g_setup_tank]->value;
        g_current_player->barrel_length =
            barrel_scale_stub() * g_tank_types[g_current_player->tank_type].barrel_length;
        g_current_player->turret_dx = g_tank_types[g_current_player->tank_type].turret_dx;
        g_current_player->turret_dy = g_tank_types[g_current_player->tank_type].turret_dy;
        g_current_player->half_width = g_tank_types[g_current_player->tank_type].half_width;
        g_current_player->height = g_tank_types[g_current_player->tank_type].height;
        g_current_player->barrel_x = g_current_player->barrel_y = 0;
        update_barrel(g_current_player);
        draw_tank(g_current_player, 1, 0);
    }
    delete[] g_setup_dialogs[0]->widgets[g_setup_page_slider]->positions;
    delete[] g_setup_dialogs[0]->widgets[g_setup_tank]->positions;
    delete[] g_setup_dialogs[0]->widgets[g_setup_type]->positions;
    dialog_destroy(g_setup_dialogs[0]);
    dialog_destroy(g_setup_dialogs[1]);
    g_current_player = old;
}

/* player_setup_create (3014:14cb): page 1 borrows the shared widgets of page 0 */
Dialog *player_setup_create(int page)
{
    Dialog *w;
    int *positions;
    int column;
    Dialog *w2, *w3, *w4, *w5, *w6;
    int i;

    w = dialog_create(0, 0, 0, 0);
    w2 = w;
    w2->after_action = player_setup_after_action;
    w3 = w;
    w3->f0a = 1;
    if (page == 0) {
        positions = new int[6];
        for (i = 0; i < 2; i++) {
            positions[i] = i * 25 + 10;
            positions[i + 2] = 1;
        }
        g_setup_page_slider = dialog_add_slider(w, 2, positions, g_setup_height + 55, dialog_ok,
                                                g_setup_last_page, "");
        w->widgets[g_setup_page_slider]->y1 -= 17;
        if (g_setup_is_edit != 0)
            w->widgets[g_setup_page_slider]->value = g_setup_page;
    } else
        dialog_borrow_widget(w, g_setup_dialogs[0], g_setup_page_slider);
    if (page == 0)
        g_setup_done = dialog_add_button(w, 100, g_setup_height + 47, -1, -1, g_msg_done,
                                         player_setup_done_enabled, 1,
                                         (Action)dialog_close_action);
    else
        dialog_borrow_widget(w, g_setup_dialogs[0], g_setup_done);
    dialog_add_key(w, 13, player_setup_done_enabled, g_setup_done, (Action)dialog_close_action);
    dialog_add_key(w, 9, dialog_ok, g_setup_page_slider, (Action)dialog_close_action);
    if (page < 2) {
        if (page == 0) {
            positions = new int[g_tank_type_count * 2];
            for (i = 0; i < g_tank_type_count; i++) {
                positions[i] = i * 25 + 10;
                if (g_tank_type_count - 1 == i && g_setup_page == 1 && is_unregistered())
                    positions[g_tank_type_count + i] = 0;
                else
                    positions[g_tank_type_count + i] = 1;
            }
            g_setup_tank = dialog_add_slider(w, g_tank_type_count, positions, g_setup_height + 27,
                                             dialog_ok, g_setup_last_tank_type, "~I");
            w->widgets[g_setup_tank]->y1 -= 16;
            if (g_setup_is_edit != 0)
                w->widgets[g_setup_tank]->value = g_current_player->tank_type;
        } else
            dialog_borrow_widget(w, g_setup_dialogs[0], g_setup_tank);
    }
    switch (page) {
    case 0:
        column = widest_computer_type_name(g_setup_type_names, 8) + 10;
        positions = new int[16];
        for (i = 0; i < 8; i++) {
            positions[i * 2] = i / 3 * column + 20;
            positions[i * 2 + 1] = i % 3 * 15 + 20;
        }
        g_setup_type = dialog_add_radio(w, 8, positions, g_setup_type_names, dialog_ok,
                                        g_setup_last_computer_type);
        if (g_setup_is_edit != 0) {
            if (g_current_player->computer_type != 0) {
                if (g_current_player->type_hidden == -2)
                    w->widgets[g_setup_type]->value = 7;
                else
                    w->widgets[g_setup_type]->value = g_current_player->type_hidden;
            } else
                w->widgets[g_setup_type]->value = g_setup_last_computer_type;
        }
        break;
    case 1:
        sprintf(g_text_buffer, "%s:", g_msg_name);
        if (g_setup_is_edit != 0)
            g_setup_name = dialog_add_text_field(w, 15, 20, g_text_buffer, dialog_ok,
                                                 g_current_player->name, key_has_glyph, 15);
        else
            g_setup_name = dialog_add_text_field(w, 15, 20, g_text_buffer, dialog_ok, 0,
                                                 key_has_glyph, 15);
        if (cfg_play_mode == 1) {
            for (i = 0; i < 6; i++)
                if (g_setup_is_edit != 0)
                    g_setup_keys[i] = dialog_add_key_field(w, i * 19 + 15, 55, dialog_ok,
                                          g_player_keys[g_current_player->index][i],
                                          player_setup_key_allowed);
                else
                    g_setup_keys[i] = dialog_add_key_field(w, i * 19 + 15, 55, dialog_ok, 0,
                                          player_setup_key_allowed);
            w->widgets[g_setup_keys[0]]->hotkey = 's';
        }
        break;
    case 2:
        break;
    }
    w4 = w;
    w4->on_draw = player_setup_draw;
    if (g_setup_is_edit == 0) {
        w5 = w;
        w5->on_idle = player_setup_idle;
    }
    dialog_fit_size(w, 10);
    w6 = w;
    dialog_center(w6, 0, 0, g_screen_right, g_screen_bottom);
    return w;
}

/* set_player_palette (3014:19e5) */
void set_player_palette(Player *p)
{
    int i;

    for (i = 0; i < 8; i++)
        if (i == 5)
            (*g_palette_set_entry)(i, 63, 63, 63);
        else if (i == 7)
            (*g_palette_set_entry)(i, 30, 30, 30);
        else
            (*g_palette_set_entry)(i, p->red, p->green, p->blue);
    (*g_palette_upload)(p->color, 8);
    return;
}

/* set_all_player_palettes (3014:1a52) */
void set_all_player_palettes()
{
    int i, j;

    for (i = 0; i < 80; i++)
        if (cfg_sky == 6)
            (*g_palette_set_entry)(i, 0, 0, 0);
        else if (i % 8 == 5) {
            set_shadow_color(i, 63, 63, 63, 0);
            (*g_palette_set_entry)(i, 63, 63, 63);
        } else if (i % 8 == 7) {
            set_shadow_color(i, 30, 30, 30, 0);
            (*g_palette_set_entry)(i, 30, 30, 30);
        } else {
            j = i / 8;
            set_shadow_color(i, g_players[j].red, g_players[j].green, g_players[j].blue, 0);
            (*g_palette_set_entry)(i, g_players[j].red, g_players[j].green, g_players[j].blue);
        }
    (*g_palette_upload)(0, 80);
    return;
}

/* player_name_taken (3014:1b47) */
int player_name_taken(Player *p)
{
    int cursor;
    Player *other;

    cursor = 0;
    while (next_player(&cursor, &other) != 0)
        if (other != p && stricmp(other->name, p->name) == 0)
            return 1;
    return 0;
}

/* barrel_scale_stub (3014:1bb4) */
double barrel_scale_stub()
{
    return 1.0;
}
