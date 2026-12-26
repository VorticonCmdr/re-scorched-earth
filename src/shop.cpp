/* shop.cpp -- the shop between the rounds (Ghidra segment 1dbc).
 *
 *     BCC -c -ml -N -v -vi shop.cpp
 */
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "dialog.h"

struct Rgb {
    int  red, green, blue;
};

struct Weapon {                         /* 0x34 bytes */
    char *name;
    unsigned base_price;                /* +0x04 */
    int  bundle;                        /* +0x06 */
    char _p08[0x12];
    long price;                         /* +0x1a */
    int  sold;                          /* +0x1e */
    int  available;                     /* +0x20 */
    char _p22[0x12];
};

extern Weapon g_weapons[];              /* 0x11f6 */
extern int  g_item_count;               /* 0x1bb6 */
extern Rgb  g_funky_colors[];            /* 0x1f62 */
extern char *g_msg_dollars;             /* 0x20bc */
extern char *g_msg_cash;                /* 0x20c0 */
extern char *g_msg_rounds_remain;       /* 0x2264 */
extern char *g_msg_1_round_remains;     /* 0x2268 */
extern char *g_msg_weapons;             /* 0x2270 */
extern char *g_msg_miscellaneous;       /* 0x2274 */
extern char *g_msg_done;                /* 0x2278 */
extern char *g_msg_cash_left;           /* 0x22f8 */
extern char *g_msg_update;              /* 0x2320 */
extern char *g_msg_interest;            /* 0x235c */
extern char *g_msg_inventory_button;    /* 0x2360 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_leave_game;               /* 0x50f6 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  cfg_maxrounds;              /* 0x5160 */
extern Player *g_current_player;        /* 0x5182 */
extern int  g_status_y;                 /* 0x518e */
extern double cfg_interest_rate;        /* 0x5190 */
extern int  g_box_edge_rows;            /* 0x6e28 */
extern int  g_draw_color;               /* 0x6e2a */
extern int  g_item_parachute;           /* 0xd554 */
extern int  g_item_auto_defense;        /* 0xd562 */
extern int  g_item_fuel_tank;           /* 0xd564 */
extern Player g_players[];              /* 0xd568 */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_round;                    /* 0xe342 */
extern int  g_weapon_count;             /* 0xe4f0 */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_color_shadow_edge;        /* 0xef32 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */
extern void (*g_palette_upload)(int first, int count);          /* 0xeefc */
extern void (*g_palette_set_entry)(int i, int red, int green, int blue);        /* 0xef08 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

extern arbint player_get_cash(Player *p);                       /* 0x1089:0038 */
extern arbint player_get_interest(Player *p);                   /* 0x1089:00de */
extern void player_add_cash(Player *p, long amount);            /* 0x1089:0166 */
extern void pay_interest();                                     /* 0x1089:044d */
extern void computer_buy(Player *p);                            /* 0x11b5:04df */
extern void draw_item_icon_shaded(int x, int y, int item);      /* 0x1f71:0135 */
extern void erase_item_icon(int x, int y, int item);            /* 0x1f71:01a3 */
extern void draw_small_icon(int x, int y, int icon, int color); /* 0x1f71:0210 */
extern void update_market();                                    /* 0x24e0:035e */
extern int  tank_can_move(Player *p);                           /* 0x2a16:06be */
extern void draw_small_bar(int x, int y, int height, int color);        /* 0x3249:05f2 */
extern void inventory_panel(Player *p, int sell);               /* 0x3755:0395 */
extern void show_update(int in_shop);                           /* 0x3c2f:0230 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern char *long_to_string_commas(long n);                     /* 0x3e50:00f0 */
extern void draw_line(int x1, int y1, int x2, int y2);          /* 0x3ea1:01b3 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void pointer_show();                                     /* 0x44e7:0147 */
extern void pointer_hide();                                     /* 0x44e7:01c5 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  text_width(char *s);                                /* 0x4589:0b87 */

double double_power_int(double base, int n);
void human_shopping(Player *p, int again);
void shop_draw_cash();
void shop_draw_scroll_buttons(Dialog *w);
void shop_refresh_list(Dialog *w);
int  shop_remove_unaffordable(int row);
void shop_draw_rows(int from);
void shop_erase_rows(int row);
void shop_draw_status_bar();
void shop_draw_cash_bar(Player *p);
void shop_draw_interest_bar(Player *p);

int  g_shop_redraw_arrows = 0;          /* 0x00e2 */
char *g_shop_titles[2] = { g_msg_weapons, g_msg_miscellaneous };        /* 0x00e4 */
int  g_shop_animation = 0;              /* 0x00ec */
int  g_shop_header_new = 1;             /* 0x00ee */
int  g_shop_bars_new = 1;               /* 0x00f0 */

