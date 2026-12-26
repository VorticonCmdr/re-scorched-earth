/* reassign.c -- the Reassign Players dialog (Ghidra segment 3e76).
 *
 *     BCC -c -ml -N -v reassign.c
 */
#include <stdio.h>
#include <string.h>

struct player {                         /* stride 0xca */
    char _p00[0x1a];
    int  color;                         /* +0x1a */
    char _p1c[0x9a];
    char *name;                         /* +0xb6 */
    char _pba[0x10];
};
struct widget {
    char _p00[0x12];
    char *text;                         /* +0x12 */
    char _p16[0x32];
    int  x1, y1, x2, y2;                /* +0x48 */
};
struct dialog {
    int  x1, y1, x2, y2;                /* +0x00 */
    char _p08[0x0c];
    void (*on_draw)();                  /* +0x14 */
    char _p18[8];
    struct widget *widgets[1];          /* +0x20 */
};
struct ai_type { char *name; char _p04[12]; };      /* stride 0x10 */

extern struct player g_players[];       /* 0xd568 */
extern struct player *g_current_player; /* 0x5182 */
extern struct ai_type g_ai_types[];     /* 0x0272 */
extern int  g_ai_type_count;            /* 0x02fe */
extern char *g_msg_sentient;               /* 0x2094 */
extern char *g_msg_sentient_q;                /* 0x2098 */
extern char *g_msg_reassign_title;                /* 0x2234 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_type_width_known;         /* 0x60a6 */
extern int  g_name_width;               /* 0xec46 */
extern int  g_type_width;               /* 0xec48 */
extern int  g_status_y;                 /* 0x518e */
extern int  g_status_name_x;           /* 0xe9dc */
extern int  g_status_name_right;           /* 0xe9de */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_screen_bottom;            /* 0xef3a */
extern void (*g_fill_rect)();           /* 0xef14 */
extern void (*g_hline)();               /* 0xef0c */

extern int  text_width();               /* 0x4589:0b87 */
extern void draw_text();                /* 0x4589:0684 */
extern void set_draw_color();           /* 0x3ea1:028f */
extern int  next_player();              /* 0x2a16:1606 */
extern char *player_type_name();        /* 0x2a16:1715 */
extern void player_setup_edit();        /* 0x2014:10bd */
extern struct dialog *dialog_create();  /* 0x3f19:00e2 */
extern void dialog_center();            /* 0x3f19:019c */
extern void dialog_destroy();           /* 0x3f19:024c */
extern void dialog_reopen();            /* 0x3f19:036f */
extern int  dialog_run();               /* 0x3f19:045d */
extern int  dialog_ok();                /* 0x3f19:17d0 */
extern int  dialog_add_label();         /* 0x3f19:2577 */
/* The prototype's `unsigned char *` for a `char` array shows in the code. */
extern int  dialog_add_button(struct dialog *w, int x, int y, int cx, int cy,
                              unsigned char *text, int (*enabled)(), int value,
                              int (*on_press)());       /* 0x3f19:2a9b */
extern void dialog_center_widget();     /* 0x3f19:2c62 */
extern void dialog_fit_size();          /* 0x3f19:36db */
extern void dialog_align_buttons();     /* 0x3f19:39b5 */
extern void dialog_dim_others();        /* 0x3f19:5260 */
void reassign_resize();

/* max_int (3e76:000c): the larger of two ints. */
int max_int(a, b)
int a, b;
{
    if (a > b)
        return a;
    return b;
}

/* reassign_type_width (3e76:002e): widest computer type name, once */
void reassign_type_width()
{
    int i;

    if (g_type_width_known != 0)
        return;
    g_type_width_known = 1;
    g_type_width = text_width(g_msg_sentient);
    g_type_width = max_int(g_type_width, text_width(g_msg_sentient_q));
    for (i = 0; i < g_ai_type_count; i++)
        g_type_width = max_int(g_type_width, text_width(g_ai_types[i].name));
    return;
}

/* reassign_measure_columns (3e76:00b2) */
void reassign_measure_columns(name_width, type_width)
int *name_width, *type_width;
{
    struct player *p;
    int pos;

    pos = 0;
    reassign_type_width();
    *name_width = text_width("Minimum");
    *type_width = 0;
    while (next_player(&pos, &p)) {
        *name_width = max_int(*name_width, text_width(p->name));
        *type_width = max_int(*type_width, text_width(player_type_name(p, 0)));
    }
    return;
}

