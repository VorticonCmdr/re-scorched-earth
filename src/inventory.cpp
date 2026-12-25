/* inventory.cpp -- the Inventory window (Ghidra segment 4755).
 *
 *     BCC -c -ml -N -v -vi inventory.cpp
 *
 * C++: the frame around the cursor is drawn by an inline function.
 */
#include <stdio.h>

struct shield { int f[8]; };            /* 0x10 bytes */
struct player {
    char _p00[0x16];
    int  weapon;                        /* +0x16 */
    int  _p18;
    int  color;                         /* +0x1a */
    char _p1c[0x7e];
    int  guidance;                      /* +0x9a: item number */
    char _p9c[6];
    long max_power;                     /* +0xa2 */
    char _pa6[0x0c];
    int  *items;                        /* +0xb2: number owned of each item */
    char _pb6[0x10];
    struct shield *shield;              /* +0xc6 */
};
struct widget {
    char _p00[0x0e];
    int  value;                         /* +0x0e */
    char _p10[0x38];
    int  x1, y1, x2, y2;                /* +0x48 */
};
struct dialog {
    int  x1, y1, x2, y2;                /* +0x00 */
    char _p08[4];
    int  f0c;                           /* +0x0c */
    char _p0e[6];
    void (*on_draw)(dialog *w);         /* +0x14 */
    char _p18[8];
    widget *widgets[1];                 /* +0x20 */
};

extern player *g_current_player;        /* 0x5182 */
extern shield g_shield_types[];         /* 0x616c */
extern shield *g_current_shield;        /* 0xe1de */
extern int  g_item_count;               /* 0x1bb6 */
extern int  g_weapon_count;             /* 0xe4f0 */
extern int  g_item_parachute;           /* 0xd554 */
extern int  g_item_battery;             /* 0xd556 */
extern int  g_item_mag_deflector;       /* 0xd558 */
extern int  g_item_fuel_tank;           /* 0xd564 */
extern int  g_item_contact_trigger;     /* 0xd566 */
extern int  cfg_status_bar;             /* 0x5142 */
extern char *g_msg_inventory;           /* 0x22ac */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_draw_color;               /* 0x6e2a */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_vline)(int x, int y1, int y2, int color);       /* 0xef10 */

int  g_inventory_columns = 4;           /* 0x6482 */
int  g_inventory_items[100];            /* 0xed60: item number of each cell */
int  g_inventory_cursor_col;            /* 0xee28 */
int  g_inventory_cursor_row;            /* 0xee2a */
int  g_inventory_count;                 /* 0xee2c */
player *g_inventory_player;             /* 0xee2e */
int  g_inventory_mode;                  /* 0xee32: 1 = sell */

extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern void draw_item_icon(int x, int y, int item, int color);  /* 0x1f71:00c7 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern void show_item_description(player *p, int item, int f);  /* 0x1ff4:00ad */
extern void sell_item_dialog(player *p, int item);              /* 0x30f5:0350 */
extern void select_weapon(int weapon);                          /* 0x28b5:145b */
extern void cycle_shield();                                     /* 0x28b5:1505 */
extern void cycle_guidance();                                   /* 0x28b5:15a0 */
extern void use_battery(int f);                                 /* 0x17a8:13dd */
extern void toggle_parachute(int f);                            /* 0x17a8:11d5 */
extern void toggle_contact_trigger(int f);                      /* 0x17a8:0e45 */
extern int  player_fuel(player *p);                             /* 0x2a16:06e9 */
extern int  player_shield_percent(player *p);                   /* 0x2a16:121f */
extern void player_set_guidance(player *p, int item);           /* 0x2a16:14e9 */
extern void tank_move_panel();                                  /* 0x2667:0004 */
extern int  is_shield_item(int item);                           /* 0x3191:079c */
extern void shield_activate(player *p, shield *s, dialog *w);   /* 0x3191:0455 */
extern int  is_guidance_item(int item);                         /* 0x1e50:0ec1 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern int  pointer_get(int *x, int *y);                        /* 0x44e7:0533 */
extern dialog *dialog_create(int x1, int y1, int x2, int y2);   /* 0x3f19:00e2 */
extern void dialog_center(dialog *w, int x1, int y1, int x2, int y2);   /* 0x3f19:019c */
extern void dialog_destroy(dialog *w);                          /* 0x3f19:024c */
extern void dialog_restore_background(dialog *w);               /* 0x3f19:033b */
extern int  dialog_run(dialog *w, int f);                       /* 0x3f19:045d */
extern int  dialog_ok();                                        /* 0x3f19:17d0 */
extern int  dialog_add_label(dialog *w, int x, int y, char *text, int (*enabled)()); /* 0x3f19:2577 */
extern int  dialog_add_key(dialog *w, int key, int (*enabled)(), int value,
                           int (*on_press)(dialog *w, int i));  /* 0x3f19:2862 */