int  g_shop_up_button;                  /* 0xcaae */
int  g_shop_down_button;                /* 0xcab0 */
int  g_shop_slider;                     /* 0xcab2 */
int  g_shop_category;                   /* 0xcab4 */
int  g_shop_cursor;                     /* 0xcab6 */
Player *g_shop_player;                  /* 0xcab8 */
int  g_shop_can_scroll;                 /* 0xcabc */
int  g_shop_rows;                       /* 0xcabe */
int  g_shop_item_count;                 /* 0xcac0 */
int  g_shop_first_item;                 /* 0xcac2 */
int  g_shop_last_item;                  /* 0xcac4 */
int  g_shop_row[55][2];                 /* 0xcac6: x and y of each row */
int  g_shop_slider_stops[4];            /* 0xcba2 */
char _unused_cbaa[4];
int  g_shop_items[100];                  /* 0xcbae */
arbint g_max_cash;                      /* 0xcc76 */
arbint g_max_interest;                  /* 0xcc7a */
int  g_bar_cash_text_x;                 /* 0xcc7e */
int  g_bar_cash_x;                      /* 0xcc80 */
int  g_bar_interest_text_x;             /* 0xcc82 */
int  g_bar_interest_x;                  /* 0xcc84 */
int  g_head_name_x;                     /* 0xcc86 */
int  g_head_cash_text_x;                /* 0xcc88 */
int  g_head_cash_x;                     /* 0xcc8a */
int  g_head_rounds_x;                   /* 0xcc8c */

/* shop_draw_cursor (1dbc:0002) */
void shop_draw_cursor(int n)
{
    draw_line(g_shop_row[n][0] - 4, g_shop_row[n][1] + 6, g_shop_row[n][0] - 4, g_shop_row[n][1] + 6);
    draw_line(g_shop_row[n][0] - 5, g_shop_row[n][1] + 5, g_shop_row[n][0] - 5, g_shop_row[n][1] + 7);
    draw_line(g_shop_row[n][0] - 6, g_shop_row[n][1] + 4, g_shop_row[n][0] - 6, g_shop_row[n][1] + 8);
    return;
}

/* double_power_int (1dbc:00cd) */
double double_power_int(double base, int n)
{
    double result;

    result = 1.0;
    while (n > 0) {
        result = base * result;
        n--;
    }
    return result;
}

/* auto_defense_price (1dbc:0105) */
long auto_defense_price()
{
    double factor;

    if (cfg_interest_rate == 0.0)
        return g_weapons[g_item_auto_defense].base_price;
    factor = (1.0 + cfg_interest_rate)
             - 1.0 / double_power_int(1.0 + cfg_interest_rate, cfg_maxrounds - g_round - 1);
    factor /= cfg_interest_rate;
    return g_weapons[g_item_auto_defense].base_price * factor;
}

/* run_shopping_phase (1dbc:01ca) */
void run_shopping_phase(int *order)
{
    int i;
    int shopped;

    shopped = 0;
    g_weapons[g_item_auto_defense].price = auto_defense_price();
    for (i = 0; i < cfg_maxplayers; i++) {
        g_current_player = &g_players[order[i]];
        if (player_get_cash(g_current_player) > 0)
            if (g_current_player->computer_type > 0)
                computer_buy(g_current_player);
            else {
                human_shopping(g_current_player, shopped);
                shopped = 1;
            }
        if (g_leave_game != 0)
            return;
    }
    pay_interest();
    if (shopped != 0)
        (*g_fill_rect)(5, g_status_y, g_screen_right - 5, g_field_top - 4 - g_box_edge_rows,
                       g_color_panel);
    update_market();
}

/* run_first_shopping (1dbc:0306) */
void run_first_shopping()
{
    int order[10];
    int i;

    for (i = 0; i < cfg_maxplayers; i++)
        order[i] = i;
    run_shopping_phase(order);
    return;
}

/* buy_item (1dbc:0364) */
void buy_item(Player *p, int item)
{
    if (g_weapons[item].available == 0)
        return;
    if (p->inventory[item] >= 99) {
        beep(200, 40);
        return;
    }
    if (player_get_cash(p) < g_weapons[item].price) {
        beep(200, 40);
        return;
    }
    if (item == g_item_parachute && p->inventory[item] == 0 && p->computer_type == 0)
        p->parachute_ready = 1;
    g_weapons[item].sold++;
    player_add_cash(p, -g_weapons[item].price);
    p->inventory[item] += g_weapons[item].bundle;
    if (p->inventory[item] > 99) {
        double refund, fee, excess;

        excess = p->inventory[item] - 99;
        p->inventory[item] = 99;
        refund = g_weapons[item].price * excess / g_weapons[item].bundle;
        player_add_cash(p, refund);
        fee = g_weapons[item].price * (g_weapons[item].bundle - excess) / g_weapons[item].bundle;
        fee = 0.2 * fee;
        player_add_cash(p, -fee);
    }
    if (p->computer_type == 0) {
        shop_draw_cash();
        shop_draw_cash_bar(p);
    }
    return;
}

