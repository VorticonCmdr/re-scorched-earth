/* dialog.cpp -- the windows and their widgets: labels, buttons, spinners,
 * choices, text fields, check boxes, sliders and radio buttons (Ghidra
 * segment 4f19).
 *
 *     BCC -c -ml -v -vi -a- dialog.cpp     (-N OFF: no stack check; -a OFF: the
 *                                           jump tables are not padded)
 */
#include <ctype.h>
#include <dos.h>
#include <conio.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"

extern int  g_leave_game;               /* 0x50f6 */
extern int  g_box_edge_rows;            /* 0x6e28 */
extern int  g_draw_color;               /* 0x6e2a */
extern int  g_use_joystick;             /* 0x6e42 */
extern int  g_mark_hotkeys;             /* 0x70e2 */
extern long g_timer_ticks;              /* 0xee78 */
extern int  g_color_cursor;             /* 0xef20 */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_color_shadow_edge;        /* 0xef32 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_screen_right;             /* 0xef3e */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_vline)(int x, int y1, int y2, int color);       /* 0xef10 */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

extern void draw_raised_box(int x, int y, int width, int height, int color);    /* 0x3dab:000b */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern void ui_draw_disc(int x, int y, int radius, int color);  /* 0x3dcc:036b */
extern char *long_to_string_commas(long n);                     /* 0x3e50:00f0 */
extern void debug_printf(char *fmt, ...);                       /* 0x3e60:000d */
extern void exit_graphics();                                    /* 0x3ea1:0198 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern char *save_screen_area(int x1, int y1, int x2, int y2);  /* 0x3ed0:000d */
extern void restore_screen_area(char *area);                    /* 0x3ed0:01f4 */
extern char *string_new_copy(const char *s);                         /* 0x3f15:000e */
extern int  pointer_is_visible();                               /* 0x44e7:0117 */
extern void pointer_show();                                     /* 0x44e7:0147 */
extern void pointer_hide();                                     /* 0x44e7:01c5 */
extern void pointer_update();                                   /* 0x44e7:0213 */
extern void pointer_track();                                    /* 0x44e7:03f9 */
extern int  pointer_get(int *x, int *y);                        /* 0x44e7:0533 */
extern void pointer_set_pos(int x, int y);                      /* 0x44e7:0575 */
extern void set_vga_color(int n, int red, int green, int blue); /* 0x456b:0005 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void draw_text(int x, int y, char *fmt, ...);            /* 0x4589:0684 */
extern int  text_width(const char *s);                               /* 0x4589:0b87 */
extern int  key_to_scancode(int key);                           /* 0x465a:0003 */
extern int  scancode_to_char(int code, int shift);              /* 0x465a:0013 */

void dialog_open(Dialog *w);
void widget_draw(Dialog *w, int i);
void draw_check_mark(int x, int y, int color);
void radio_draw_dot(Dialog *w, int i, int on);
void slider_drag(Dialog *w, int i, int x);
int  slider_next_stop(Dialog *w, int i);
char *text_field_edit(Dialog *w, int x, int y, int length, int (*allowed)(int key));
void widget_move_x(Dialog *w, int i, int d);
int  radio_option_at(Dialog *w, int i, int x, int y);
int  radio_find_hotkey(Dialog *w, int i, int key);
void dialog_drag(Dialog *w);
void draw_key_name(int x, int y, int key);
int  key_field_read(Dialog *w, int i);
void slider_draw_knob(int x, int y);
void slider_erase_knob_edge(int x, int y, int step);
int  menu_get_key_dos();
int  bios_shift_flags();

/* lower case form, without accents, of each character of code page 437 */
unsigned char g_hotkey_table[256] = {   /* 0x6ee8 */
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x21, 0x22, 0x23,
    0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b,
    0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
    0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73,
    0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b,
    0x6c, 0x6d, 0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77,
    0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f, 0x63, 0x75, 0x65, 0x61,
    0x61, 0x61, 0x61, 0x63, 0x65, 0x65, 0x65, 0x69, 0x69, 0x69, 0x61, 0x61,
    0x65, 0x91, 0x61, 0x6f, 0x6f, 0x6f, 0x75, 0x75, 0x79, 0x6f, 0x75, 0x9b,
    0x6c, 0x9d, 0x9e, 0x9f, 0x61, 0x69, 0x6f, 0x75, 0x6e, 0x6e, 0xa6, 0xa7,
    0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0xe0, 0xe1, 0xe2, 0xe3,
    0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee, 0xef,
    0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20,
};
int  g_dialog_skip_save = 0;            /* 0x6fe8 */
Dialog *g_next_dialog = 0;              /* 0x6fea */
int  g_next_dialog_redraw = 0;          /* 0x6fee */
int  g_dialog_pushed_key = 0;           /* 0x6ff0 */
int  g_radio_outer_radius = 5;          /* 0x6ff2 */
int  g_radio_inner_radius = 3;          /* 0x6ff4 */
int  (*g_menu_get_key)() = menu_get_key_dos;    /* 0x6ff6 */

int  g_menu_input_was_mouse;            /* 0xf054 */
int  (*g_raw_key_fn)();                 /* 0xf056 */
char g_menu_text_buffer[256];           /* 0xf05a */
char g_text_edit_buffer[100];           /* 0xf15a */
char *g_drag_saved[4];                  /* 0xf1be */

/* menu_fatal_error (4f19:000c) */
void menu_fatal_error(char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsprintf(g_menu_text_buffer, fmt, ap);
    exit_graphics();
    puts(g_menu_text_buffer);
    exit(1);
}

/* spinner_format_value (4f19:004c) */
char *spinner_format_value(Dialog *w, int i)
{
    if (w->widgets[i]->decimals == 0)
        strcpy(g_menu_text_buffer, long_to_string_commas(w->widgets[i]->number));
    else
        sprintf(g_menu_text_buffer, "%.*lf", w->widgets[i]->decimals, w->widgets[i]->number);
    return g_menu_text_buffer;
}

/* dialog_create (4f19:00e2) */
Dialog *dialog_create(int x1, int y1, int x2, int y2)
{
    Dialog *w;

    w = new Dialog;
    w->x1 = x1;
    w->x2 = x2;
    w->y1 = y1;
    w->y2 = y2;
    w->count = 0;
    w->background = 0;
    w->after_action = 0;
    w->on_draw = 0;
    w->on_idle = 0;
    w->f0a = 0;
    w->f0c = 0;
    w->f0e = 1;
    memset(w->borrowed, 0, sizeof(w->borrowed));
    return w;
}

/* dialog_center (4f19:019c) */
void dialog_center(Dialog *w, int x1, int y1, int x2, int y2)
{
    int dx, dy;

    dx = x2 - x1 - (w->x2 - w->x1);
    dy = y2 - y1 - (w->y2 - w->y1);
    dx >>= 1;
    dy >>= 1;
    while (x1 + dx + (w->x2 - w->x1) >= x2 && dx + x1 > 0)
        dx--;
    w->x2 = x1 + dx + (w->x2 - w->x1);
    w->y2 = y1 + dy + (w->y2 - w->y1);
    w->x1 = x1 + dx;
    w->y1 = y1 + dy;
}

/* dialog_destroy (4f19:024c) */
void dialog_destroy(Dialog *w)
{
    int i;

    delete w->background;
    for (i = 0; i < w->count; i++) {
        if (w->borrowed[i] != 0)
            continue;
        switch (w->widgets[i]->kind) {
        case 4:
            delete[] w->widgets[i]->text;
            delete[] w->widgets[i]->label;
            break;
        case 8:
            delete[] w->widgets[i]->hotkeys;
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 5:
            delete[] w->widgets[i]->label;
            break;
        }
        delete w->widgets[i];
    }
    delete w;
}

/* dialog_restore_background (4f19:033b) */
void dialog_restore_background(Dialog *w)
{
    if (w->background != 0) {
        restore_screen_area(w->background);
        w->background = 0;
    }
}

/* dialog_reopen (4f19:036f) */
void dialog_reopen(Dialog *w)
{
    pointer_hide();
    dialog_restore_background(w);
    pointer_show();
    g_dialog_skip_save = 0;
    dialog_open(w);
}