extern int  dialog_add_click_area(dialog *w, int x1, int y1, int x2, int y2,
                                  int (*on_click)(dialog *w, int x, int y));    /* 0x3f19:298b */
extern void dialog_center_widget(dialog *w, int i);             /* 0x3f19:2c62 */
void inventory_draw_cursor(dialog *w, int col, int row, int remove);
int inventory_use_item(dialog *w, int cell);

inline void draw_frame(int x1, int y1, int x2, int y2)
{
    (*g_hline)(x1, x2, y1, g_draw_color);
    (*g_vline)(x1, y1, y2, g_draw_color);
    (*g_hline)(x1, x2, y2, g_draw_color);
    (*g_vline)(x2, y1, y2, g_draw_color);
}

/* inventory_draw (4755:0001) */
void inventory_draw(dialog *w)
{
    int x, y;
    int i;

    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 2, g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 3, g_color_dark_edge);
    for (i = 1; i < g_inventory_columns; i++)
        (*g_vline)(i * 30 + w->x1 + 3, w->y1 + 24, w->y2 - 3, g_inventory_player->color);
    for (i = 0; (g_inventory_count - 1) / g_inventory_columns > i; i++)
        (*g_hline)(w->x1 + 4, w->x2 - 4, w->y1 + i * 15 + 38, g_inventory_player->color);
    set_draw_color(g_color_text);
    for (i = 0; i < g_inventory_count; i++) {
        x = (i % g_inventory_columns) * 30 + w->x1 + 6;
        y = w->y1 + (i / g_inventory_columns) * 15 + 25;
        sprintf(g_text_buffer, "%d", g_inventory_player->items[g_inventory_items[i]]);
        draw_text(x, y, g_text_buffer);
        draw_item_icon(x + 13, y, g_inventory_items[i], g_color_text);
    }
    inventory_draw_cursor(w, g_inventory_cursor_col, g_inventory_cursor_row, 0);
    return;
}

/* inventory_draw_cursor (4755:01c6) */
void inventory_draw_cursor(dialog *w, int col, int row, int remove)
{
    int x, y;

    x = col * 30 + w->x1 + 4;
    y = w->y1 + row * 15 + 24;
    if (remove != 0) {
        set_draw_color(g_color_panel);
        draw_frame(x, y, x + 28, y + 13);
    } else
        draw_sunken_frame(x, y, x + 28, y + 13);
}