/* shop_draw_cash (1dbc:05f0) */
void shop_draw_cash()
{
    (*g_fill_rect)(g_head_cash_x, g_status_y, g_head_rounds_x - 1, g_status_y + 11, g_color_panel);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, g_msg_dollars, bigint_to_string(player_get_cash(g_shop_player)));
    draw_text(g_head_cash_x, g_status_y, g_text_buffer);
}

/* shop_move_cursor (1dbc:069c) */
void shop_move_cursor(int from, int to)
{
    if (from == to)
        return;
    set_draw_color(g_color_panel);
    shop_draw_cursor(from);
    set_draw_color(g_color_text);
    shop_draw_cursor(to);
    return;
}

/* shop_build_list (1dbc:0704) */
void shop_build_list(int category, Player *p)
{
    int i, first, last;

    g_shop_item_count = 0;
    if (category == 0) {
        first = 0;
        last = g_weapon_count;
    } else {
        first = g_weapon_count;
        last = g_item_count;
    }
    for (i = first; i < last; i++)
        if (player_get_cash(p) >= g_weapons[i].price && g_weapons[i].available != 0)
            if ((i != g_item_auto_defense || p->inventory[i] <= 0)
                && (i != g_item_fuel_tank || tank_can_move(p) != 0)) {
                g_shop_items[g_shop_item_count] = i;
                g_shop_item_count++;
            }
    g_shop_first_item = 0;
    if (g_shop_item_count > g_shop_rows)
        g_shop_can_scroll = 1;
    else
        g_shop_can_scroll = 0;
    set_draw_color(g_color_text);
    shop_draw_rows(0);
    g_shop_cursor = 0;
    set_draw_color(g_color_text);
    shop_draw_cursor(g_shop_cursor);
    g_shop_redraw_arrows = 1;
    return;
}

/* shop_animate_palette (1dbc:0874) */
int shop_animate_palette()
{
    int n;

    if (++g_shop_animation > 100)
        g_shop_animation = 0;
    if (g_shop_animation < 50)
        n = g_shop_animation;
    else
        n = 100 - g_shop_animation;
    (*g_palette_set_entry)(2, n * 63 / 50, n * 10 / 50, 0);
    if ((g_shop_animation & 7) == 0) {
        n = (g_shop_animation >> 3) & 3;
        if (++n > 4)
            n = 1;
        (*g_palette_set_entry)(8, g_funky_colors[n].red, g_funky_colors[n].green, g_funky_colors[n].blue);
        if (++n > 4)
            n = 1;
        (*g_palette_set_entry)(9, g_funky_colors[n].red, g_funky_colors[n].green, g_funky_colors[n].blue);
        if (++n > 4)
            n = 1;
        (*g_palette_set_entry)(10, g_funky_colors[n].red, g_funky_colors[n].green, g_funky_colors[n].blue);
        if (++n > 4)
            n = 1;
        (*g_palette_set_entry)(11, g_funky_colors[n].red, g_funky_colors[n].green, g_funky_colors[n].blue);
    }
    n = g_shop_animation >> 1;
    n = n % 5 + 14;
    (*g_palette_set_entry)(n, 0, 0, 0);
    if (++n > 18)
        n = 14;
    (*g_palette_set_entry)(n, 15, 15, 15);
    if (++n > 18)
        n = 14;
    (*g_palette_set_entry)(n, 30, 30, 30);
    if (++n > 18)
        n = 14;
    (*g_palette_set_entry)(n, 45, 45, 45);
    if (++n > 18)
        n = 14;
    (*g_palette_set_entry)(n, 60, 60, 60);
    (*g_palette_upload)(170, 20);
    return 0;
}

/* shop_update_button (1dbc:0a38) */
int shop_update_button(Dialog *w, int button)
{
    dialog_dim_others(w, button, 1);
    show_update(1);
    dialog_dim_others(w, button, 0);
    return 0;
}

/* shop_buy_key (1dbc:0a7b) */
int shop_buy_key()
{
    int row;

    if (g_shop_item_count == 0)
        beep(200, 40);
    else {
        pointer_hide();
        buy_item(g_shop_player, g_shop_items[g_shop_cursor + g_shop_first_item]);
        (*g_fill_rect)(g_shop_row[g_shop_cursor][0], g_shop_row[g_shop_cursor][1],
                       g_shop_row[g_shop_cursor][0] + 12, g_shop_row[g_shop_cursor][1] + 11,
                       g_color_panel);
        sprintf(g_text_buffer, "%d",
                g_current_player->inventory[g_shop_items[g_shop_cursor + g_shop_first_item]]);
        draw_text(g_shop_row[g_shop_cursor][0], g_shop_row[g_shop_cursor][1], g_text_buffer);
        row = shop_remove_unaffordable(g_shop_cursor);
        if (row != g_shop_cursor) {
            shop_move_cursor(g_shop_cursor, row);
            g_shop_cursor = row;
        }
        pointer_show();
    }
    return 0;
}

