/* updatewin.cpp -- the Update window and the "no kibitzing" box (segment 4c2f).
 *
 *     BCC -c -ml -N -v -vi updatewin.cpp
 *
 * update_window_draw makes a arbint temporary, so the compiler adds an
 * exception table (the 0x1c bytes before the function) and a call to
 * __InitExceptBlock.
 */
#include <stdio.h>
#include "bigint.h"

struct font { char _p[0x4e]; int line_height; };
struct dialog {
    int x1, y1, x2, y2;                     /* +0x00 */
    char _p0[0x0c];
    void (*on_draw)(struct dialog *w);      /* +0x14 */
    char _p1[8];
    struct font *title_font;                /* +0x20 */
};
class Terrain {
public:
    virtual void v0();
    virtual void v1();
    virtual char *name();
};
struct player;

extern Terrain *g_terrain;                  /* 0xd4dc */
extern struct player *g_current_player;     /* 0x5182 */
extern int  g_round;                        /* 0xe342 */
extern int  cfg_maxrounds;                  /* 0x5160 */
extern int  g_wall_type;                    /* 0x5154 */
extern char *g_names_walls[];                /* 0x6294 */
extern char *g_msg_round_of;                /* 0x23a8 */
extern char *g_msg_walls;                   /* 0x23a4 */
extern char *g_msg_dollars;                 /* 0x20bc */
extern char *g_msg_interest;                /* 0x235c */
extern char *g_msg_update_title;                      /* 0x2324 */
extern char *g_msg_no_kibitzing;            /* 0x231c */
extern char g_text_buffer[];                /* 0xe05e */
extern char g_text_buffer2[];               /* 0xe15e */
extern int  g_update_in_shop;               /* 0xee7a */
extern int  g_update_x;                     /* 0x681c: -1 = centre */
extern int  g_update_y;                     /* 0xee7c */
extern int  g_color_light_edge;             /* 0xef2e */
extern int  g_color_dark_edge;              /* 0xef30 */
extern int  g_color_text;                   /* 0xef22 */
extern int  g_screen_right;                 /* 0xef3e */
extern int  g_screen_bottom;                /* 0xef3a */
extern void (*g_hline)(int x1, int x2, int y, int color);      /* 0xef0c */

extern void set_draw_color(int color);                  /* 0x3ea1:028f */
extern void draw_text(int x, int y, char *s);           /* 0x4589:0684 */
extern void draw_title_text(int x, int y, char *s);     /* 0x4589:0c6d */
extern arbint player_get_interest(struct player *p);    /* 0x1089:00de */
extern struct dialog *dialog_create(int x1, int y1, int x2, int y2);
extern void dialog_center(struct dialog *w, int x1, int y1, int x2, int y2);
extern int  dialog_add_label(struct dialog *w, int x, int y, char *text, void (*fn)());
extern void dialog_center_widget(struct dialog *w, int id);
extern int  dialog_run(struct dialog *w, int flag);
extern void dialog_destroy(struct dialog *w);
extern void dialog_ok();                                /* 0x3f19:17d0 */

/* update_window_draw (4c2f:0025): round, walls and mountain name; in the shop
 * the round and the earned interest. */
void update_window_draw(struct dialog *w)
{
    char *name;
    int y;

    y = w->y1 + w->title_font->line_height + 3;
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->title_font->line_height + 2,
               g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->title_font->line_height + 3,
               g_color_dark_edge);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, g_msg_round_of, g_round, cfg_maxrounds);
    draw_text(w->x1 + 5, y + 5, g_text_buffer);
    if (g_update_in_shop == 0) {
        sprintf(g_text_buffer, "%s: %s", g_msg_walls, g_names_walls[g_wall_type]);
        draw_text(w->x1 + 5, y + 17, g_text_buffer);
        name = g_terrain->name();
        if (name != 0) {
            sprintf(g_text_buffer, "Mountains: %s", name);
            draw_text(w->x1 + 5, y + 29, g_text_buffer);
        }
    } else {
        sprintf(g_text_buffer2, g_msg_dollars,
                bigint_to_string(player_get_interest(g_current_player)));
        sprintf(g_text_buffer, "%s: %s", g_msg_interest, g_text_buffer2);
        draw_text(w->x1 + 5, y + 17, g_text_buffer);
    }
}

/* show_update (4c2f:0230): 0 = during play (key U), 1 = in the shop. */
void show_update(int in_shop)
{
    struct dialog *w;
    int id;
    struct dialog *w2;
    struct dialog *w3;
    register int height;

    if (in_shop == 0 && g_terrain->name() != 0)
        height = 72;
    else
        height = 55;
    g_update_in_shop = in_shop;
    if (g_update_x == -1) {
        w = dialog_create(0, 0, 150, height);
        w2 = w;
        dialog_center(w2, 0, 0, g_screen_right, g_screen_bottom);
    } else
        w = dialog_create(g_update_x, g_update_y, g_update_x + 150, g_update_y + height);
    id = dialog_add_label(w, 0, 5, g_msg_update_title, dialog_ok);
    dialog_center_widget(w, id);
    w3 = w;
    w3->on_draw = update_window_draw;
    dialog_run(w, 1);
    g_update_x = w->x1;
    g_update_y = w->y1;
    dialog_destroy(w);
    return;
}

/* kibitzing_draw (4c2f:035b) */
void kibitzing_draw(struct dialog *w)
{
    draw_title_text(w->x1 + 30, w->y1 + 70, g_msg_no_kibitzing);
}

/* show_no_kibitzing (4c2f:0390): window for key K. */
void show_no_kibitzing()
{
    struct dialog *w;
    struct dialog *w2;
    struct dialog *w3;

    w = dialog_create(0, 0, 200, 155);
    w2 = w;
    dialog_center(w2, 0, 0, g_screen_right, g_screen_bottom);
    w3 = w;
    w3->on_draw = kibitzing_draw;
    dialog_run(w, 1);
    dialog_destroy(w);
    return;
}
