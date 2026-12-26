/* teams.cpp -- teams, their setup window, and two unused teleport functions
 * (Ghidra segment 4a4c). The shipped program names this file "team.cpp".
 *
 *     BCC -c -ml -N -v -vi teams.cpp
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "bigint.h"

struct player {                         /* stride 0xca */
    char _p00[8];
    int  half_width;                    /* +0x08 */
    char _p0a[4];
    int  x, y;                          /* +0x0e */
    int  f12, f14;                      /* +0x12 */
    char _p16[2];
    int  alive;                         /* +0x18 */
    char _p1a[0x16];
    int  team;                          /* +0x30 */
    char _p32[0x6e];
    int  number;                        /* +0xa0 */
    char _pa2[0x14];
    char *name;                         /* +0xb6 */
    char _pba[0x10];
};

class Team {                            /* stride 0x16 */
public:
    int  members;                       /* +0x00 */
    int  kind;                          /* +0x02: 2 = Corporate, 3 = Vicious */
    int  rounds;                        /* +0x04: rounds won */
    char *name;                         /* +0x06 */
    arbint score;                       /* +0x0a */
    arbint cash;                        /* +0x0e */
    arbint interest;                    /* +0x12 */

    Team();                             /* 4a4c:0961 */
    ~Team();                            /* 4a4c:09e2 */
    void save(FILE *f);                 /* 4a4c:0a6e */
    void load(FILE *f);                 /* 4a4c:0b2b */
    arbint get_score();                 /* 4a4c:0c02 */
    int is_vicious();                   /* 4a4c:0c54 */
    int is_corporate();                 /* 4a4c:0c88 */
    void set_name(char *s);             /* 4a4c:0cbc */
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

extern player g_players[];              /* 0xd568 */
extern Team g_teams[];                  /* 0xe1ec */
extern player *g_current_player;        /* 0x5182 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_team_count;               /* 0x50e8 */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  cfg_scoring;                /* 0x5148 */
extern long cfg_initial_cash;           /* 0x516a */
extern int  g_living_players;           /* 0xe340 */
extern char *g_msg_ok;                  /* 0x2318 */
extern char *g_msg_configure_teams;               /* 0x2358 */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */
extern int  (*g_get_pixel)(int x, int y);                       /* 0xeef8 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

int  g_grid_x;                          /* 0xee64 */
int  g_grid_y;                          /* 0xee66 */
int  g_grid_column;                     /* 0xee68: distance of two columns */
int  g_grid_cell;                       /* 0xee6a: width of the frame */
int  g_grid_row;                        /* 0xee6c: distance of two rows */
int  g_grid_top;                        /* 0xee6e */

extern void assert_failed(char *file, int line, int f);         /* 0x1d0b:00da */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern int  text_width(char *s);                                /* 0x4589:0b87 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern void draw_groove(int x, int y1, int y2);                 /* 0x3dab:01df */
extern void draw_tank_at(player *p, int x, int y, int facing, int angle);       /* 0x3912:0b04 */
extern void draw_tank(player *p, int mode, int f);              /* 0x3912:0007 */
extern void erase_tank(player *p);                              /* 0x3912:015d */
extern void update_barrel(player *p);                           /* 0x3912:021f */
extern void settle_after_shot();                                /* 0x1a4a:23f8 */
extern char *string_new_copy(char *s);                          /* 0x3f15:000e */
extern void bigint_write(arbint *n, FILE *f);                   /* 0x0aa8:039d */
extern void bigint_read(arbint *n, FILE *f);                    /* 0x0aa8:0413 */
extern dialog *dialog_create(int x1, int y1, int x2, int y2);   /* 0x3f19:00e2 */
extern void dialog_center(dialog *w, int x1, int y1, int x2, int y2);   /* 0x3f19:019c */
extern void dialog_destroy(dialog *w);                          /* 0x3f19:024c */
extern int  dialog_run(dialog *w, int f);                       /* 0x3f19:045d */
extern int  dialog_ok();                                        /* 0x3f19:17d0 */
extern int  dialog_close_action();                              /* 0x3f19:5c8d */
extern int  dialog_add_label(dialog *w, int x, int y, char *text, int (*enabled)()); /* 0x3f19:2577 */
extern int  dialog_add_key(dialog *w, int key, int (*enabled)(), int value,
                           int (*on_press)(...));               /* 0x3f19:2862 */
extern int  dialog_add_click_area(dialog *w, int x1, int y1, int x2, int y2,
                                  int (*on_click)(dialog *w, int x, int y));    /* 0x3f19:298b */
extern int  dialog_add_button(dialog *w, int x, int y, int cx, int cy, char *text,
                              int (*enabled)(), int value, int (*on_press)(...));  /* 0x3f19:2a9b */
extern void dialog_center_widget(dialog *w, int i);             /* 0x3f19:2c62 */
extern void dialog_fit_size(dialog *w, int margin);             /* 0x3f19:36db */
extern void dialog_update_enabled(dialog *w);                   /* 0x3f19:37bc */

typedef int (*action)(...);

#define ASSERT(cond, line) if (cond) ; else assert_failed("team.cpp", line, 0)

inline int is_dirt(int color)
{
    return color >= 0x50 && color <= 0x68;
}

inline void redraw_tank(player *p)
{
    draw_tank(p, 1, 0);
}

/* teams_valid (4a4c:0008): two or more teams, or one team in Vicious mode */
int teams_valid()
{
    int count[10];
    int last;
    int teams;
    int i;

    for (i = 0; i < cfg_maxplayers; i++)
        count[i] = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        ASSERT(g_players[i].team >= 0 && g_players[i].team < 10, 30);
        count[g_players[i].team]++;
    }
    teams = 0;
    for (i = 0; i < cfg_maxplayers; i++)
        if (count[i] != 0) {
            last = i;
            teams++;
        }
    if (teams < 1) {
        assert_failed("team.cpp", 41, 0);
        return 0;
    }
    if (g_teams[last].kind == 3)
        return 1;
    if (teams > 1)
        return 1;
    return 0;
}