/* shop_inventory_button (1dbc:0bca) */
int shop_inventory_button(Dialog *w, int button)
{
    arbint old_cash;

    dialog_dim_others(w, button, 1);
    old_cash = player_get_cash(g_shop_player);
    inventory_panel(g_shop_player, 1);
    dialog_dim_others(w, button, 0);
    if (old_cash != player_get_cash(g_shop_player))
        shop_refresh_list(w);
    return 0;
}

/* shop_noop_key (1dbc:0d15) */
int shop_noop_key()
{
    return 0;
}

/* shop_navigate (1dbc:0d29) */
int shop_navigate(Dialog *w, int button)
{
    int row;

    switch (w->widgets[button]->value) {
    case -5:
        row = g_shop_cursor - 1;
        if (row < 0)
            row = g_shop_last_item - g_shop_first_item;
        goto move;
    case -6:
        row = g_shop_cursor + 1;
        if (g_shop_last_item - g_shop_first_item < row)
            row = 0;
    move:
        pointer_hide();
        shop_move_cursor(g_shop_cursor, row);
        pointer_show();
        g_shop_cursor = row;
        break;
    case -1:
        if (g_shop_cursor != 0) {
            pointer_hide();
            shop_move_cursor(g_shop_cursor, 0);
            pointer_show();
            g_shop_cursor = 0;
        }
        break;
    case -2:
        if (g_shop_last_item - g_shop_first_item != g_shop_cursor) {
            pointer_hide();
            shop_move_cursor(g_shop_cursor, g_shop_last_item - g_shop_first_item);
            pointer_show();
            g_shop_cursor = g_shop_last_item - g_shop_first_item;
        }
        break;
    case -4:
        if (g_shop_can_scroll != 0) {
            pointer_hide();
            shop_erase_rows(g_shop_cursor);
            g_shop_first_item += g_shop_rows;
            if (g_shop_first_item >= g_shop_item_count)
                g_shop_first_item = 0;
            set_draw_color(g_color_text);
            shop_draw_rows(g_shop_first_item);
            g_shop_cursor = 0;
            set_draw_color(g_color_text);
            shop_draw_cursor(g_shop_cursor);
            pointer_show();
            g_shop_redraw_arrows = 1;
        } else
            beep(200, 40);
        break;
    case -3:
        if (g_shop_can_scroll != 0) {
            pointer_hide();
            shop_erase_rows(g_shop_cursor);
            g_shop_first_item -= g_shop_rows;
            if (g_shop_first_item < 0) {
                g_shop_first_item = 0;
                while (g_shop_first_item + g_shop_rows < g_shop_item_count)
                    g_shop_first_item += g_shop_rows;
            }
            set_draw_color(g_color_text);
            shop_draw_rows(g_shop_first_item);
            g_shop_cursor = 0;
            set_draw_color(g_color_text);
            shop_draw_cursor(g_shop_cursor);
            pointer_show();
            g_shop_redraw_arrows = 1;
        } else
            beep(200, 40);
        break;
    }
    return 0;
}

/* shop_draw_scroll_buttons (1dbc:0f12) */
void shop_draw_scroll_buttons(Dialog *w)
{
    int x, y;

    if (g_shop_can_scroll != 0) {
        w->widgets[g_shop_up_button]->enabled = 1;
        w->widgets[g_shop_down_button]->enabled = 1;
    } else {
        w->widgets[g_shop_up_button]->enabled = 0;
        w->widgets[g_shop_down_button]->enabled = 0;
    }
    x = w->widgets[g_shop_up_button]->x1 + w->x1 + 4;
    y = w->y1 + w->widgets[g_shop_up_button]->y1 + 14;
    if (g_shop_can_scroll != 0) {
        (*g_hline)(x, x + 6, y - 6, g_color_shadow_edge);
        (*g_put_pixel)(x, y - 7, g_color_white);
        (*g_put_pixel)(x + 1, y - 8, g_color_white);
        (*g_put_pixel)(x + 2, y - 9, g_color_white);
        (*g_put_pixel)(x + 3, y - 10, g_color_white);
        (*g_put_pixel)(x + 4, y - 9, g_color_dark_edge);
        (*g_put_pixel)(x + 5, y - 8, g_color_dark_edge);
        (*g_put_pixel)(x + 6, y - 7, g_color_dark_edge);
    } else {
        (*g_hline)(x, x + 6, y - 6, g_color_disabled);
        (*g_put_pixel)(x, y - 7, g_color_disabled);
        (*g_put_pixel)(x + 1, y - 8, g_color_disabled);
        (*g_put_pixel)(x + 2, y - 9, g_color_disabled);
        (*g_put_pixel)(x + 3, y - 10, g_color_disabled);
        (*g_put_pixel)(x + 4, y - 9, g_color_disabled);
        (*g_put_pixel)(x + 5, y - 8, g_color_disabled);
        (*g_put_pixel)(x + 6, y - 7, g_color_disabled);
    }
    x = w->widgets[g_shop_down_button]->x1 + w->x1 + 4;
    y = w->y1 + w->widgets[g_shop_down_button]->y1 + 9;
    if (g_shop_can_scroll != 0) {
        (*g_hline)(x, x + 6, y - 4, g_color_light_edge);
        (*g_put_pixel)(x, y - 3, g_color_white);
        (*g_put_pixel)(x + 1, y - 2, g_color_white);
        (*g_put_pixel)(x + 2, y - 1, g_color_white);
        (*g_put_pixel)(x + 3, y, g_color_dark_edge);
        (*g_put_pixel)(x + 4, y - 1, g_color_dark_edge);
        (*g_put_pixel)(x + 5, y - 2, g_color_dark_edge);
        (*g_put_pixel)(x + 6, y - 3, g_color_dark_edge);
    } else {
        (*g_hline)(x, x + 6, y - 4, g_color_disabled);
        (*g_put_pixel)(x, y - 3, g_color_disabled);
        (*g_put_pixel)(x + 1, y - 2, g_color_disabled);
        (*g_put_pixel)(x + 2, y - 1, g_color_disabled);
        (*g_put_pixel)(x + 3, y, g_color_disabled);
        (*g_put_pixel)(x + 4, y - 1, g_color_disabled);
        (*g_put_pixel)(x + 5, y - 2, g_color_disabled);
        (*g_put_pixel)(x + 6, y - 3, g_color_disabled);
    }
}