/* dialog_redraw_parts (4f19:039f) */
void dialog_redraw_parts(Dialog *w, int parts)
{
    int i;

    if ((parts & 1) && w->f0e != 0)
        draw_raised_box(w->x1, w->y1, w->x2 - w->x1, w->y2 - w->y1, g_color_panel);
    if (parts & 2)
        for (i = 0; i < w->count; i++) {
            w->widgets[i]->enabled = (*w->widgets[i]->is_enabled)();
            widget_draw(w, i);
        }
    if ((parts & 4) && w->on_draw != 0)
        (*w->on_draw)(w);
    return;
}

/* dialog_run (4f19:045d) */
void dialog_run(Dialog *w, int mode)
{
    int key, x, y, result, buttons, hit, dir, key_down, visible;
    long start;
    int i;

    visible = pointer_is_visible();
    if ((*g_menu_get_key)() != 0)
        key_down = 1;
    else
        key_down = 0;
    if (visible != 0)
        pointer_hide();
    if (mode == 1)
        g_dialog_skip_save = 0;
    else
        g_dialog_skip_save = 1;
    dialog_open(w);
    if ((*g_menu_get_key)() == 0)
        key_down = 0;
    g_dialog_skip_save = 0;
    pointer_show();
    while (pointer_get(0, 0) != 0)
        ;
    if (key_down != 0)
        while ((*g_menu_get_key)() != 0)
            ;
    for (;;) {
        key = 0;
        hit = -1;
        do {
            if (w->on_idle != 0 && (*w->on_idle)() != 0)
                goto done;
            if (g_leave_game != 0)
                goto done;
            pointer_update();
            if (g_dialog_pushed_key != 0) {
                key = g_dialog_pushed_key;
                g_dialog_pushed_key = 0;
            } else {
                key = (*g_menu_get_key)();
                if (key < 128 && isupper(key))
                    key = tolower(key);
            }
            if (key != 0)
                g_menu_input_was_mouse = 0;
            if (key == 0 && (buttons = pointer_get(&x, &y)) != 0) {
                g_menu_input_was_mouse = 1;
                if ((w->x1 > x || w->x2 < x || w->y1 > y || w->y2 < y) && w->f0a == 0)
                    hit = -2;
                x -= w->x1;
                y -= w->y1;
                if (x >= 0 && x <= 11)
                    dialog_drag(w);
                for (i = 0; i < w->count; i++)
                    if (w->widgets[i]->enabled != 0 && w->widgets[i]->x1 <= x && w->widgets[i]->x2 >= x
                        && w->widgets[i]->y1 <= y && w->widgets[i]->y2 >= y) {
                        hit = i;
                        if (buttons & 1)
                            dir = -1;
                        else
                            dir = 1;
                        break;
                    }
                if (hit >= 0 && w->widgets[hit]->kind == 8) {
                    key = radio_option_at(w, hit, x, y);
                    if (key == -1)
                        hit = -1;
                }
            } else if (key != 0) {
                if (bios_shift_flags() & 8)
                    dir = -1;
                else
                    dir = 1;
                if (key == 27 && w->f0a == 0)
                    hit = -2;
                for (i = 0; i < w->count; i++) {
                    if (w->widgets[i]->enabled == 0)
                        continue;
                    if (w->widgets[i]->hotkey == key) {
                        if (w->widgets[i]->kind == 9) {
                            if (w->widgets[i]->value >= 0)
                                hit = w->widgets[i]->value;
                            else
                                hit = i;
                        } else
                            hit = i;
                        break;
                    }
                    if (w->widgets[i]->kind == 8) {
                        int j;

                        for (j = 0; j < w->widgets[i]->high; j++)
                            if (w->widgets[i]->hotkeys[j] == key) {
                                hit = i;
                                break;
                            }
                        if (hit != -1)
                            break;
                    }
                }
                if (hit >= 0 && w->widgets[hit]->kind == 6)
                    x = slider_next_stop(w, hit);
            }
        } while (hit == -1);
        if (hit == -2)
            break;
        i = hit;
        result = 0;
        switch (w->widgets[i]->kind) {
        case 0:
            if (w->widgets[i]->on_press != 0) {
                pointer_hide();
                result = (*w->widgets[i]->on_press)(w, i);
                pointer_show();
                while ((*g_menu_get_key)() != 0)
                    ;
                while (pointer_get(0, 0) != 0)
                    ;
            }
            break;
        case 1:
            pointer_hide();
            start = g_timer_ticks;
            (*g_fill_rect)(w->widgets[i]->x1 + w->x1, w->y1 + w->widgets[i]->y1, w->widgets[i]->x2 + w->x1, w->y1 + w->widgets[i]->y2,
                           g_color_panel);
            draw_sunken_frame(w->widgets[i]->x1 + w->x1, w->y1 + w->widgets[i]->y1, w->widgets[i]->x2 + w->x1, w->y1 + w->widgets[i]->y2);
            set_draw_color(g_color_black);
            if (w->widgets[i]->label != 0) {
                g_mark_hotkeys = 0;
                set_draw_color(g_color_text);
                draw_text(w->widgets[i]->x1 + w->x1 + 7, w->widgets[i]->y1 + w->y1 + g_box_edge_rows + 2, w->widgets[i]->label);
                g_mark_hotkeys = 1;
            }
            result = (*w->widgets[i]->on_press)(w, i);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            if (result != 2 && g_next_dialog == 0) {
                pointer_hide();
                widget_draw(w, i);
                pointer_show();
            }
            break;
        case 2: {
            int x, y;

            x = w->widgets[i]->x1 + w->x1;
            y = w->widgets[i]->y1 + w->y1 + 11;
            pointer_hide();
            if (dir == 1) {
                (*g_hline)(x, x + 6, y - 6, g_color_light_edge);
                (*g_put_pixel)(x, y - 7, g_color_dark_edge);
                (*g_put_pixel)(x + 1, y - 8, g_color_dark_edge);
                (*g_put_pixel)(x + 2, y - 9, g_color_dark_edge);
                (*g_put_pixel)(x + 3, y - 10, g_color_dark_edge);
                (*g_put_pixel)(x + 4, y - 9, g_color_white);
                (*g_put_pixel)(x + 5, y - 8, g_color_white);
                (*g_put_pixel)(x + 6, y - 7, g_color_white);
                w->widgets[i]->number += w->widgets[i]->step;
                if (w->widgets[i]->number > w->widgets[i]->high)
                    w->widgets[i]->number = w->widgets[i]->low;
            } else {
                (*g_hline)(x, x + 6, y - 4, g_color_shadow_edge);
                (*g_put_pixel)(x, y - 3, g_color_dark_edge);
                (*g_put_pixel)(x + 1, y - 2, g_color_dark_edge);
                (*g_put_pixel)(x + 2, y - 1, g_color_dark_edge);
                (*g_put_pixel)(x + 3, y, g_color_white);
                (*g_put_pixel)(x + 4, y - 1, g_color_white);
                (*g_put_pixel)(x + 5, y - 2, g_color_white);
                (*g_put_pixel)(x + 6, y - 3, g_color_white);
                w->widgets[i]->number -= w->widgets[i]->step;
                if (w->widgets[i]->number < w->widgets[i]->low)
                    w->widgets[i]->number = w->widgets[i]->high;
            }
            (*g_fill_rect)(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->x2 + w->x1,
                           w->widgets[i]->y1 + w->y1 + 11, g_color_panel);
            set_draw_color(g_color_text);
            draw_text(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, spinner_format_value(w, i));
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            pointer_hide();
            widget_draw(w, i);
            pointer_show();
            break;
        }
        case 7:
            pointer_hide();
            result = (*w->widgets[i]->on_click)(w, x, y);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        case 9:
            pointer_hide();
            result = (*w->widgets[i]->on_press)(w, i);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        case 3: {
            int x, y;

            x = w->widgets[i]->x1 + w->x1;
            y = w->widgets[i]->y1 + w->y1 + 11;
            pointer_hide();
            if (dir == 1) {
                (*g_hline)(x, x + 6, y - 6, g_color_light_edge);
                (*g_put_pixel)(x, y - 7, g_color_dark_edge);
                (*g_put_pixel)(x + 1, y - 8, g_color_dark_edge);
                (*g_put_pixel)(x + 2, y - 9, g_color_dark_edge);
                (*g_put_pixel)(x + 3, y - 10, g_color_dark_edge);
                (*g_put_pixel)(x + 4, y - 9, g_color_white);
                (*g_put_pixel)(x + 5, y - 8, g_color_white);
                (*g_put_pixel)(x + 6, y - 7, g_color_white);
                w->widgets[i]->value++;
                if (w->widgets[i]->value >= w->widgets[i]->high)
                    w->widgets[i]->value = 0;
            } else {
                (*g_hline)(x, x + 6, y - 4, g_color_shadow_edge);
                (*g_put_pixel)(x, y - 3, g_color_dark_edge);
                (*g_put_pixel)(x + 1, y - 2, g_color_dark_edge);
                (*g_put_pixel)(x + 2, y - 1, g_color_dark_edge);
                (*g_put_pixel)(x + 3, y, g_color_white);
                (*g_put_pixel)(x + 4, y - 1, g_color_white);
                (*g_put_pixel)(x + 5, y - 2, g_color_white);
                (*g_put_pixel)(x + 6, y - 3, g_color_white);
                w->widgets[i]->value--;
                if (w->widgets[i]->value < 0)
                    w->widgets[i]->value = w->widgets[i]->high - 1;
            }
            (*g_fill_rect)(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->x2 + w->x1,
                           w->widgets[i]->y1 + w->y1 + 11, g_color_panel);
            set_draw_color(g_color_text);
            draw_text(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->names[w->widgets[i]->value]);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            pointer_hide();
            widget_draw(w, i);
            pointer_show();
            break;
        }
        case 5:
            pointer_hide();
            w->widgets[i]->value ^= 1;
            draw_check_mark(w->widgets[i]->text_x + w->x1 + 5, w->y1 + w->widgets[i]->y1 + 10,
                            w->widgets[i]->value != 0 ? g_color_black : g_color_panel);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        case 4: {
            char *s;

            pointer_hide();
            set_draw_color(g_color_panel);
            draw_text(w->widgets[i]->text_x + w->x1 + 2, w->widgets[i]->y1 + w->y1, w->widgets[i]->text);
            s = text_field_edit(w, w->widgets[i]->text_x + w->x1 + 2, w->y1 + w->widgets[i]->y1, w->widgets[i]->value, w->widgets[i]->allowed);
            if (s != 0)
                strcpy(w->widgets[i]->text, s);
            else {
                set_draw_color(g_color_text);
                draw_text(w->widgets[i]->text_x + w->x1 + 2, w->widgets[i]->y1 + w->y1, w->widgets[i]->text);
            }
            pointer_show();
            break;
        }
        case 10: {
            int code, more;

            more = 1;
            pointer_hide();
            i--;
            do {
                i++;
                set_draw_color(g_color_panel);
                draw_key_name(w->widgets[i]->x1 + w->x1 + 2, w->widgets[i]->y1 + w->y1, w->widgets[i]->value);
                code = key_field_read(w, i);
                if (code != -1)
                    w->widgets[i]->value = code;
                else
                    more = 0;
                set_draw_color(g_color_text);
                draw_key_name(w->widgets[i]->x1 + w->x1 + 2, w->widgets[i]->y1 + w->y1, w->widgets[i]->value);
            } while (more != 0 && w->count > i + 1 && w->widgets[i + 1]->kind == 10);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        }
        case 6:
            pointer_hide();
            slider_drag(w, i, x);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        case 8:
            pointer_hide();
            radio_draw_dot(w, i, 0);
            w->widgets[i]->value = radio_find_hotkey(w, i, key);
            radio_draw_dot(w, i, 1);
            pointer_show();
            while ((*g_menu_get_key)() != 0)
                ;
            while (pointer_get(0, 0) != 0)
                ;
            break;
        }
        if (result != 0)
            break;
        if (w->after_action != 0) {
            result = (*w->after_action)(w);
            if (result != 0)
                break;
        }
        if (g_next_dialog != 0) {
            if (g_next_dialog_redraw != 0) {
                g_next_dialog->background = w->background;
                w->background = 0;
                w = g_next_dialog;
                pointer_hide();
                dialog_redraw_parts(w, 7);
                pointer_show();
            } else {
                g_next_dialog->background = w->background;
                w->background = 0;
                w = g_next_dialog;
            }
            g_next_dialog = 0;
            g_next_dialog_redraw = 0;
        }
    }
done:
    pointer_hide();
    if (mode != 0)
        dialog_restore_background(w);
    if (visible != 0)
        pointer_show();
}