/* reassign_player_button (3e76:0157): edit player i, redraw what changed */
int reassign_player_button(w, i)
struct dialog *w;
int i;
{
    struct player *p;
    char *type;
    char name[80];
    int width;

    p = &g_players[i];
    type = player_type_name(p, 0);
    strcpy(name, p->name);
    dialog_dim_others(w, i, 1);
    player_setup_edit(p);
    dialog_dim_others(w, i, 0);
    if (strcmp(name, p->name) != 0) {
        if (p == g_current_player) {
            (*g_fill_rect)(g_status_name_x, g_status_y, g_status_name_right - 1,
                           g_status_y + 11, g_color_panel);
            set_draw_color(g_players[i].color);
            draw_text(g_status_name_x, g_status_y, p->name);
        }
        width = text_width(p->name);
        set_draw_color(g_color_panel);
        draw_text(w->widgets[i]->x2 + w->x1 + 5, w->y1 + w->widgets[i]->y1 + 2, name);
        if (width > g_name_width) {
            g_name_width = width;
            reassign_resize(w);
            dialog_reopen(w);
            return 0;
            return 0;
        }
        set_draw_color(p->color);
        draw_text(w->widgets[i]->x2 + w->x1 + 5, w->y1 + w->widgets[i]->y1 + 2, p->name);
    }
    if (strcmp(type, player_type_name(&g_players[i], 0)) != 0) {
        set_draw_color(g_color_panel);
        draw_text(w->widgets[i]->x2 + w->x1 + g_name_width + 10,
                  w->y1 + w->widgets[i]->y1 + 2, type);
        set_draw_color(g_color_text);
        draw_text(w->widgets[i]->x2 + w->x1 + g_name_width + 10,
                  w->y1 + w->widgets[i]->y1 + 2, player_type_name(&g_players[i], 0));
    }
    return 0;
}

/* reassign_draw (3e76:0436) */
void reassign_draw(w)
struct dialog *w;
{
    int i;

    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[cfg_maxplayers]->y2 + 2,
               g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[cfg_maxplayers]->y2 + 3,
               g_color_dark_edge);
    for (i = 0; i < cfg_maxplayers; i++) {
        set_draw_color(g_players[i].color);
        draw_text(w->widgets[i]->x2 + w->x1 + 5, w->y1 + w->widgets[i]->y1 + 2,
                  g_players[i].name);
        set_draw_color(g_color_text);
        draw_text(w->widgets[i]->x2 + w->x1 + g_name_width + 10,
                  w->y1 + w->widgets[i]->y1 + 2, player_type_name(&g_players[i], 0));
    }
}

/* reassign_resize (3e76:059a) */
void reassign_resize(w)
struct dialog *w;
{
    struct dialog *w2;
    int width;

    width = text_width(w->widgets[cfg_maxplayers]->text);
    if (width + 40 > g_name_width + g_type_width + 40)
        w->x2 = w->x1 + width + 40;
    else
        w->x2 = w->x1 + g_name_width + g_type_width + 40;
    dialog_center_widget(w, cfg_maxplayers);
    w2 = w;
    dialog_center(w2, 0, 0, g_screen_right, g_screen_bottom);
    dialog_align_buttons(w);
}

/* reassign_players_dialog (3e76:0650) */
void reassign_players_dialog()
{
    int name_width, type_width;
    struct dialog *w, *w2;
    int unused[10];
    char keys[10][5];
    int i, d;

    w = dialog_create(0, 0, 0, 0);
    reassign_measure_columns(&name_width, &type_width);
    type_width = g_type_width;
    g_name_width = name_width;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (i == 9)
            sprintf(keys[i], "1~0");
        else
            sprintf(keys[i], "~%d", i + 1);
        unused[i] = 0;
        dialog_add_button(w, 10, i * 18 + 25, -1, -1, keys[i], dialog_ok, i,
                          reassign_player_button);
    }
    dialog_add_label(w, 0, 5, g_msg_reassign_title, dialog_ok);
    dialog_fit_size(w, 10);
    if (w->y2 - w->y1 > g_field_bottom) {
        for (i = 0; i < cfg_maxplayers; i++) {
            d = i + 1;
            w->widgets[i]->y1 -= d;
            w->widgets[i]->y2 -= d;
        }
        dialog_fit_size(w, 4);
    }
    reassign_resize(w);
    w2 = w;
    w2->on_draw = reassign_draw;
    dialog_run(w, 1);
    dialog_destroy(w);
    return;
}