/* inventory_key (4755:0283): the value of a key is minus its code */
int inventory_key(dialog *w, int i)
{
    int col, row;

    col = g_inventory_cursor_col;
    row = g_inventory_cursor_row;
    switch (-w->widgets[i]->value) {
    case 0x14b:                         /* left */
        col--;
        break;
    case 0x14d:                         /* right */
        col++;
        break;
    case 0x148:                         /* up */
        row--;
        break;
    case 0x150:                         /* down */
        row++;
        break;
    case 0x147:                         /* Home */
        col = 0;
        break;
    case 0x14f:                         /* End */
        col = g_inventory_columns - 1;
        break;
    case 0x149:                         /* PgUp */
        row = 0;
        break;
    case 0x151:                         /* PgDn */
        row = (g_inventory_count - 1) / g_inventory_columns;
        break;
    default:
        return inventory_use_item(w, row * g_inventory_columns + col);
    }
    if (col < 0)
        col = g_inventory_columns - 1;
    if (g_inventory_columns - 1 < col)
        col = 0;
    if (row < 0)
        row = (g_inventory_count - 1) / g_inventory_columns;
    if ((g_inventory_count - 1) / g_inventory_columns < row)
        row = 0;
    if (col != g_inventory_cursor_col || row != g_inventory_cursor_row) {
        inventory_draw_cursor(w, g_inventory_cursor_col, g_inventory_cursor_row, 1);
        g_inventory_cursor_col = col;
        g_inventory_cursor_row = row;
        inventory_draw_cursor(w, g_inventory_cursor_col, g_inventory_cursor_row, 0);
    }
    return 0;
}

int inventory_click(dialog *w, int x, int y);

/* inventory_panel (4755:0395) */
void inventory_panel(player *p, int mode)
{
    dialog *w, *w2, *w3;
    int i;

    g_inventory_player = p;
    g_inventory_mode = mode;
    g_inventory_count = 0;
    for (i = 0; i < g_item_count; i++)
        if (p->items[i] > 0 || (i == g_item_fuel_tank && player_fuel(p) > 0))
            g_inventory_items[g_inventory_count++] = i;
    if (g_inventory_count > 36)
        g_inventory_columns = 7;
    else if (g_inventory_count > 25)
        g_inventory_columns = 6;
    else if (g_inventory_count > 16)
        g_inventory_columns = 5;
    else
        g_inventory_columns = 4;
    g_inventory_cursor_col = g_inventory_cursor_row = 0;
    if (mode == 0)
        for (i = 0; i < g_inventory_count; i++)
            if (g_inventory_items[i] == p->weapon) {
                g_inventory_cursor_col = i % g_inventory_columns;
                g_inventory_cursor_row = i / g_inventory_columns;
                break;
            }
    w = dialog_create(0, 0, g_inventory_columns * 30 + 6,
                      ((g_inventory_count - 1) / g_inventory_columns + 1) * 15 + 25);
    w2 = w;
    w2->on_draw = inventory_draw;
    w3 = w;
    w3->f0c = 1;
    dialog_add_label(w, 0, 5, g_msg_inventory, dialog_ok);
    dialog_add_key(w, 0x148, dialog_ok, -0x148, inventory_key);
    dialog_add_key(w, 0x150, dialog_ok, -0x150, inventory_key);
    dialog_add_key(w, 0x14b, dialog_ok, -0x14b, inventory_key);
    dialog_add_key(w, 0x14d, dialog_ok, -0x14d, inventory_key);
    dialog_add_key(w, 0x147, dialog_ok, -0x147, inventory_key);
    dialog_add_key(w, 0x14f, dialog_ok, -0x14f, inventory_key);
    dialog_add_key(w, 0x149, dialog_ok, -0x149, inventory_key);
    dialog_add_key(w, 0x151, dialog_ok, -0x151, inventory_key);
    dialog_add_key(w, ' ', dialog_ok, -' ', inventory_key);
    dialog_add_key(w, 13, dialog_ok, -13, inventory_key);
    dialog_center_widget(w, 0);
    dialog_center(w, g_field_left, g_field_top, g_field_right, g_field_bottom);
    dialog_add_click_area(w, 3, 23, g_inventory_columns * 30 + 3,
                          ((g_inventory_count - 1) / g_inventory_columns + 1) * 15 + 25,
                          inventory_click);
    dialog_run(w, 1);
    dialog_destroy(w);
    return;
}