/* dialog_ok (4f19:17d0) */
int dialog_ok()
{
    return 1;
}

/* dialog_open (4f19:17da) */
void dialog_open(Dialog *w)
{
    int i;

    if (g_dialog_skip_save == 0)
        w->background = save_screen_area(w->x1, w->y1, w->x2, w->y2);
    else
        w->background = 0;
    if (w->f0e != 0)
        draw_raised_box(w->x1, w->y1, w->x2 - w->x1, w->y2 - w->y1, g_color_panel);
    for (i = 0; i < w->count; i++) {
        w->widgets[i]->enabled = (*w->widgets[i]->is_enabled)();
        widget_draw(w, i);
    }
    if (w->on_draw != 0)
        (*w->on_draw)(w);
}

/* draw_check_mark (4f19:18c5) */
void draw_check_mark(int x, int y, int color)
{
    y -= 2;
    (*g_put_pixel)(x, y, color);
    (*g_put_pixel)(x - 1, y - 1, color);
    (*g_put_pixel)(x + 1, y - 1, color);
    (*g_put_pixel)(x - 2, y - 2, color);
    (*g_put_pixel)(x + 2, y - 2, color);
    (*g_put_pixel)(x + 3, y - 3, color);
    (*g_put_pixel)(x + 4, y - 4, color);
    return;
}

