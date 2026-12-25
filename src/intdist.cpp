/* intdist.cpp -- integer distance + the Identify Tank dialog (Ghidra segment 2fa0).
 *
 *     BCC -c -ml -N -v -vi intdist.cpp
 *
 * Module functions (seg 2fa0, in order): int_distance (000f), nearest_tank (0091),
 * identify_tank_draw (0123), identify_tank (041d).
 */
#include <stdio.h>
#include <string.h>
#include "bigint.h"

struct player {                             /* stride 0xca */
    char _p00[0x0e];
    int  x;                                 /* +0x0e */
    int  y;                                 /* +0x10 */
    char _p12[8];
    int  color;                             /* +0x1a */
    char _p1c[0x14];
    int  team;                              /* +0x30 */
    char _p32[0x70];
    long health;                            /* +0xa2 */
    char _pa6[0x10];
    char *name;                             /* +0xb6 */
    char _pba[0x10];
};
struct font { char _p[0x4e]; int line_height; };
struct dialog {
    int x1, y1, x2, y2;                     /* +0x00 */
    char _p0[0x0c];
    void (*on_draw)(struct dialog *w);      /* +0x14 */
    char _p1[8];
    struct font *title_font;                /* +0x20 */
};

extern struct player *g_identified_player;  /* 0xd080 */
extern int  cfg_team_mode;                  /* 0x50ea */
extern int  g_id_win_x;                     /* 0x4fc8: -1 = centre */
extern int  g_id_win_y;                     /* 0xd084 */
extern int  g_screen_right;                 /* 0xef3e */
extern int  g_screen_bottom;                /* 0xef3a */
extern int  g_color_light_edge;             /* 0xef2e */
extern int  g_color_dark_edge;              /* 0xef30 */
extern int  g_color_black;                  /* 0xef2c */
extern int  g_color_text;                   /* 0xef22 */
extern char *g_msg_energy;                  /* 0x220c */
extern char *g_msg_dollars;                 /* 0x20bc */
extern char *g_msg_score;                   /* 0x226c */
extern char *g_msg_ok;                      /* 0x232c */
extern char g_text_buffer[];                /* 0xe05e */
extern void (*g_hline)(int x1, int x2, int y, int color);               /* 0xef0c */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

extern double sqrt(double x);
extern int  next_living_player(int *pos, struct player **out);          /* 0x1a16:1648 */
extern BigInt player_get_score(struct player *p);                       /* 0x1a16:0819 */
extern char *player_type_name(struct player *p, int flag);              /* 0x1a16:1715 */
extern void draw_tank_icon(struct player *p, int x, int y, int color);  /* 0x39d4:0007 */
extern int  text_width(char *s);                                        /* 0x4589:0b87 */
extern void draw_text(int x, int y, char *fmt, ...);                    /* 0x4589:0684 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);          /* 0x3dab:0180 */
extern void set_draw_color(int color);                                  /* 0x3ea1:028f */
extern struct dialog *dialog_create(int x1, int y1, int x2, int y2);
extern void dialog_center(struct dialog *w, int x1, int y1, int x2, int y2);
extern int  dialog_add_label(struct dialog *w, int x, int y, char *text, void (*fn)());
extern void dialog_center_widget(struct dialog *w, int id);
extern int  dialog_run(struct dialog *w, int flag);
extern void dialog_destroy(struct dialog *w);
extern void dialog_ok();                                                /* 0x3f19:17d0 */

/* int_distance (2fa0:000f): rounded down; 0 when the points coincide. */
int int_distance(int x1, int y1, int x2, int y2)
{
    double dx, dy;

    dx = x1 - x2;
    dy = y1 - y2;
    dx = dx * dx + dy * dy;
    if (dx == 0.0)
        return 0;
    return sqrt(dx);
}

/* nearest_tank (2fa0:0091): the living player nearest to (x,y) but closer than
 * maxdist, or null. */
struct player *nearest_tank(int x, int y, int maxdist)
{
    int iter;
    struct player *best;
    struct player *p;
    register int threshold;     /* si */
    register int d;             /* di */

    iter = 0;
    threshold = maxdist;
    best = 0;
    while (next_living_player(&iter, &p)) {
        d = int_distance(x, y, p->x, p->y);
        if (d < threshold) {
            threshold = d;
            best = p;
        }
    }
    return best;
}

/* identify_tank_draw (2fa0:0123): name bar, tank, energy, score, type, team */
void identify_tank_draw(struct dialog *w)
{
    struct player *p;
    char money[64];
    int y, dx;

    y = w->y1 + w->title_font->line_height + 3;
    p = g_identified_player;
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->title_font->line_height + 2,
               g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->title_font->line_height + 3,
               g_color_dark_edge);
    draw_tank_icon(p, w->x2 - 10, w->y1 + 17, g_color_black);
    dx = w->x2 - w->x1 - 8 - text_width(p->name);
    dx >>= 1;
    (*g_fill_rect)(w->x1 + 4, y + 5, w->x1 + dx, y + 16, p->color);
    (*g_fill_rect)(w->x2 - dx, y + 5, w->x2 - 4, y + 16, p->color);
    draw_sunken_frame(w->x1 + 4, y + 5, w->x1 + dx, y + 16);
    draw_sunken_frame(w->x2 - dx, y + 5, w->x2 - 4, y + 16);
    set_draw_color(g_color_text);
    draw_text(w->x1 + dx + 4, y + 5, p->name);
    sprintf(g_text_buffer, "%s: %d", g_msg_energy, p->health);
    draw_text(w->x1 + 6, y + 17, g_text_buffer);
    strcpy(money, bigint_to_string(player_get_score(p)));
    sprintf(g_text_buffer, g_msg_dollars, money);
    draw_text(w->x1 + 6, y + 29, "%s: %s", g_msg_score, g_text_buffer);
    draw_text(w->x1 + 6, y + 41, player_type_name(p, 0));
    if (cfg_team_mode != 0) {
        sprintf(g_text_buffer, "Team %d", p->team + 1);
        draw_text(w->x1 + 6, y + 53, g_text_buffer);
    }
    return;
}

/* identify_tank (2fa0:041d): the Identify Tank panel for the tank nearest
 * (x,y); remembers where the player dragged it. */
void identify_tank(int x, int y)
{
    struct dialog *win;
    int ctrl;
    struct dialog *w1, *w2;
    register int h;

    g_identified_player = nearest_tank(x, y, 10);
    if (g_identified_player == 0)
        return;
    h = 75;
    if (cfg_team_mode != 0)
        h += 15;
    if (g_id_win_x == -1) {
        win = dialog_create(0, 0, 100, h);
        w1 = win;
        dialog_center(w1, 0, 0, g_screen_right, g_screen_bottom);
    } else {
        win = dialog_create(g_id_win_x, g_id_win_y, g_id_win_x + 100, g_id_win_y + h);
    }
    ctrl = dialog_add_label(win, 0, 5, g_msg_ok, dialog_ok);
    dialog_center_widget(win, ctrl);
    w2 = win;
    w2->on_draw = identify_tank_draw;
    dialog_run(win, 1);
    g_id_win_x = win->x1;
    g_id_win_y = win->y1;
    dialog_destroy(win);
    return;
}