/* team_init (4a4c:00d7) */
void team_init(Team *t)
{
    t->rounds = 0;
    t->score = 0;
    t->interest = 0;
    t->kind = cfg_team_mode;
    if (t->kind == 2)
        t->cash = cfg_initial_cash;
    else
        t->cash = 0;
    return;
}

/* init_teams (4a4c:0152) */
void init_teams()
{
    int i;

    for (i = 0; i < cfg_maxplayers; i++) {
        g_players[i].team = i;
        team_init(&g_teams[i]);
    }
    return;
}

/* count_team_members (4a4c:018c) */
void count_team_members()
{
    int i;

    for (i = 0; i < cfg_maxplayers; i++)
        g_teams[i].members = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        ASSERT(g_players[i].team >= 0 && g_players[i].team < 10, 83);
        g_teams[g_players[i].team].members++;
    }
    g_team_count = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_teams[i].members == 0)
            continue;
        g_team_count++;
    }
    return;
}

/* teams_dialog_draw (4a4c:0221) */
void teams_dialog_draw(dialog *w)
{
    int i, j;
    int x, y;
    char text[10];

    y = w->y1 + w->widgets[0]->y1 - 5;
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 2, g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 3, g_color_dark_edge);
    for (i = 0; i < cfg_maxplayers; i++) {
        player *p;

        draw_sunken_frame(g_grid_x, i * g_grid_row + g_grid_y,
                          (cfg_maxplayers - 1) * g_grid_column + g_grid_x + g_grid_cell,
                          i * g_grid_row + g_grid_y + 12);
        for (j = 1; j < cfg_maxplayers; j++)
            draw_groove(j * g_grid_column + g_grid_x - 2, i * g_grid_row + g_grid_y + 2,
                        i * g_grid_row + g_grid_y + 10);
        p = &g_players[i];
        draw_tank_at(p, p->team * g_grid_column + g_grid_x + g_grid_cell / 2,
                     i * g_grid_row + g_grid_y + 10,
                     p->team < cfg_maxplayers / 2 ? 1 : -1, 30);
    }
    for (i = 0; i < cfg_maxplayers; i++) {
        sprintf(text, "%d", i + 1);
        x = (g_grid_column - text_width(text)) / 2;
        draw_text(i * g_grid_column + g_grid_x + x, y + 20, text);
    }
}