/* shop_draw_dialog (1dbc:124d) */
void shop_draw_dialog(Dialog *w)
{
    shop_draw_scroll_buttons(w);
    draw_small_icon(w->widgets[g_shop_slider]->positions[0] + w->x1 - 4,
                    w->y1 + w->widgets[g_shop_slider]->y2 - 18, 5, g_color_text);
    draw_small_icon(w->widgets[g_shop_slider]->positions[1] + w->x1 - 4,
                    w->y1 + w->widgets[g_shop_slider]->y2 - 18, 7, g_color_text);
}

/* shop_click_item (1dbc:132c) */
int shop_click_item(Dialog *w, int x, int y)
{
    int hit;
    int i;

    hit = -1;
    for (i = 0; hit == -1 && i < g_shop_item_count; i++)
        if (g_shop_row[i][0] <= x && g_shop_row[i][0] + 166 >= x
            && g_shop_row[i][1] <= y && g_shop_row[i][1] + 11 >= y)
            hit = i;
    if (hit != -1) {
        shop_move_cursor(g_shop_cursor, hit);
        g_shop_cursor = hit;
        if (player_get_cash(g_shop_player)
            < g_weapons[g_shop_items[g_shop_cursor + g_shop_first_item]].price)
            beep(200, 40);
        buy_item(g_shop_player, g_shop_items[g_shop_cursor + g_shop_first_item]);
        (*g_fill_rect)(g_shop_row[g_shop_cursor][0], g_shop_row[g_shop_cursor][1],
                       g_shop_row[g_shop_cursor][0] + 12, g_shop_row[g_shop_cursor][1] + 11,
                       g_color_panel);
        sprintf(g_text_buffer, "%d",
                g_shop_player->inventory[g_shop_items[g_shop_cursor + g_shop_first_item]]);
        draw_text(g_shop_row[g_shop_cursor][0], g_shop_row[g_shop_cursor][1], g_text_buffer);
        i = shop_remove_unaffordable(g_shop_cursor);
        if (i != g_shop_cursor) {
            shop_move_cursor(g_shop_cursor, i);
            g_shop_cursor = i;
        }
    }
    return 0;
}

/* shop_can_scroll (1dbc:1521) */
int shop_can_scroll()
{
    return g_shop_can_scroll;
}

int shop_category_changed(Dialog *w);