/* inventory_click (4755:06b5) */
int inventory_click(dialog *w, int x, int y)
{
    int cell, buttons, unused;
    int col, row;

    buttons = pointer_get(&unused, &unused);
    if (buttons != 1)
        buttons = 2;
    col = (x - (g_inventory_columns - 1)) / 30;
    if (col < 0)
        col = 0;
    if (g_inventory_columns - 1 < col)
        col = g_inventory_columns - 1;
    row = (y - 24) / 15;
    if (row < 0)
        row = 0;
    if ((g_inventory_count - 1) / g_inventory_columns < row)
        row = (g_inventory_count - 1) / g_inventory_columns;
    cell = g_inventory_columns * row + col;
    if (col != g_inventory_cursor_col || row != g_inventory_cursor_row) {
        inventory_draw_cursor(w, g_inventory_cursor_col, g_inventory_cursor_row, 1);
        g_inventory_cursor_col = col;
        g_inventory_cursor_row = row;
        inventory_draw_cursor(w, g_inventory_cursor_col, g_inventory_cursor_row, 0);
    }
    if (cell >= g_inventory_count) {
        beep(200, 40);
        return 0;
    }
    if (buttons == 2) {
        show_item_description(g_inventory_player, g_inventory_items[cell], 0);
        return 0;
    }
    return inventory_use_item(w, cell);
}

/* inventory_use_item (4755:07db): 2 = the window has to close */
int inventory_use_item(dialog *w, int cell)
{
    if (cell >= g_inventory_count) {
        beep(200, 40);
        return 0;
    }
    if (g_inventory_mode == 1) {
        if (g_inventory_items[cell] == 0 || g_inventory_player->items[g_inventory_items[cell]] == 0)
            beep(200, 40);
        else {
            int old, x, y;

            old = g_inventory_player->items[g_inventory_items[cell]];
            sell_item_dialog(g_inventory_player, g_inventory_items[cell]);
            if (g_inventory_player->items[g_inventory_items[cell]] != old) {
                x = (cell % g_inventory_columns) * 30 + w->x1 + 6;
                y = w->y1 + (cell / g_inventory_columns) * 15 + 25;
                set_draw_color(g_color_panel);
                sprintf(g_text_buffer, "%d", old);
                draw_text(x, y, g_text_buffer);
                if (g_inventory_player->items[g_inventory_items[cell]] != 0) {
                    set_draw_color(g_color_text);
                    sprintf(g_text_buffer, "%d",
                            g_inventory_player->items[g_inventory_items[cell]]);
                    draw_text(x, y, g_text_buffer);
                } else
                    draw_item_icon(x + 13, y, g_inventory_items[cell], g_color_panel);
            }
        }
    } else {
        if (g_inventory_player->items[g_inventory_items[cell]] == 0
            && g_inventory_items[cell] != g_item_fuel_tank) {
            beep(200, 40);
            return 0;
        }
        if (g_inventory_items[cell] < g_weapon_count)
            select_weapon(g_inventory_items[cell]);
        else if (g_inventory_items[cell] == g_item_battery) {
            if (g_current_player->max_power != 100)
                use_battery(1);
            else
                beep(200, 40);
        } else if (g_inventory_items[cell] == g_item_parachute)
            toggle_parachute(1);
        else if (g_inventory_items[cell] == g_item_fuel_tank
                 && player_fuel(g_inventory_player) > 0) {
            dialog_restore_background(w);
            tank_move_panel();
            return 2;
        } else if (is_shield_item(g_inventory_items[cell])) {
            shield *old, *s;

            s = g_shield_types + g_inventory_items[cell] - g_item_mag_deflector + 1;
            old = g_current_player->shield;
            if (player_shield_percent(g_current_player) != 100 || old != s) {
                if (cfg_status_bar != 0) {
                    while (g_current_shield != s)
                        cycle_shield();
                } else
                    g_current_shield = s;
                shield_activate(g_current_player, g_current_shield, w);
            } else
                beep(200, 40);
        } else if (is_guidance_item(g_inventory_items[cell])) {
            if (cfg_status_bar != 0) {
                while (g_current_player->guidance != g_inventory_items[cell])
                    cycle_guidance();
            } else
                player_set_guidance(g_current_player, g_inventory_items[cell]);
        } else if (g_inventory_items[cell] == g_item_contact_trigger)
            toggle_contact_trigger(1);
        else
            beep(200, 40);
    }
    return 0;
}