/* teams_grid_click (4a4c:03ff) */
int teams_grid_click(dialog *w, int x, int y)
{
    int row, column;
    player *p;

    beep(200, 40);
    x = x - g_grid_x + w->x1;
    y = w->y1 + (y - g_grid_y);
    row = y / g_grid_row;
    column = x / g_grid_column;
    if (row < 0 || cfg_maxplayers <= row || column < 0 || cfg_maxplayers <= column)
        return 0;
    p = &g_players[row];
    (*g_fill_rect)(p->team * g_grid_column + g_grid_x + 1, row * g_grid_row + g_grid_y + 1,
                   p->team * g_grid_column + g_grid_x + g_grid_cell - 1,
                   row * g_grid_row + g_grid_y + 11, g_color_panel);
    p->team = column;
    draw_tank_at(p, p->team * g_grid_column + g_grid_x + g_grid_cell / 2,
                 row * g_grid_row + g_grid_y + 10,
                 p->team < cfg_maxplayers / 2 ? 1 : -1, 30);
    dialog_update_enabled(w);
    return 0;
}

/* teams_next_key (4a4c:053e) */
int teams_next_key(dialog *w, int i)
{
    player *p;
    int team;

    i = w->widgets[i]->value + 10;
    p = &g_players[i];
    team = p->team + 1;
    if (team >= cfg_maxplayers)
        team = 0;
    (*g_fill_rect)(p->team * g_grid_column + g_grid_x + 1, i * g_grid_row + g_grid_y + 1,
                   p->team * g_grid_column + g_grid_x + g_grid_cell - 1,
                   i * g_grid_row + g_grid_y + 11, g_color_panel);
    p->team = team;
    draw_tank_at(p, p->team * g_grid_column + g_grid_x + g_grid_cell / 2,
                 i * g_grid_row + g_grid_y + 10,
                 p->team < cfg_maxplayers / 2 ? 1 : -1, 30);
    dialog_update_enabled(w);
    return 0;
}

/* configure_teams_dialog (4a4c:0646) */
void configure_teams_dialog()
{
    int x, y;
    int small;
    dialog *w, *w2, *w3, *w4;
    int i, button;

    for (i = 0; i < cfg_maxplayers; i++) {
        sprintf(g_text_buffer, "Team %d", i + 1);
        g_teams[i].set_name(g_text_buffer);
    }
    w = dialog_create(0, 0, 0, 0);
    w2 = w;
    w2->f0c = 1;
    dialog_add_label(w, 0, 5, g_msg_configure_teams, dialog_ok);
    w3 = w;
    w3->on_draw = teams_dialog_draw;
    x = 10;
    button = 1;
    small = g_screen_bottom < 220 && cfg_maxplayers > 6;
    g_grid_row = small ? 14 : 15;
    g_grid_top = small ? 22 : 24;
    for (i = 0; i < cfg_maxplayers; i++) {
        y = (i + 1) * g_grid_row + g_grid_top;
        dialog_add_label(w, x, y, g_players[i].name, dialog_ok);
    }
    for (i = 0; i < cfg_maxplayers; i++)
        dialog_add_key(w, i == 9 ? '0' : i + '1', dialog_ok, i - 10, (action)teams_next_key);
    button = dialog_add_button(w, 10, y + g_grid_row + 5, -1, -1, g_msg_ok, teams_valid, 0,
                               (action)dialog_close_action);
    dialog_add_key(w, ' ', teams_valid, button, (action)dialog_close_action);
    dialog_add_key(w, 13, teams_valid, button, (action)dialog_close_action);
    g_grid_x = w->widgets[1]->x2 + 12;
    for (i = 2; i <= cfg_maxplayers; i++)
        if (w->widgets[i]->x2 + 12 > g_grid_x)
            g_grid_x = w->widgets[i]->x2 + 12;
    g_grid_y = w->widgets[1]->y1;
    g_grid_cell = 15;
    g_grid_column = 20;
    dialog_add_click_area(w, g_grid_x, g_grid_y, cfg_maxplayers * g_grid_column + g_grid_x,
                          cfg_maxplayers * g_grid_row + g_grid_y, teams_grid_click);
    if (g_screen_bottom < 220 && cfg_maxplayers > 9)
        dialog_fit_size(w, 3);
    else
        dialog_fit_size(w, 10);
    dialog_center_widget(w, 0);
    dialog_center_widget(w, button);
    w4 = w;
    dialog_center(w4, 0, 0, g_screen_right, g_screen_bottom);
    g_grid_x += w->x1;
    g_grid_y += w->y1;
    dialog_run(w, 1);
    dialog_destroy(w);
    count_team_members();
    return;
}