/* shop_create_dialog (1dbc:1536) */
Dialog *shop_create_dialog()
{
    Dialog *w;
    int buttons[3];
    int right;
    int i, gap;

    w = dialog_create(0, 0, g_screen_right, g_screen_bottom);
    dialog_clear_0e(w);
    dialog_set_0c(w);
    dialog_set_on_draw(w, shop_draw_dialog);
    dialog_set_on_idle(w, shop_animate_palette);
    dialog_set_after_action(w, shop_category_changed);
    dialog_add_key(w, ' ', dialog_ok, -1, (Action)shop_buy_key);
    i = (g_shop_row[g_shop_rows - 1][1] + g_shop_row[0][1]) >> 1;
    if (i > 240)
        i = 240;
    g_shop_slider = dialog_add_slider(w, 2, g_shop_slider_stops, i, dialog_ok, 0, "");
    w->widgets[g_shop_slider]->y1 -= 17;
    dialog_add_key(w, 9, dialog_ok, g_shop_slider, (Action)shop_noop_key);
    g_shop_up_button = dialog_add_button(w, 200, g_shop_row[0][1], 15, 14, "", shop_can_scroll,
                                         -3, (Action)shop_navigate);
    g_shop_down_button = dialog_add_button(w, 200, g_shop_row[g_shop_rows - 1][1], 15, 14, "",
                                           shop_can_scroll, -4, (Action)shop_navigate);
    w->widgets[g_shop_up_button]->hotkey = 0x149;
    w->widgets[g_shop_down_button]->hotkey = 0x151;
    dialog_add_key(w, 0x14f, dialog_ok, -2, (Action)shop_navigate);
    dialog_add_key(w, 0x147, dialog_ok, -1, (Action)shop_navigate);
    dialog_add_key(w, 0x148, dialog_ok, -5, (Action)shop_navigate);
    dialog_add_key(w, 0x150, dialog_ok, -6, (Action)shop_navigate);
    if (g_screen_bottom < 400)
        gap = 0;
    else
        gap = 5;
    buttons[0] = dialog_add_button(w, 250, gap + 50, -1, -1, g_msg_update, dialog_ok, 0,
                                   (Action)shop_update_button);
    buttons[1] = dialog_add_button(w, 250, gap * 2 + 70, -1, -1, g_msg_inventory_button,
                                   dialog_ok, 0, (Action)shop_inventory_button);
    buttons[2] = dialog_add_button(w, 250, gap * 3 + 90, -1, -1, g_msg_done, dialog_ok, 0,
                                   (Action)dialog_close_action);
    right = 0;
    for (i = 0; i < 3; i++)
        if (w->widgets[buttons[i]]->x2 > right)
            right = w->widgets[buttons[i]]->x2;
    for (i = 0; i < 3; i++)
        w->widgets[buttons[i]]->x2 = right;
    dialog_add_click_area(w, g_shop_row[0][0] - 2, g_shop_row[0][1] - 2,
                          g_shop_row[g_shop_rows - 1][0] + 168,
                          g_shop_row[g_shop_rows - 1][1] + 13, shop_click_item);
    return w;
}

/* shop_category_changed (1dbc:18f2) */
int shop_category_changed(Dialog *w)
{
    if (w->widgets[g_shop_slider]->value != g_shop_category) {
        pointer_hide();
        set_draw_color(g_color_panel);
        draw_text(g_field_left + 20, g_field_top + 2, g_shop_titles[g_shop_category]);
        set_draw_color(g_color_text);
        g_shop_category = w->widgets[g_shop_slider]->value;
        draw_text(g_field_left + 20, g_field_top + 2, g_shop_titles[g_shop_category]);
        shop_erase_rows(g_shop_cursor);
        shop_build_list(g_shop_category, g_shop_player);
        pointer_show();
    }
    if (g_shop_redraw_arrows != 0) {
        pointer_hide();
        shop_draw_scroll_buttons(w);
        pointer_show();
        g_shop_redraw_arrows = 0;
    }
    return 0;
}

/* shop_init_header_columns (1dbc:19e1) */
void shop_init_header_columns()
{
    int n;

    if (g_shop_header_new != 0) {
        g_head_name_x = 10;
        n = text_width("MMMMMMMMMMMMMMM");
        g_head_cash_text_x = g_head_name_x + n + 10;
        n = text_width(g_msg_cash) + text_width(":");
        g_head_cash_x = g_head_cash_text_x + n + 3;
        sprintf(g_text_buffer, g_msg_rounds_remain, long_to_string_commas(cfg_maxrounds));
        n = text_width(g_text_buffer);
        g_head_rounds_x = g_screen_right - n - 10;
        g_shop_header_new = 0;
    }
}

