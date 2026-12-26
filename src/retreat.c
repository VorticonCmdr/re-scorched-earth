/* retreat.c -- Retreat (Ghidra segment 3ef5).
 *
 *     BCC -c -ml -N -v retreat.c
 */

struct player {                         /* stride 0xca */
    char _p00[0x0e];
    int  x, y;                          /* +0x0e */
    int  tip_x, tip_y;                  /* +0x12: end of the barrel */
    int  _p16;
    int  alive;                         /* +0x18 */
    int  color;                         /* +0x1a */
    int  red, green, blue;              /* +0x1c */
    char _p22[0x70];
    int  angle;                         /* +0x92 */
    int  facing;                        /* +0x94 */
    char _p96[0xca - 0x96];
};
struct weapon {                         /* stride 0x34 */
    char _p00[0x18];
    int  radius;                        /* +0x18 */
    char _p1a[0x1a];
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
    char _p0e[0x12];
    struct widget *widgets[1];          /* +0x20 */
};

extern struct player g_players[];       /* 0xd568 */
extern struct player *g_current_player; /* 0x5182 */
extern struct weapon g_weapons[];       /* 0x11f6 */

unsigned char g_retreat_sprite[7][8] = { /* 0x60b8: 6x5 figure with a border */
    { 0 },
    { 0, 1, 1, 1, 1, 1, 0 },
    { 0, 0, 0, 2, 0 },
    { 0, 0, 4, 3, 3, 0, 3, 0 },
    { 0, 4, 4, 3, 3, 3, 3, 0 },
    { 0, 3, 3, 3, 3, 0 },
    { 0 }
};
int g_retreat_answer;                   /* 0xec4a */
extern int  g_living_players;           /* 0xe340 */
extern int  g_wind;                     /* 0x515a */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  cfg_sound;                  /* 0xef46 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  cfg_play_mode;              /* 0x5188 */
extern char *g_msg_retreat1;            /* 0x23bc */
extern char *g_msg_retreat2;            /* 0x23c0 */
extern char *g_msg_retreat3;            /* 0x23c4 */
extern char *g_msg_yes;                 /* 0x2250 */
extern char *g_msg_no;                  /* 0x2254 */
extern int  g_status_y;                 /* 0x518e */
extern int  g_status_x[];                /* 0xe9d4: columns of the first line */
extern int  g_status2_x[];               /* 0xe9e8: columns of the second line */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_color_shadow_edge;        /* 0xef32 */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  g_screen_right, g_screen_bottom;
extern int  (*g_get_pixel)();           /* 0xeef8 */
extern void (*g_put_pixel)();           /* 0xeef4 */
extern void (*g_vline)();               /* 0xef10 */
extern void (*g_fill_rect)();           /* 0xef14 */

extern struct dialog *dialog_create();  /* 0x3f19:00e2 */
extern void dialog_center();            /* 0x3f19:019c */
extern void dialog_destroy();           /* 0x3f19:024c */
extern int  dialog_run();               /* 0x3f19:045d */
extern int  dialog_ok();                /* 0x3f19:17d0 */
extern int  dialog_add_label();         /* 0x3f19:2577 */
extern int  dialog_add_button();        /* 0x3f19:2a9b */
extern void dialog_center_widget();     /* 0x3f19:2c62 */
extern void dialog_fit_size();          /* 0x3f19:36db */
extern void dialog_spread_widgets();    /* 0x3f19:4808 */
extern int  pointer_is_visible();       /* 0x44e7:0117 */
extern void pointer_show();             /* 0x44e7:0147 */
extern void pointer_hide();             /* 0x44e7:01c5 */
extern void set_vga_color();            /* 0x456b:0005 */
extern void player_turn_barrel();       /* 0x2a16:12e0 */
extern void erase_tank();               /* 0x3912:015d */
extern void beep();                     /* 0x4571:0007 */
extern void delay();                    /* 0:9af6 */
extern int  random_below();             /* 0x2bf9:048b */
extern void draw_sky_pixel();           /* 0x32c2:1519 */
extern void explode();                  /* 0x3d1e:015a */
extern void settle_after_shot();        /* 0x1a4a:23f8 */
void player_retreat(), retreat_draw_sprite(), retreat_erase_trail(), erase_player_bar();