/* team_construct (4a4c:0961) */
Team::Team()
{
    name = 0;
}

/* team_destruct (4a4c:09e2) */
Team::~Team()
{
    delete[] name;
}

/* team_save (4a4c:0a6e): unused */
void Team::save(FILE *f)
{
    int length;

    fwrite(this, 6, 1, f);
    length = strlen(name) + 1;
    fwrite(&length, 2, 1, f);
    fwrite(name, 1, length, f);
    bigint_write(&score, f);
    bigint_write(&cash, f);
    bigint_write(&interest, f);
}

/* team_load (4a4c:0b2b): unused */
void Team::load(FILE *f)
{
    int length;

    fread(this, 6, 1, f);
    fread(&length, 2, 1, f);
    name = new char[length];
    fread(name, 1, length, f);
    bigint_read(&score, f);
    bigint_read(&cash, f);
    bigint_read(&interest, f);
}

/* team_get_score (4a4c:0c02) */
arbint Team::get_score()
{
    if (cfg_scoring == 2)
        ;
    return score;
}

/* team_is_vicious (4a4c:0c54): unused */
int Team::is_vicious()
{
    assert_failed("team.cpp", 305, 0);
    return kind == 3;
}

/* team_is_corporate (4a4c:0c88): unused */
int Team::is_corporate()
{
    assert_failed("team.cpp", 310, 0);
    return kind == 2;
}

/* team_set_name (4a4c:0cbc) */
void Team::set_name(char *s)
{
    char *p;

    while (isspace(*s))
        s++;
    if (name != 0 && strcmp(s, name) == 0)
        return;
    delete[] name;
    if (*s == 0)
        name = string_new_copy("Team X");
    else {
        name = string_new_copy(s);
        for (p = name + strlen(name) - 1; name < p && isspace(*p); p--)
            *p = 0;
    }
}

/* team_compare_rank (4a4c:0de6) */
int team_compare_rank(Team *a, Team *b)
{
    if (cfg_scoring != 2 && a->rounds != b->rounds)
        return a->rounds - b->rounds;
    return a->get_score() - b->get_score() < 0 ? -1 : 1;
}

/* column_is_free (4a4c:0ee9) */
int column_is_free(int x)
{
    int i;

    for (i = 0; i < cfg_maxplayers; i++)
        if (g_players[i].alive != 0 && g_players[i].x - 15 < x && g_players[i].x + 15 > x)
            return 0;
    return 1;
}

void teleport_tank_to(int x);

/* teleport_player (4a4c:0f3f): unused */
void teleport_player(player *p)
{
    int range;
    int i, n;

    range = g_field_right - g_field_left - 30;
    for (i = 0; i < 3; i++) {
        n = random_below(range) + g_field_left + 15;
        if (column_is_free(n))
            teleport_tank_to(n);
    }
    n = random_below(g_living_players - 1) + 1;
    for (i = 0; ; i++) {
        if (g_players[i].alive != 0 && p->number != i)
            n--;
        if (n == 0)
            break;
    }
}

/* teleport_tank_to (4a4c:0fbf) */
void teleport_tank_to(int x)
{
    int on_ground[23];
    int landed;
    int i, y;

    landed = 0;
    y = g_field_top;
    while (landed == 0) {
        landed = 1;
        y++;
        for (i = -g_current_player->half_width; g_current_player->half_width >= i; i++) {
            if (!is_dirt((*g_get_pixel)(x + i, y + 1))) {
                landed = 0;
                on_ground[g_current_player->half_width + i] = 0;
            } else
                on_ground[g_current_player->half_width + i] = 1;
        }
    }
    erase_tank(g_current_player);
    g_current_player->x = x;
    g_current_player->y = y;
    g_current_player->f12 = 0;
    g_current_player->f14 = 0;
    update_barrel(g_current_player);
    redraw_tank(g_current_player);
    settle_after_shot();
}