/* human_shopping (1dbc:1aa8) */
void human_shopping(Player *p, int again)
{
    int i, n;
    Dialog *w;

    g_shop_player = p;
    (*g_fill_rect)(5, g_status_y, g_screen_right - 5, g_field_top - 4 - g_box_edge_rows,
                   g_color_panel);
    shop_init_header_columns();
    shop_draw_status_bar();
    if (again == 0) {
        (*g_palette_set_entry)(0, 0, 0, 0);
        (*g_palette_set_entry)(1, 63, 63, 0);
        (*g_palette_set_entry)(2, 63, 10, 10);
        (*g_palette_set_entry)(3, 63, 63, 63);
        (*g_palette_set_entry)(4, 63, 23, 63);
        (*g_palette_set_entry)(5, 40, 15, 15);
        (*g_palette_set_entry)(6, 38, 25, 17);
        (*g_palette_set_entry)(7, 63, 0, 0);
        (*g_palette_set_entry)(8, 63, 32, 10);
        (*g_palette_set_entry)(9, 63, 0, 63);
        (*g_palette_set_entry)(10, 63, 12, 12);
        (*g_palette_set_entry)(11, 63, 0, 30);
        (*g_palette_set_entry)(12, 10, 10, 30);
        (*g_palette_set_entry)(13, 15, 15, 15);
        (*g_palette_set_entry)(14, 0, 0, 0);
        (*g_palette_set_entry)(15, 15, 15, 15);
        (*g_palette_set_entry)(16, 30, 30, 30);
        (*g_palette_set_entry)(17, 45, 45, 45);
        (*g_palette_set_entry)(18, 60, 60, 60);
        (*g_palette_set_entry)(19, 45, 45, 45);
        (*g_palette_set_entry)(20, 20, 20, 60);
        (*g_palette_upload)(170, 21);
        i = g_field_top + 17;
        for (n = 0; g_screen_bottom - 20 > i && n < 44; n++) {
            g_shop_row[n][0] = g_field_left + 9;
            g_shop_row[n][1] = i;
            i += 20;
        }
        g_shop_rows = n;
        g_shop_slider_stops[0] = g_field_left + 200;
        g_shop_slider_stops[1] = g_shop_slider_stops[0] + 18;
        g_shop_slider_stops[2] = 1;
        g_shop_slider_stops[3] = 1;
        for (i = 0; i < g_shop_rows; i++)
            draw_sunken_frame(g_shop_row[i][0] - 2, g_shop_row[i][1] - 2,
                              g_shop_row[i][0] + 168, g_shop_row[i][1] + 13);
    }
    set_draw_color(p->color);
    draw_text(g_head_name_x, g_status_y, p->name);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, "%s:", g_msg_cash);
    draw_text(g_head_cash_text_x, g_status_y, g_text_buffer);
    sprintf(g_text_buffer, g_msg_dollars, bigint_to_string(player_get_cash(p)));
    draw_text(g_head_cash_x, g_status_y, g_text_buffer);
    if (cfg_maxrounds - g_round == 1)
        strcpy(g_text_buffer, g_msg_1_round_remains);
    else
        sprintf(g_text_buffer, g_msg_rounds_remain, long_to_string_commas(cfg_maxrounds - g_round));
    draw_text(g_head_rounds_x, g_status_y, g_text_buffer);
    set_draw_color(g_color_text);
    g_shop_category = 0;
    draw_text(g_field_left + 20, g_field_top + 2, g_shop_titles[g_shop_category]);
    shop_build_list(g_shop_category, p);
    w = shop_create_dialog();
    g_shop_category = 0;
    dialog_run(w, 0);
    (*g_fill_rect)(w->widgets[g_shop_slider]->x1 + w->x1 - 1,
                   w->y1 + w->widgets[g_shop_slider]->y1,
                   w->widgets[g_shop_slider]->x2 + w->x1 + 1,
                   w->y1 + w->widgets[g_shop_slider]->y2 + 2, g_color_panel);
    dialog_destroy(w);
    shop_erase_rows(g_shop_cursor);
    set_draw_color(g_color_panel);
    draw_text(g_field_left + 20, g_field_top + 2, g_shop_titles[g_shop_category]);
}

/* shop_refresh_list (1dbc:1f3d) */
void shop_refresh_list(Dialog *w)
{
    shop_erase_rows(g_shop_cursor);
    shop_build_list(g_shop_category, g_current_player);
    dialog_update_enabled(w);
}

/* shop_count_unaffordable (1dbc:1f9e) */
int shop_count_unaffordable(int row, int *first, int *new_row)
{
    int i, count, kept;

    *new_row = 0;
    count = 0;
    for (i = 0, kept = 0; i < g_shop_item_count; i++)
        if (player_get_cash(g_current_player) < g_weapons[g_shop_items[i]].price
            || (g_shop_items[i] == g_item_auto_defense
                && g_current_player->inventory[g_item_auto_defense] != 0)) {
            if (count == 0)
                *first = i;
            count++;
        } else if (i <= row) {
            *new_row = kept;
            kept++;
        }
    return count;
}

/* shop_remove_unaffordable (1dbc:20d0) */
int shop_remove_unaffordable(int row)
{
    int new_row, first;
    int i, j;

    if (shop_count_unaffordable(row + g_shop_first_item, &first, &new_row) == 0)
        return row;
    set_draw_color(g_color_panel);
    if (first < g_shop_first_item)
        shop_draw_rows(g_shop_first_item);
    else
        shop_draw_rows(first);
    for (i = first; i < g_shop_item_count; i++)
        if (player_get_cash(g_current_player) < g_weapons[g_shop_items[i]].price
            || (g_shop_items[i] == g_item_auto_defense
                && g_current_player->inventory[g_item_auto_defense] != 0)) {
            g_shop_item_count--;
            for (j = i; j < g_shop_item_count; j++)
                g_shop_items[j] = g_shop_items[j + 1];
            i--;
        }
    if (g_shop_item_count < g_shop_rows) {
        g_shop_first_item = 0;
        if (g_shop_can_scroll != 0) {
            g_shop_redraw_arrows = 1;
            g_shop_can_scroll = 0;
        }
    }
    new_row -= g_shop_first_item;
    while (new_row < 0) {
        new_row += g_shop_rows;
        g_shop_first_item -= g_shop_rows;
    }
    set_draw_color(g_color_text);
    shop_draw_rows(g_shop_first_item);
    return new_row;
}