/* retreat_answer_button (3ef5:0006) */
int retreat_answer_button(w, i)
struct dialog *w;
int i;
{
    g_retreat_answer = w->widgets[i]->value;
    return 1;
}

/* retreat_dialog (3ef5:0031) */
void retreat_dialog()
{
    struct dialog *w;
    int buttons[2];
    struct dialog *w2, *w3;

    w = dialog_create(0, 0, 0, 0);
    dialog_add_label(w, 0, 5, g_msg_retreat1, dialog_ok);
    dialog_add_label(w, 0, 19, g_msg_retreat2, dialog_ok);
    dialog_add_label(w, 0, 33, g_msg_retreat3, dialog_ok);
    buttons[0] = dialog_add_button(w, 0, 49, -1, -1, g_msg_yes, dialog_ok, 1,
                                   retreat_answer_button);
    buttons[1] = dialog_add_button(w, w->widgets[buttons[0]]->x2 + 20, 49, -1, -1, g_msg_no,
                                   dialog_ok, 0, retreat_answer_button);
    w2 = w;
    w2->f0c = 1;
    dialog_fit_size(w, 10);
    w3 = w;
    dialog_center(w3, 0, 0, g_screen_right, g_screen_bottom);
    dialog_center_widget(w, 0);
    dialog_center_widget(w, 1);
    dialog_center_widget(w, 2);
    dialog_spread_widgets(w, buttons, 2);
    dialog_run(w, 1);
    dialog_destroy(w);
    if (g_retreat_answer != 0)
        player_retreat(g_current_player);
}

/* retreat_plot_pixel (3ef5:01f0): only over sky */
void retreat_plot_pixel(x, y, color)
register int x, y;
int color;
{
    int c;

    if (y < g_field_top || y > g_field_bottom || x < g_field_left || x > g_field_right)
        return;
    c = (*g_get_pixel)(x, y);
    if (c >= 0x69 && c != 0xff)
        (*g_put_pixel)(x, y, color);
    return;
}

/* retreat_erase_pixel (3ef5:024c) */
void retreat_erase_pixel(x, y, color)
register int x, y;
int color;
{
    if (y < g_field_top || y > g_field_bottom || x < g_field_left || x > g_field_right)
        return;
    if ((*g_get_pixel)(x, y) == color)
        draw_sky_pixel(x, y);
    return;
}

/* player_retreat (3ef5:029a): a white flag, then the player flies off and the
 * tank explodes.  Original bug: the bars of player 3 are erased, whoever
 * retreats, because the loop variable is used instead of the player's index. */
void player_retreat(p)
struct player *p;
{
    int dir, x;
    double dark;
    int visible;
    register int i, j;