/* widget_draw (4f19:1951) */
void widget_draw(Dialog *w, int i)
{
    int j, x, y;

    switch (w->widgets[i]->kind) {
    case 0:
        if (w->widgets[i]->enabled != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_text(w->widgets[i]->x1 + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
        break;
    case 1:
        draw_raised_box(w->widgets[i]->x1 + w->x1, w->y1 + w->widgets[i]->y1, w->widgets[i]->x2 - w->widgets[i]->x1, w->widgets[i]->y2 - w->widgets[i]->y1,
                        g_color_panel);
        if (w->widgets[i]->label != 0) {
            if (w->widgets[i]->enabled != 0)
                set_draw_color(g_color_text);
            else {
                set_draw_color(g_color_light_edge);
                draw_text(w->widgets[i]->x1 + w->x1 + 6, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
                set_draw_color(g_color_disabled);
            }
            draw_text(w->widgets[i]->x1 + w->x1 + 5, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
        }
        break;
    case 2:
        x = w->widgets[i]->x1 + w->x1;
        y = w->widgets[i]->y1 + w->y1 + 11;
        if (w->widgets[i]->enabled != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_text(w->widgets[i]->x1 + w->x1 + 8, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
        draw_text(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, spinner_format_value(w, i));
        (*g_hline)(x, x + 6, y - 6, g_color_shadow_edge);
        (*g_put_pixel)(x, y - 7, g_color_white);
        (*g_put_pixel)(x + 1, y - 8, g_color_white);
        (*g_put_pixel)(x + 2, y - 9, g_color_white);
        (*g_put_pixel)(x + 3, y - 10, g_color_white);
        (*g_put_pixel)(x + 4, y - 9, g_color_dark_edge);
        (*g_put_pixel)(x + 5, y - 8, g_color_dark_edge);
        (*g_put_pixel)(x + 6, y - 7, g_color_dark_edge);
        (*g_hline)(x, x + 6, y - 4, g_color_light_edge);
        (*g_put_pixel)(x, y - 3, g_color_white);
        (*g_put_pixel)(x + 1, y - 2, g_color_white);
        (*g_put_pixel)(x + 2, y - 1, g_color_white);
        (*g_put_pixel)(x + 3, y, g_color_dark_edge);
        (*g_put_pixel)(x + 4, y - 1, g_color_dark_edge);
        (*g_put_pixel)(x + 5, y - 2, g_color_dark_edge);
        (*g_put_pixel)(x + 6, y - 3, g_color_dark_edge);
        break;
    case 3:
        x = w->widgets[i]->x1 + w->x1;
        y = w->widgets[i]->y1 + w->y1 + 11;
        if (w->widgets[i]->enabled != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_text(w->widgets[i]->x1 + w->x1 + 8, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
        draw_text(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->names[w->widgets[i]->value]);
        (*g_hline)(x, x + 6, y - 6, g_color_shadow_edge);
        (*g_put_pixel)(x, y - 7, g_color_white);
        (*g_put_pixel)(x + 1, y - 8, g_color_white);
        (*g_put_pixel)(x + 2, y - 9, g_color_white);
        (*g_put_pixel)(x + 3, y - 10, g_color_white);
        (*g_put_pixel)(x + 4, y - 9, g_color_dark_edge);
        (*g_put_pixel)(x + 5, y - 8, g_color_dark_edge);
        (*g_put_pixel)(x + 6, y - 7, g_color_dark_edge);
        (*g_hline)(x, x + 6, y - 4, g_color_light_edge);
        (*g_put_pixel)(x, y - 3, g_color_white);
        (*g_put_pixel)(x + 1, y - 2, g_color_white);
        (*g_put_pixel)(x + 2, y - 1, g_color_white);
        (*g_put_pixel)(x + 3, y, g_color_dark_edge);
        (*g_put_pixel)(x + 4, y - 1, g_color_dark_edge);
        (*g_put_pixel)(x + 5, y - 2, g_color_dark_edge);
        (*g_put_pixel)(x + 6, y - 3, g_color_dark_edge);
        break;
    case 5:
        if (w->widgets[i]->enabled != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_text(w->widgets[i]->x1 + w->x1 + 8, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
        draw_sunken_frame(w->widgets[i]->text_x + w->x1, w->y1 + w->widgets[i]->y1, w->widgets[i]->text_x + w->x1 + 11,
                          w->y1 + w->widgets[i]->y1 + 11);
        if (w->widgets[i]->value != 0)
            draw_check_mark(w->widgets[i]->text_x + w->x1 + 5, w->y1 + w->widgets[i]->y1 + 10, g_color_black);
        break;
    case 4:
        if (w->widgets[i]->enabled != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        if (w->widgets[i]->label != 0)
            draw_text(w->widgets[i]->x1 + w->x1 + 8, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
        draw_sunken_frame(w->widgets[i]->text_x + w->x1, w->y1 + w->widgets[i]->y1 - 1, w->widgets[i]->x2 + w->x1, w->y1 + w->widgets[i]->y2);
        draw_text(w->widgets[i]->text_x + w->x1 + 2, w->widgets[i]->y1 + w->y1, w->widgets[i]->text);
        break;
    case 10:
        if (w->widgets[i]->enabled != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_sunken_frame(w->widgets[i]->x1 + w->x1, w->y1 + w->widgets[i]->y1, w->widgets[i]->x2 + w->x1, w->y1 + w->widgets[i]->y2);
        draw_key_name(w->widgets[i]->x1 + w->x1 + 2, w->widgets[i]->y1 + w->y1, w->widgets[i]->value);
        break;
    case 6:
        draw_sunken_frame(w->widgets[i]->x1 + w->x1, w->y1 + w->widgets[i]->y2 - 4, w->widgets[i]->x2 + w->x1, w->y1 + w->widgets[i]->y2);
        slider_draw_knob(w->widgets[i]->positions[w->widgets[i]->value] + w->x1, w->y1 + w->widgets[i]->y2 - 7);
        break;
    case 8:
        set_draw_color(g_color_text);
        for (j = 0; j < w->widgets[i]->high; j++) {
            draw_text(w->widgets[i]->positions[j * 2] + w->x1 + 10, w->widgets[i]->positions[j * 2 + 1] + w->y1,
                      w->widgets[i]->names[j]);
            x = w->widgets[i]->positions[j * 2] + w->x1 + 5;
            y = w->widgets[i]->positions[j * 2 + 1] + w->y1 + 5;
            ui_draw_disc(x, y, g_radio_outer_radius, g_color_black);
            ui_draw_disc(x, y, g_radio_inner_radius, g_color_disabled);
        }
        radio_draw_dot(w, i, 1);
        break;
    default:
        break;
    }
}

/* radio_draw_dot (4f19:24a1) */
void radio_draw_dot(Dialog *w, int i, int on)
{
    int n, x, y;

    n = w->widgets[i]->value;
    x = w->widgets[i]->positions[n * 2] + w->x1 + 5;
    y = w->widgets[i]->positions[n * 2 + 1] + w->y1 + 5;
    ui_draw_disc(x, y, g_radio_inner_radius, on != 0 ? g_color_white : g_color_disabled);
}

/* label_hotkey (4f19:2535) */
int label_hotkey(char *label)
{
    unsigned char *p;
    int c;

    p = (unsigned char *)strchr(label, '~');
    if (p != 0) {
        c = p[1];
        c = g_hotkey_table[c];
    } else
        c = ' ';
    return c;
}

/* dialog_add_label (4f19:2577) */
int dialog_add_label(Dialog *w, int x, int y, const char *text, Enabled enabled)
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 0;
    w->widgets[w->count]->hotkey = 0;
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->x2 = text_width(text) + x;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->y2 = y + 11;
    w->widgets[w->count]->label = string_new_copy(text);
    w->widgets[w->count]->on_press = 0;
    w->count++;
    return w->count - 1;
}

/* dialog_add_action_label (4f19:26c2) */
int dialog_add_action_label(Dialog *w, int x, int y, char *text, Enabled enabled, int value,
                            Action on_press)
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 0;
    w->widgets[w->count]->hotkey = label_hotkey(text);
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->x2 = text_width(text) + x;
    w->widgets[w->count]->text_x = w->widgets[w->count]->x2;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->y2 = y + 11;
    w->widgets[w->count]->label = string_new_copy(text);
    w->widgets[w->count]->on_press = (int (*)(Dialog *, int))on_press;
    w->count++;
    return w->count - 1;
}

/* dialog_add_key (4f19:2862) */
int dialog_add_key(Dialog *w, int key, Enabled enabled, int value, Action on_press)
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 9;
    w->widgets[w->count]->hotkey = key;
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->x1 = 1;
    w->widgets[w->count]->y1 = 1;
    w->widgets[w->count]->x2 = 0;
    w->widgets[w->count]->y2 = 0;
    w->widgets[w->count]->on_press = (int (*)(Dialog *, int))on_press;
    w->count++;
    return w->count - 1;
}

/* dialog_add_click_area (4f19:298b) */
int dialog_add_click_area(Dialog *w, int x1, int y1, int x2, int y2,
                          int (*on_click)(Dialog *w, int x, int y))
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 7;
    w->widgets[w->count]->hotkey = 0;
    w->widgets[w->count]->is_enabled = dialog_ok;
    w->widgets[w->count]->x1 = x1;
    w->widgets[w->count]->y1 = y1;
    w->widgets[w->count]->x2 = x2;
    w->widgets[w->count]->y2 = y2;
    w->widgets[w->count]->on_click = on_click;
    w->count++;
    return w->count - 1;
}

/* dialog_add_button (4f19:2a9b) */
int dialog_add_button(Dialog *w, int x, int y, int cx, int cy, char *text, Enabled enabled,
                      int value, Action on_press)
{
    y -= g_box_edge_rows;
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 1;
    w->widgets[w->count]->hotkey = label_hotkey(text);
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->f10 = 0;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->y1 = y;
    if (cx == -1)
        cx = text_width(text) + 12;
    w->widgets[w->count]->x2 = x + cx - 1;
    if (cy == -1)
        cy = g_screen_bottom < 300 ? 17 : 19;
    w->widgets[w->count]->y2 = y + cy - 1;
    w->widgets[w->count]->label = text != 0 ? string_new_copy(text) : 0;
    w->widgets[w->count]->on_press = (int (*)(Dialog *, int))on_press;
    w->count++;
    return w->count - 1;
}

/* dialog_center_widget (4f19:2c62) */
void dialog_center_widget(Dialog *w, int i)
{
    int width, x;

    width = w->widgets[i]->x2 - w->widgets[i]->x1;
    x = (w->x2 - w->x1 + 1 - width) >> 1;
    widget_move_x(w, i, x - w->widgets[i]->x1);
    return;
}

/* dialog_add_spinner (4f19:2cd1) */
int dialog_add_spinner(Dialog *w, int x, int y, char *label, Enabled enabled, double value,
                       double low, double high, double step, int decimals)
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 2;
    w->widgets[w->count]->hotkey = label_hotkey(label);
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->f10 = 0;
    w->widgets[w->count]->number = value;
    w->widgets[w->count]->high = high;
    w->widgets[w->count]->low = low;
    w->widgets[w->count]->step = step;
    w->widgets[w->count]->decimals = decimals;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->text_x = text_width(label) + x + 10;
    if (decimals == 0)
        strcpy(g_menu_text_buffer, long_to_string_commas(high));
    else
        sprintf(g_menu_text_buffer, "%.*lf", decimals, high);
    w->widgets[w->count]->x2 = text_width(g_menu_text_buffer) + w->widgets[w->count]->text_x + 5;
    w->widgets[w->count]->y2 = y + 11;
    w->widgets[w->count]->label = string_new_copy(label);
    w->count++;
    return w->count - 1;
}

/* dialog_add_checkbox (4f19:2f39) */
int dialog_add_checkbox(Dialog *w, int x, int y, char *label, Enabled enabled, int value)
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 5;
    w->widgets[w->count]->hotkey = label_hotkey(label);
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->text_x = text_width(label) + x + 10;
    w->widgets[w->count]->x2 = w->widgets[w->count]->text_x + 12;
    w->widgets[w->count]->y2 = y + 11;
    w->widgets[w->count]->label = string_new_copy(label);
    w->count++;
    return w->count - 1;
}

/* dialog_add_text_field (4f19:30be) */
int dialog_add_text_field(Dialog *w, int x, int y, char *label, Enabled enabled, char *text,
                          int (*allowed)(int key), int length)
{
    if (label == 0)
        label = "";
    if (strlen(text) > length)
        exit(1);
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 4;
    w->widgets[w->count]->hotkey = label_hotkey(label);
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->allowed = allowed;
    w->widgets[w->count]->value = length;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->y1 = y;
    if (strlen(label) == 0)
        w->widgets[w->count]->text_x = x;
    else
        w->widgets[w->count]->text_x = text_width(label) + x + 10;
    w->widgets[w->count]->x2 = (text_width("W") + 1) * length + w->widgets[w->count]->text_x + 3;
    w->widgets[w->count]->text = new char[length + 1];
    if (text == 0)
        w->widgets[w->count]->text[0] = 0;
    else
        strcpy(w->widgets[w->count]->text, text);
    w->widgets[w->count]->y2 = y + 12;
    w->widgets[w->count]->label = string_new_copy(label);
    w->count++;
    return w->count - 1;
}

/* dialog_add_key_field (4f19:333b) */
int dialog_add_key_field(Dialog *w, int x, int y, Enabled enabled, int key,
                         int (*allowed)(int key))
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 10;
    w->widgets[w->count]->hotkey = 0;
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->allowed = allowed;
    w->widgets[w->count]->value = key;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->x2 = text_width(" ") + w->widgets[w->count]->x1 + 3;
    w->widgets[w->count]->y2 = y + 12;
    w->count++;
    return w->count - 1;
}

/* choice_max_width (4f19:348c) */
int choice_max_width(Dialog *w, int i)
{
    int j, n, most;

    most = 0;
    for (j = 0; j < w->widgets[i]->high; j++) {
        n = text_width(w->widgets[i]->names[j]);
        if (n > most)
            most = n;
    }
    return most;
}

/* dialog_add_choice (4f19:34ff) */
int dialog_add_choice(Dialog *w, int x, int y, char *label, Enabled enabled, int value,
                      int count, char **names)
{
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 3;
    w->widgets[w->count]->hotkey = label_hotkey(label);
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->high = count;
    w->widgets[w->count]->names = names;
    w->widgets[w->count]->x1 = x;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->text_x = text_width(label) + x + 10;
    w->widgets[w->count]->x2 = choice_max_width(w, w->count) + w->widgets[w->count]->text_x;
    w->widgets[w->count]->y2 = y + 11;
    w->widgets[w->count]->label = string_new_copy(label);
    w->count++;
    return w->count - 1;
}

/* dialog_fit_size (4f19:36db) */
void dialog_fit_size(Dialog *w, int margin)
{
    int i, right, bottom;

    right = bottom = 0;
    for (i = 0; i < w->count; i++) {
        if (w->widgets[i]->kind == 9)
            continue;
        if (w->widgets[i]->x2 > right)
            right = w->widgets[i]->x2;
        if (w->widgets[i]->y2 > bottom)
            bottom = w->widgets[i]->y2;
    }
    w->x2 = w->x1 + right + margin;
    w->y2 = w->y1 + bottom + margin;
}

/* dialog_copy_rect (4f19:3781) */
void dialog_copy_rect(Dialog *w, Dialog *src)
{
    w->x1 = src->x1;
    w->x2 = src->x2;
    w->y1 = src->y1;
    w->y2 = src->y2;
}

/* dialog_update_enabled (4f19:37bc) */
void dialog_update_enabled(Dialog *w)
{
    int i, on;

    for (i = 0; i < w->count; i++) {
        on = (*w->widgets[i]->is_enabled)();
        if (w->widgets[i]->enabled != on) {
            w->widgets[i]->enabled = on;
            widget_draw(w, i);
        }
    }
    return;
}

/* dialog_align_text_fields (4f19:381d) */
void dialog_align_text_fields(Dialog *w)
{
    int i, right;

    right = 0;
    for (i = 0; i < w->count; i++)
        if (w->widgets[i]->kind == 4 && w->widgets[i]->x2 > right)
            right = w->widgets[i]->x2;
    for (i = 0; i < w->count; i++)
        if (w->widgets[i]->kind == 4)
            w->widgets[i]->x2 = right;
}

/* dialog_align_right_column (4f19:38a0) */
void dialog_align_right_column(Dialog *w)
{
    int i, right, d;

    right = 0;
    for (i = 0; i < w->count; i++)
        if ((w->widgets[i]->kind == 5 || w->widgets[i]->kind == 4) && w->widgets[i]->x2 > right)
            right = w->widgets[i]->x2;
    for (i = 0; i < w->count; i++)
        if (w->widgets[i]->kind == 5) {
            d = right - w->widgets[i]->x2;
            w->widgets[i]->x2 = right;
            w->widgets[i]->text_x += d;
        } else if (w->widgets[i]->kind == 4) {
            d = right - w->widgets[i]->x2;
            w->widgets[i]->x2 = right;
            w->widgets[i]->text_x += d;
        }
}

/* dialog_align_buttons (4f19:39b5) */
void dialog_align_buttons(Dialog *w)
{
    int i, left, right;

    left = w->x2 - w->x1;
    right = 0;
    for (i = 0; i < w->count; i++)
        if (w->widgets[i]->kind == 1) {
            if (w->widgets[i]->x2 > right)
                right = w->widgets[i]->x2;
            if (w->widgets[i]->x1 < left)
                left = w->widgets[i]->x1;
        }
    for (i = 0; i < w->count; i++)
        if (w->widgets[i]->kind == 1) {
            w->widgets[i]->x2 = right;
            w->widgets[i]->x1 = left;
        }
}

/* dialog_add_radio (4f19:3a81) */
int dialog_add_radio(Dialog *w, int count, int *positions, char **names, Enabled enabled,
                     int value)
{
    int j, left, top, right, bottom;

    if (g_screen_bottom < 210) {
        g_radio_outer_radius = 3;
        g_radio_inner_radius = 2;
    }
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->hotkeys = new int[count];
    for (j = 0; j < count; j++)
        w->widgets[w->count]->hotkeys[j] = label_hotkey(names[j]);
    w->widgets[w->count]->kind = 8;
    w->widgets[w->count]->hotkey = 0;
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->high = count;
    w->widgets[w->count]->positions = positions;
    w->widgets[w->count]->names = names;
    left = positions[0];
    top = positions[1];
    right = text_width(names[0]) + positions[0] + 10;
    bottom = positions[1] + 11;
    for (j = 1; j < count; j++) {
        if (positions[j * 2] < left)
            left = positions[j * 2];
        if (text_width(names[j]) + positions[j * 2] + 10 > right)
            right = text_width(names[j]) + positions[j * 2] + 10;
        if (positions[j * 2 + 1] < top)
            top = positions[j * 2 + 1];
        if (positions[j * 2 + 1] + 11 > bottom)
            bottom = positions[j * 2 + 1] + 11;
    }
    w->widgets[w->count]->x1 = left;
    w->widgets[w->count]->y1 = top;
    w->widgets[w->count]->x2 = right;
    w->widgets[w->count]->y2 = bottom;
    w->count++;
    return w->count - 1;
}

/* dialog_center_widget_exact (4f19:3d91) */
void dialog_center_widget_exact(Dialog *w, int i)
{
    int d;

    d = w->x2 - w->x1 - (w->widgets[i]->x2 - w->widgets[i]->x1);
    d = (d >> 1) - w->widgets[i]->x1;
    widget_move_x(w, i, d);
}

/* dialog_add_slider (4f19:3dfa) */
int dialog_add_slider(Dialog *w, int count, int *positions, int y, Enabled enabled, int value,
                      char *label)
{
    if (value < 0 || value >= count)
        debug_printf("Bad arg to MenuSlider: %d (0..%d)", value, count - 1);
    w->widgets[w->count] = new Widget;
    w->widgets[w->count]->kind = 6;
    if (label != 0)
        w->widgets[w->count]->hotkey = label_hotkey(label);
    else
        w->widgets[w->count]->hotkey = 0;
    w->widgets[w->count]->is_enabled = enabled;
    w->widgets[w->count]->value = value;
    w->widgets[w->count]->high = count;
    w->widgets[w->count]->positions = positions;
    w->widgets[w->count]->x1 = positions[0] - 5;
    w->widgets[w->count]->y1 = y;
    w->widgets[w->count]->x2 = positions[count - 1] + 5;
    w->widgets[w->count]->y2 = y + 7;
    w->count++;
    return w->count - 1;
}

/* slider_animate_knob (4f19:3fb1) */
void slider_animate_knob(int from, int to, int y)
{
    int step;

    if (from == to)
        return;
    if (from < to)
        step = 1;
    else
        step = -1;
    while (from != to) {
        from += step;
        slider_draw_knob(from, y);
        slider_erase_knob_edge(from - step, y, -step);
    }
    return;
}

/* slider_drag (4f19:3ffd) */
void slider_drag(Dialog *w, int i, int x)
{
    int from, j, best, best_d;

    from = w->widgets[i]->positions[w->widgets[i]->value] + w->x1;
    x += w->x1;
    do {
        if (w->widgets[i]->x1 + w->x1 + 3 > x)
            x = w->widgets[i]->x1 + w->x1 + 3;
        else if (w->widgets[i]->x2 + w->x1 - 3 < x)
            x = w->widgets[i]->x2 + w->x1 - 3;
        slider_animate_knob(from, x, w->y1 + w->widgets[i]->y2 - 7);
        from = x;
        pointer_track();
        if (w->on_idle != 0)
            (*w->on_idle)();
    } while (pointer_get(&x, &j) != 0);
    from -= w->x1;
    best = w->widgets[i]->value;
    best_d = w->widgets[i]->positions[best] - from;
    if (best_d < 0)
        best_d = -best_d;
    for (j = 0; j < (int)w->widgets[i]->high; j++) {
        int d;

        if (w->widgets[i]->positions[(int)(w->widgets[i]->high + j)] == 1) {
            d = w->widgets[i]->positions[j] - from;
            if (d < 0)
                d = -d;
            if (d < best_d) {
                best_d = d;
                best = j;
            }
        }
    }
    w->widgets[i]->value = best;
    slider_animate_knob(w->x1 + from, w->widgets[i]->positions[best] + w->x1, w->y1 + w->widgets[i]->y2 - 7);
    if (g_menu_input_was_mouse == 1)
        pointer_set_pos(w->x1 + from, w->y1 + w->widgets[i]->y2 - 7);
    return;
}

/* slider_next_stop (4f19:42c9) */
int slider_next_stop(Dialog *w, int i)
{
    int n;

    n = w->widgets[i]->value + 1;
    if (n >= w->widgets[i]->high)
        n = 0;
    while (w->widgets[i]->value != n) {
        if (w->widgets[i]->positions[(int)(w->widgets[i]->high + n)] != 0)
            break;
        if (++n >= w->widgets[i]->high)
            n = 0;
    }
    return w->widgets[i]->positions[n];
}

/* text_field_edit (4f19:43c2) */
char *text_field_edit(Dialog *w, int x, int y, int length, int (*allowed)(int key))
{
    int key, px, cursor_x, blink, period, n;

    n = 0;
    blink = 0;
    if (g_use_joystick != 0)
        period = 25;
    else
        period = 250;
    if (length > 99)
        length = 99;
    cursor_x = x;
    set_draw_color(g_color_text);
    set_vga_color(g_color_cursor, 10, 10, 10);
    while ((*g_menu_get_key)() != 0)
        ;
    for (;;) {
        (*g_vline)(cursor_x, y + 1, y + 10, g_color_cursor);
        pointer_show();
        while ((key = (*g_menu_get_key)()) == 0) {
            pointer_update();
            key = pointer_get(&px, &px);
            if (key != 0) {
                pointer_hide();
                (*g_vline)(cursor_x, y + 1, y + 10, g_color_panel);
                if (key & 2) {
                    set_draw_color(g_color_panel);
                    draw_text(x, y, g_text_edit_buffer);
                    return 0;
                }
                if (n == 0)
                    return 0;
                return g_text_edit_buffer;
            }
            if (w->on_idle != 0)
                (*w->on_idle)();
            if (++blink == 1)
                set_vga_color(g_color_cursor, 10, 10, 10);
            else if (blink == period)
                set_vga_color(g_color_cursor, 45, 45, 45);
            else if (period * 2 <= blink)
                blink = 0;
            if (g_leave_game != 0) {
                pointer_hide();
                return 0;
            }
        }
        pointer_hide();
        (*g_vline)(cursor_x, y + 1, y + 10, g_color_panel);
        if (key == 13) {
            while ((*g_menu_get_key)() != 0)
                ;
            if (n == 0)
                return 0;
            else
                return g_text_edit_buffer;
        } else if ((*allowed)(key) != 0) {
            if (n < length) {
                g_text_edit_buffer[n++] = key;
                g_text_edit_buffer[n] = 0;
                draw_text(x, y, g_text_edit_buffer);
                cursor_x = text_width(g_text_edit_buffer) + x + 1;
            } else
                beep(200, 40);
            while ((*g_menu_get_key)() != 0)
                ;
        } else if (key == 8) {
            if (n > 0) {
                set_draw_color(g_color_panel);
                draw_text(x, y, g_text_edit_buffer);
                set_draw_color(g_color_text);
                g_text_edit_buffer[--n] = 0;
                draw_text(x, y, g_text_edit_buffer);
                cursor_x = text_width(g_text_edit_buffer) + x + 1;
            }
            while ((*g_menu_get_key)() != 0)
                ;
        } else if (key == 27) {
            set_draw_color(g_color_panel);
            draw_text(x, y, g_text_edit_buffer);
            while ((*g_menu_get_key)() != 0)
                ;
            return 0;
        } else {
            beep(200, 40);
            while ((*g_menu_get_key)() != 0)
                ;
        }
    }
}

/* dialog_switch_to (4f19:466b) */
void dialog_switch_to(Dialog *w)
{
    g_next_dialog = w;
}

/* dialog_switch_to_redraw (4f19:467d) */
void dialog_switch_to_redraw(Dialog *w)
{
    g_next_dialog = w;
    g_next_dialog_redraw = 1;
}

/* dialog_borrow_widget (4f19:4695) */
int dialog_borrow_widget(Dialog *w, Dialog *src, int i)
{
    if (w->count != i)
        exit(1);
    w->widgets[i] = src->widgets[i];
    w->borrowed[i] = 1;
    w->count++;
    return i;
}

/* widget_move_x (4f19:46f1) */
void widget_move_x(Dialog *w, int i, int d)
{
    int j;

    if (w->widgets[i]->kind == 9)
        return;
    w->widgets[i]->x1 += d;
    w->widgets[i]->x2 += d;
    w->widgets[i]->text_x += d;
    if (w->widgets[i]->kind == 6)
        for (j = 0; j < w->widgets[i]->high; j++)
            w->widgets[i]->positions[j] += d;
    if (w->widgets[i]->kind == 8)
        for (j = 0; j < w->widgets[i]->high; j++)
            w->widgets[i]->positions[j * 2] += d;
}

/* dialog_spread_widgets (4f19:4808) */
void dialog_spread_widgets(Dialog *w, int *list, int count)
{
    int j, d, x, gap, edge;

    d = w->x2 - w->x1;
    for (j = 0; j < count; j++)
        d -= w->widgets[list[j]]->x2 - w->widgets[list[j]]->x1;
    gap = d / (count + 1);
    edge = d - (count + 1) * gap;
    edge >>= 1;
    x = gap + edge;
    for (j = 0; j < count; j++) {
        d = x - w->widgets[list[j]]->x1;
        widget_move_x(w, list[j], d);
        x += w->widgets[list[j]]->x2 - w->widgets[list[j]]->x1 + gap;
    }
}

/* radio_option_at (4f19:490e) */
int radio_option_at(Dialog *w, int i, int x, int y)
{
    int j;

    for (j = 0; j < w->widgets[i]->high; j++)
        if (w->widgets[i]->positions[j * 2] <= x && text_width(w->widgets[i]->names[j]) + w->widgets[i]->positions[j * 2] + 10 >= x
            && w->widgets[i]->positions[j * 2 + 1] <= y && w->widgets[i]->positions[j * 2 + 1] + 11 >= y)
            return w->widgets[i]->hotkeys[j];
    return -1;
}

/* radio_find_hotkey (4f19:4a2a) */
int radio_find_hotkey(Dialog *w, int i, int key)
{
    int j;

    for (j = 0; j < w->widgets[i]->high; j++)
        if (w->widgets[i]->hotkeys[j] == key)
            return j;
    return w->widgets[i]->value;
}

inline void draw_box(int x1, int y1, int x2, int y2)
{
    (*g_hline)(x1, x2, y1, g_draw_color);
    (*g_vline)(x1, y1, y2, g_draw_color);
    (*g_hline)(x1, x2, y2, g_draw_color);
    (*g_vline)(x2, y1, y2, g_draw_color);
}

/* drag_outline_draw (4f19:4a99) */
void drag_outline_draw(int x1, int y1, int x2, int y2)
{
    g_drag_saved[0] = save_screen_area(x1, y1, x1 + 1, y2);
    g_drag_saved[1] = save_screen_area(x2 - 1, y1, x2, y2);
    g_drag_saved[2] = save_screen_area(x1, y1, x2, y1 + 1);
    g_drag_saved[3] = save_screen_area(x1, y2 - 1, x2, y2);
    draw_box(x1, y1, x2, y2);
    draw_box(x1 + 1, y1 + 1, x2 - 1, y2 - 1);
}

/* drag_outline_erase (4f19:4bdb) */
void drag_outline_erase()
{
    restore_screen_area(g_drag_saved[0]);
    restore_screen_area(g_drag_saved[1]);
    restore_screen_area(g_drag_saved[2]);
    restore_screen_area(g_drag_saved[3]);
}

/* dialog_drag (4f19:4c20) */
void dialog_drag(Dialog *w)
{
    int x, y, new_x, new_y, dx, dy;

    if (w->f0c != 0)
        return;
    set_draw_color(g_color_white);
    x = w->x1;
    y = w->y1;
    dx = w->x2 - w->x1;
    dy = w->y2 - w->y1;
    pointer_hide();
    dialog_restore_background(w);
    drag_outline_draw(x, y, x + dx, y + dy);
    while (pointer_get(&new_x, &new_y) != 0) {
        pointer_track();
        if (new_x < 0)
            new_x = 0;
        if (new_y < 0)
            new_y = 0;
        if (new_x + dx > g_screen_right)
            new_x = g_screen_right - dx;
        if (new_y + dy > g_screen_bottom)
            new_y = g_screen_bottom - dy;
        if (new_x != x || new_y != y) {
            drag_outline_erase();
            drag_outline_draw(new_x, new_y, new_x + dx, new_y + dy);
            x = new_x;
            y = new_y;
        }
    }
    drag_outline_erase();
    w->x1 = x;
    w->y1 = y;
    w->x2 = x + dx;
    w->y2 = y + dy;
    dialog_open(w);
    while ((*g_menu_get_key)() != 0)
        ;
    pointer_show();
}

/* dialog_push_key (4f19:4d6a) */
void dialog_push_key(int key)
{
    g_dialog_pushed_key = key;
}

/* draw_key_name (4f19:4d75) */
void draw_key_name(int x, int y, int key)
{
    int c;

    switch (key) {
    case 0:
        break;
    case 0x4b:                          /* left */
        (*g_hline)(x, x + 5, y + 5, g_color_text);
        (*g_put_pixel)(x + 1, y + 6, g_color_text);
        (*g_put_pixel)(x + 1, y + 4, g_color_text);
        break;
    case 0x4d:                          /* right */
        (*g_hline)(x, x + 5, y + 5, g_color_text);
        (*g_put_pixel)(x + 4, y + 6, g_color_text);
        (*g_put_pixel)(x + 4, y + 4, g_color_text);
        break;
    case 0x0f:                          /* tab */
        (*g_hline)(x, x + 5, y + 5, g_color_text);
        (*g_put_pixel)(x + 4, y + 6, g_color_text);
        (*g_put_pixel)(x + 4, y + 4, g_color_text);
        (*g_put_pixel)(x, y + 6, g_color_text);
        (*g_put_pixel)(x, y + 4, g_color_text);
        break;
    case 0x48:                          /* up */
        (*g_vline)(x + 2, y + 2, y + 7, g_color_text);
        (*g_put_pixel)(x + 1, y + 3, g_color_text);
        (*g_put_pixel)(x + 3, y + 3, g_color_text);
        break;
    case 0x50:                          /* down */
        (*g_vline)(x + 2, y + 2, y + 7, g_color_text);
        (*g_put_pixel)(x + 1, y + 6, g_color_text);
        (*g_put_pixel)(x + 3, y + 6, g_color_text);
        break;
    case 0x1c:                          /* enter */
        (*g_hline)(x, x + 4, y + 5, g_color_text);
        (*g_vline)(x + 4, y + 5, y + 8, g_color_text);
        (*g_put_pixel)(x + 3, y + 7, g_color_text);
        (*g_put_pixel)(x + 5, y + 7, g_color_text);
        break;
    default:
        c = scancode_to_char(key, 0);
        if (c == 0) {
            (*g_hline)(x + 1, x + 3, y + 4, g_color_text);
            (*g_hline)(x + 1, x + 3, y + 6, g_color_text);
            (*g_put_pixel)(x + 1, y + 5, g_color_text);
            (*g_put_pixel)(x + 3, y + 5, g_color_text);
        } else
            draw_text(x, y, "%c", c);
        break;
    }
}

/* key_field_read (4f19:4fcb) */
int key_field_read(Dialog *w, int i)
{
    int px, blink, key;

    blink = 0;
    set_vga_color(g_color_cursor, 10, 10, 10);
    while ((*g_menu_get_key)() != 0)
        ;
    while (pointer_get(0, 0) != 0)
        ;
    (*g_fill_rect)(w->widgets[i]->x1 + w->x1 + 1, w->y1 + w->widgets[i]->y1 + 1, w->widgets[i]->x2 + w->x1 - 1,
                   w->y1 + w->widgets[i]->y2 - 1, g_color_cursor);
    pointer_show();
    for (;;) {
        pointer_update();
        key = pointer_get(&px, &px);
        if (key != 0) {
            pointer_hide();
            (*g_fill_rect)(w->widgets[i]->x1 + w->x1 + 1, w->y1 + w->widgets[i]->y1 + 1, w->widgets[i]->x2 + w->x1 - 1,
                           w->y1 + w->widgets[i]->y2 - 1, g_color_panel);
            return -1;
        }
        if (w->on_idle != 0)
            (*w->on_idle)();
        if (++blink == 1)
            set_vga_color(g_color_cursor, 10, 10, 10);
        else if (blink == 250)
            set_vga_color(g_color_cursor, 45, 45, 45);
        else if (blink == 499)
            blink = 0;
        if (g_raw_key_fn != 0) {
            key = (*g_raw_key_fn)();
            if (key >= 128)
                key = 0;
        } else
            key = key_to_scancode((*g_menu_get_key)());
        if (key != 0) {
            if ((*w->widgets[i]->allowed)(key) != 0) {
                pointer_hide();
                (*g_fill_rect)(w->widgets[i]->x1 + w->x1 + 1, w->y1 + w->widgets[i]->y1 + 1, w->widgets[i]->x2 + w->x1 - 1,
                               w->y1 + w->widgets[i]->y2 - 1, g_color_panel);
                return key;
            }
            beep(200, 40);
            while ((*g_menu_get_key)() != 0)
                ;
        }
    }
}

/* dialog_dim_others (4f19:5260) */
void dialog_dim_others(Dialog *w, int button, int dim)
{
    int i;

    for (i = 0; i < w->count; i++) {
        if (button == i)
            continue;
        if (w->widgets[i]->enabled == 0)
            continue;
        switch (w->widgets[i]->kind) {
        case 1:
            if (dim == 1) {
                set_draw_color(g_color_panel);
                draw_text(w->widgets[i]->x1 + w->x1 + 5, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
                set_draw_color(g_color_light_edge);
                draw_text(w->widgets[i]->x1 + w->x1 + 6, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
                set_draw_color(g_color_disabled);
                draw_text(w->widgets[i]->x1 + w->x1 + 5, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
            } else {
                set_draw_color(g_color_panel);
                draw_text(w->widgets[i]->x1 + w->x1 + 6, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
                set_draw_color(g_color_panel);
                draw_text(w->widgets[i]->x1 + w->x1 + 5, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
                set_draw_color(g_color_text);
                draw_text(w->widgets[i]->x1 + w->x1 + 5, w->widgets[i]->y1 + w->y1 + g_box_edge_rows, w->widgets[i]->label);
            }
            break;
        case 2:
            if (dim == 0)
                set_draw_color(g_color_text);
            else
                set_draw_color(g_color_disabled);
            draw_text(w->widgets[i]->x1 + w->x1 + 8, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
            break;
        }
    }
}

/* slider_draw_knob (4f19:5524) */
void slider_draw_knob(int x, int y)
{
    set_draw_color(g_color_panel);
    (*g_put_pixel)(x, y + 1, g_draw_color);
    (*g_put_pixel)(x - 1, y + 2, g_draw_color);
    (*g_put_pixel)(x, y + 2, g_draw_color);
    (*g_put_pixel)(x + 1, y + 2, g_draw_color);
    (*g_put_pixel)(x - 1, y + 3, g_draw_color);
    (*g_put_pixel)(x, y + 3, g_draw_color);
    (*g_put_pixel)(x + 1, y + 3, g_draw_color);
    (*g_put_pixel)(x - 1, y + 4, g_draw_color);
    (*g_put_pixel)(x, y + 4, g_draw_color);
    (*g_put_pixel)(x + 1, y + 4, g_draw_color);
    (*g_put_pixel)(x - 1, y + 5, g_draw_color);
    (*g_put_pixel)(x, y + 5, g_draw_color);
    (*g_put_pixel)(x + 1, y + 5, g_draw_color);
    (*g_put_pixel)(x - 1, y + 6, g_draw_color);
    (*g_put_pixel)(x, y + 6, g_draw_color);
    (*g_put_pixel)(x + 1, y + 6, g_draw_color);
    (*g_put_pixel)(x - 1, y + 7, g_draw_color);
    (*g_put_pixel)(x, y + 7, g_draw_color);
    (*g_put_pixel)(x + 1, y + 7, g_draw_color);
    set_draw_color(g_color_white);
    (*g_put_pixel)(x, y, g_draw_color);
    (*g_put_pixel)(x - 1, y + 1, g_draw_color);
    (*g_put_pixel)(x - 2, y + 2, g_draw_color);
    (*g_put_pixel)(x - 2, y + 3, g_draw_color);
    (*g_put_pixel)(x - 2, y + 4, g_draw_color);
    (*g_put_pixel)(x - 2, y + 5, g_draw_color);
    (*g_put_pixel)(x - 2, y + 6, g_draw_color);
    (*g_put_pixel)(x - 2, y + 7, g_draw_color);
    (*g_put_pixel)(x - 2, y + 8, g_draw_color);
    set_draw_color(g_color_shadow_edge);
    (*g_put_pixel)(x - 1, y + 8, g_draw_color);
    (*g_put_pixel)(x, y + 8, g_draw_color);
    (*g_put_pixel)(x + 1, y + 8, g_draw_color);
    (*g_put_pixel)(x + 2, y + 8, g_draw_color);
    set_draw_color(g_color_dark_edge);
    (*g_put_pixel)(x + 1, y + 1, g_draw_color);
    (*g_put_pixel)(x + 2, y + 2, g_draw_color);
    (*g_put_pixel)(x + 2, y + 3, g_draw_color);
    (*g_put_pixel)(x + 2, y + 4, g_draw_color);
    (*g_put_pixel)(x + 2, y + 5, g_draw_color);
    (*g_put_pixel)(x + 2, y + 6, g_draw_color);
    (*g_put_pixel)(x + 2, y + 7, g_draw_color);
    return;
}

/* slider_erase_knob_edge (4f19:5824) */
void slider_erase_knob_edge(int x, int y, int step)
{
    set_draw_color(g_color_panel);
    (*g_put_pixel)(x, y, g_draw_color);
    x += step;
    (*g_put_pixel)(x, y + 1, g_draw_color);
    x += step;
    (*g_put_pixel)(x, y + 2, g_draw_color);
    (*g_put_pixel)(x, y + 4, g_draw_color);
    (*g_put_pixel)(x, y + 5, g_draw_color);
    (*g_put_pixel)(x, y + 6, g_draw_color);
    (*g_put_pixel)(x, y + 8, g_draw_color);
    set_draw_color(g_color_light_edge);
    (*g_put_pixel)(x, y + 7, g_draw_color);
    set_draw_color(g_color_shadow_edge);
    (*g_put_pixel)(x, y + 3, g_draw_color);
    return;
}

/* spinner_step (4f19:58e6) */
void spinner_step(Dialog *w, int i, int dir)
{
    int x, y;

    x = w->widgets[i]->x1 + w->x1;
    y = w->widgets[i]->y1 + w->y1 + 11;
    if (dir == 1) {
        (*g_hline)(x, x + 6, y - 6, g_color_light_edge);
        (*g_put_pixel)(x, y - 7, g_color_dark_edge);
        (*g_put_pixel)(x + 1, y - 8, g_color_dark_edge);
        (*g_put_pixel)(x + 2, y - 9, g_color_dark_edge);
        (*g_put_pixel)(x + 3, y - 10, g_color_dark_edge);
        (*g_put_pixel)(x + 4, y - 9, g_color_white);
        (*g_put_pixel)(x + 5, y - 8, g_color_white);
        (*g_put_pixel)(x + 6, y - 7, g_color_white);
        w->widgets[i]->number += w->widgets[i]->step;
        if (w->widgets[i]->number > w->widgets[i]->high)
            w->widgets[i]->number = w->widgets[i]->low;
    } else {
        (*g_hline)(x, x + 6, y - 4, g_color_shadow_edge);
        (*g_put_pixel)(x, y - 3, g_color_dark_edge);
        (*g_put_pixel)(x + 1, y - 2, g_color_dark_edge);
        (*g_put_pixel)(x + 2, y - 1, g_color_dark_edge);
        (*g_put_pixel)(x + 3, y, g_color_white);
        (*g_put_pixel)(x + 4, y - 1, g_color_white);
        (*g_put_pixel)(x + 5, y - 2, g_color_white);
        (*g_put_pixel)(x + 6, y - 3, g_color_white);
        w->widgets[i]->number -= w->widgets[i]->step;
        if (w->widgets[i]->number < w->widgets[i]->low)
            w->widgets[i]->number = w->widgets[i]->high;
    }
    (*g_fill_rect)(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->x2 + w->x1,
                   w->widgets[i]->y1 + w->y1 + 11, g_color_panel);
    set_draw_color(g_color_text);
    draw_text(w->widgets[i]->text_x + w->x1, w->widgets[i]->y1 + w->y1, spinner_format_value(w, i));
    widget_draw(w, i);
}

/* dialog_close_action (4f19:5c8d) */
int dialog_close_action()
{
    return 1;
}

/* menu_get_key_dos (4f19:5c97) */
int menu_get_key_dos()
{
    int c;

    if (kbhit() == 0)
        return 0;
    c = getch();
    if (c == 0)
        c = getch() + 0x100;
    return c;
}

/* bios_shift_flags (4f19:5cc4) */
int bios_shift_flags()
{
    union REGS r;

    r.h.ah = 2;
    int86(0x16, &r, &r);
    return r.h.al;
}