/* shop_draw_rows (1dbc:2266) */
void shop_draw_rows(int from)
{
    int i;

    g_shop_last_item = (g_shop_item_count - g_shop_first_item > g_shop_rows
                        ? g_shop_first_item + g_shop_rows : g_shop_item_count) - 1;
    for (i = from; i <= g_shop_last_item; i++) {
        sprintf(g_text_buffer, "%d", g_current_player->inventory[g_shop_items[i]]);
        draw_text(g_shop_row[i - g_shop_first_item][0], g_shop_row[i - g_shop_first_item][1],
                  g_text_buffer);
        if (g_draw_color == g_color_panel)
            erase_item_icon(g_shop_row[i - g_shop_first_item][0] + 13,
                            g_shop_row[i - g_shop_first_item][1], g_shop_items[i]);
        else
            draw_item_icon_shaded(g_shop_row[i - g_shop_first_item][0] + 13,
                                  g_shop_row[i - g_shop_first_item][1], g_shop_items[i]);
        draw_text(g_shop_row[i - g_shop_first_item][0] + 27, g_shop_row[i - g_shop_first_item][1],
                  g_weapons[g_shop_items[i]].name);
        sprintf(g_text_buffer, "$%ld/%d", g_weapons[g_shop_items[i]].price,
                g_weapons[g_shop_items[i]].bundle);
        draw_text(g_shop_row[i - g_shop_first_item][0] + 115, g_shop_row[i - g_shop_first_item][1],
                  g_text_buffer);
    }
    return;
}

/* shop_erase_rows (1dbc:23f0) */
void shop_erase_rows(int row)
{
    int i;

    set_draw_color(g_color_panel);
    shop_draw_cursor(row);
    for (i = 0; i < g_shop_rows; i++)
        (*g_fill_rect)(g_shop_row[i][0] - 1, g_shop_row[i][1] - 1, g_shop_row[i][0] + 167,
                       g_shop_row[i][1] + 12, g_color_panel);
    return;
}

/* shop_draw_status_bar (1dbc:24ba) */
void shop_draw_status_bar()
{
    int i;

    if (cfg_status_bar == 0)
        return;
    if (g_shop_bars_new != 0) {
        g_bar_cash_text_x = 5;
        g_bar_cash_x = text_width(g_msg_cash_left) + g_bar_cash_text_x + 10;
        g_bar_interest_text_x = g_bar_cash_x + 72;
        g_bar_interest_x = text_width(g_msg_interest) + g_bar_interest_text_x + 10;
        g_shop_bars_new = 0;
    }
    set_draw_color(g_color_text);
    draw_text(g_bar_cash_text_x, g_status_y + 12, g_msg_cash_left);
    draw_text(g_bar_interest_text_x, g_status_y + 12, g_msg_interest);
    draw_sunken_frame(g_bar_cash_x - 1, g_status_y + 12, cfg_maxplayers * 6 + g_bar_cash_x,
                      g_status_y + 23);
    draw_sunken_frame(g_bar_interest_x - 1, g_status_y + 12,
                      cfg_maxplayers * 6 + g_bar_interest_x, g_status_y + 23);
    g_max_cash = g_max_interest = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (player_get_cash(&g_players[i]) > g_max_cash)
            g_max_cash = player_get_cash(&g_players[i]);
        if (player_get_interest(&g_players[i]) > g_max_interest)
            g_max_interest = player_get_interest(&g_players[i]);
    }
    for (i = 0; i < cfg_maxplayers; i++) {
        shop_draw_cash_bar(&g_players[i]);
        shop_draw_interest_bar(&g_players[i]);
    }
}

/* shop_draw_cash_bar (1dbc:277a) */
void shop_draw_cash_bar(Player *p)
{
    int height;

    if (cfg_status_bar != 0) {
        if (g_max_cash == 0)
            height = 0;
        else
            height = bigint_to_int(10 * player_get_cash(p) / g_max_cash);
        draw_small_bar(p->index * 6 + g_bar_cash_x, g_status_y + 13, height, p->color);
    }
    return;
}

/* shop_draw_interest_bar (1dbc:2938) */
void shop_draw_interest_bar(Player *p)
{
    int height;

    if (cfg_status_bar != 0) {
        if (g_max_interest == 0)
            height = 0;
        else
            height = bigint_to_int((player_get_interest(p) * 10) / g_max_interest);
        draw_small_bar(p->index * 6 + g_bar_interest_x, g_status_y + 13, height, p->color);
    }
    return;
}

/* shop_update_cash_bars (1dbc:2aee) */
void shop_update_cash_bars(Player *p)
{
    arbint most = 0;
    int i;

    if (cfg_status_bar != 0) {
        for (i = 0; i < cfg_maxplayers; i++)
            if (player_get_cash(&g_players[i]) > most)
                most = player_get_cash(&g_players[i]);
        if (most > g_max_cash) {
            g_max_cash = most;
            for (i = 0; i < cfg_maxplayers; i++)
                shop_draw_cash_bar(&g_players[i]);
        } else
            shop_draw_cash_bar(p);
    }
    return;
}

/* shop_static_init (1dbc:2c4e) and shop_static_exit (1dbc:2caa) are made by
 * the compiler. */