    visible = pointer_is_visible();
    if (visible != 0)
        pointer_hide();
    set_vga_color(255, 63, 63, 63);
    set_vga_color(200, 60, 60, 60);
    dark = 0.3;
    set_vga_color(201, (int)(p->red * dark), (int)(p->green * dark), (int)(p->blue * dark));
    set_vga_color(202, p->red, p->green, p->blue);
    set_vga_color(203, 40, 40, 40);
    while (p->angle != 90) {
        if (p->facing == 1)
            player_turn_barrel(p, 1);
        else
            player_turn_barrel(p, -1);
    }
    dir = g_wind < 0 ? -1 : 1;
    for (i = 1; i < 3; i++)
        for (j = dir; dir * 3 != j; j += dir)
            (*g_put_pixel)(p->tip_x + j, p->tip_y + i, 255);
    p->alive = 0;
    if (cfg_sound != 0) {
        for (i = 10; i < 20; i++) {
            beep(20, 0);
            delay(25 - (i - 10) * 2);
        }
    }
    x = p->x;
    for (i = p->y; g_field_top - 7 <= i; i--) {
        j = random_below(3) - 1;
        x += j;
        retreat_draw_sprite(x, i, 200, 0, retreat_plot_pixel);
        beep(20, 0);
        retreat_erase_trail(x - j, i + 1, j, -1, retreat_erase_pixel);
        retreat_draw_sprite(x, i, 200, 1, retreat_plot_pixel);
        beep(20, 0);
        retreat_erase_trail(x, i, 0, 0, retreat_erase_pixel);
        retreat_draw_sprite(x, i, 200, 0, retreat_plot_pixel);
        beep(20, 0);
        retreat_erase_trail(x, i, 0, 0, retreat_erase_pixel);
        retreat_draw_sprite(x, i, 200, 1, retreat_plot_pixel);
        beep(20, 0);
        retreat_erase_trail(x, i, 0, 0, retreat_erase_pixel);
    }
    for (i = 1; i < 3; i++)
        for (j = dir; dir * 4 != j; j += dir)
            draw_sky_pixel(p->tip_x + j, p->tip_y + i);
    erase_tank(p);
    if (cfg_play_mode == 1) {
        erase_player_bar(i * 6 + g_status_x[1], g_status_y + 1,
                         i * 6 + g_status_x[1] + 5, g_status_y + 10, i);
        (*g_fill_rect)(i * 11 + g_status_x[3], g_status_y,
                       (i + 1) * 11 + g_status_x[3] - 1, g_status_y + 11, g_color_panel);
        if (cfg_status_bar != 0) {
            erase_player_bar(i * 6 + g_status2_x[1], g_status_y + 13,
                             i * 6 + g_status2_x[1] + 5, g_status_y + 22, i);
            erase_player_bar(i * 6 + g_status2_x[3], g_status_y + 13,
                             i * 6 + g_status2_x[3] + 5, g_status_y + 22, i);
        }
    }
    explode(p->x, p->y, g_weapons[0].radius, 1);
    g_living_players--;
    settle_after_shot();
    if (visible != 0)
        pointer_show();
    return;
}

/* retreat_draw_sprite (3ef5:067b): frame is not used */
void retreat_draw_sprite(x, y, color, frame, plot)
int x, y, color, frame;
void (*plot)();
{
    register int i, j;

    color--;
    for (i = -2; i < 4; i++)
        for (j = 0; j < 5; j++)
            if (g_retreat_sprite[j + 1][i + 3] != 0)
                (*plot)(x + i, y + j, g_retreat_sprite[j + 1][i + 3] + color);
}

/* retreat_erase_trail (3ef5:06d4): pixels that the figure at (+dx,+dy) leaves */
void retreat_erase_trail(x, y, dx, dy, plot)
int x, y, dx, dy;
void (*plot)();
{
    register int i, j;

    for (i = -2; i < 4; i++)
        for (j = 0; j < 5; j++)
            if (g_retreat_sprite[j + 1][i + 3] != 0
                && g_retreat_sprite[j + 1 - dy][i + 3 - dx] == 0)
                (*plot)(x + i, y + j, g_retreat_sprite[j + 1][i + 3] + 199);
}

/* erase_player_bar (3ef5:0742): and repair the frame next to living players */
void erase_player_bar(x1, y1, x2, y2, i)
int x1, x2, i;
register int y1, y2;
{
    (*g_fill_rect)(x1, y1 - 1, x2, y2 + 1, g_color_panel);
    if (i == 0 || g_players[i - 1].alive == 0)
        (*g_vline)(x1 - 1, y1 - 1, y2 + 1, g_color_panel);
    else {
        (*g_put_pixel)(x1, y1 - 1, g_color_shadow_edge);
        (*g_vline)(x1, y1, y2 + 1, g_color_white);
    }
    if (cfg_maxplayers - 1 == i || g_players[i + 1].alive == 0)
        (*g_vline)(x2 + 1, y1 - 1, y2 + 1, g_color_panel);
    else {
        (*g_vline)(x2, y1 - 1, y2, g_color_dark_edge);
        (*g_put_pixel)(x2, y2 + 1, g_color_light_edge);
    }
}
