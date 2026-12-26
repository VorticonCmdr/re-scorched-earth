/* rankings.cpp -- the rankings between rounds and the final screen (Ghidra
 * segment 3cc4).
 *
 *     BCC -c -ml -N -v -vi rankings.cpp
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "player.h"
#include "dialog.h"

extern Player g_players[];              /* 0xd568 */
extern Team   g_teams[];                /* 0xe1ec */
extern Player *g_current_player;        /* 0x5182 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  g_leave_game;               /* 0x50f6 */
extern int  cfg_maxrounds;              /* 0x5160 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  g_status_y;                 /* 0x518e */
extern int  g_box_edge_rows;            /* 0x6e28 */
extern int  g_draw_color;               /* 0x6e2a */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_mass_kill;                /* 0xe1e2 */
extern int  g_round;                    /* 0xe342 */
extern int  g_status_name_x, g_status_name_right;      /* 0xe9dc */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_grey45;             /* 0xef2a */
extern int  g_color_black;              /* 0xef2c */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */
extern char *g_msg_dollars;             /* 0x20bc */
extern char *g_msg_rankings;            /* 0x20c4 */
extern char *g_msg_final_scoring;       /* 0x21ec */
extern char *g_msg_name;                /* 0x2204 */
extern char *g_msg_type;                /* 0x2208 */
extern char *g_msg_rounds_remain;       /* 0x2264 */
extern char *g_msg_1_round_remains;     /* 0x2268 */
extern char *g_msg_mass_kill;           /* 0x22a4 */
extern char *g_msg_no_winner;           /* 0x22a8 */
extern char *g_msg_go;                  /* 0x2374 */
extern char *g_msg_quit;          /* 0x2378 */
extern char *g_msg_new_game_button;                /* 0x237c */
extern void (*g_palette_rotate)(int first, int count);          /* 0xef04 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_vline)(int x, int y1, int y2, int color);       /* 0xef10 */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

int  g_rankings_show_teams = 0;         /* 0x6022 */
int  g_player_ranking[10];              /* 0xec10 */
int  g_team_ranking[10];                /* 0xec24 */
Dialog *g_rankings_dialogs[2];          /* 0xec38 */
long g_rankings_close_time;             /* 0xec40 */
int  g_rankings_leader_color;           /* 0xec44: -1 = more than one leader */

extern void run_shopping_phase(int *ranking);                   /* 0x0dbc:01ca */
extern void screen_wipe(int x1, int y1, int x2, int y2);        /* 0x1917:000b */
extern void set_setup_background_palette(Player *p);            /* 0x2014:0029 */
extern void set_all_player_palettes();                          /* 0x2014:1a52 */
extern void draw_field_frame();                                 /* 0x223a:0308 */
extern int  player_compare_rank(const Player *a, const Player *b);        /* 0x2a16:0c71 */
extern char *player_type_name(Player *p, int f);                /* 0x2a16:1715 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void black_sky_show(int f);                              /* 0x32c2:0a79 */
extern int  team_compare_rank(const Team *a, const Team *b);               /* 0x3a4c:0de6 */
extern void draw_sunken_frame(int x1, int y1, int x2, int y2);  /* 0x3dab:0180 */
extern char *long_to_string_commas(long value);                 /* 0x3e50:00f0 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern char *string_new_copy(char *s);                          /* 0x3f15:000e */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  text_width(char *s);                                /* 0x4589:0b87 */
extern void draw_title_text(int x, int y, char *s);             /* 0x4589:0c6d */

inline void draw_frame(int x1, int y1, int x2, int y2)
{
    (*g_hline)(x1, x2, y1, g_draw_color);
    (*g_vline)(x1, y1, y2, g_draw_color);
    (*g_hline)(x1, x2, y2, g_draw_color);
    (*g_vline)(x2, y1, y2, g_draw_color);
}

void show_final_scoring(Dialog *w, Player *p, int y);

/* ranking_column_widths (3cc4:000f): widest player and team name */
void ranking_column_widths(int *namew, int *teamw)
{
    int i, width;

    *namew = text_width(g_players[0].name);
    for (i = 1; i < cfg_maxplayers; i++) {
        width = text_width(g_players[i].name);
        if (*namew < width)
            *namew = width;
        if (g_round == cfg_maxrounds) {
            width = text_width(player_type_name(&g_players[i], 1));
            if (*namew < width)
                *namew = width;
        }
    }
    if (cfg_team_mode != 0) {
        width = text_width("9 tanks");
        if (*namew < width)
            *namew = width;
        *teamw = text_width(g_teams[g_players[0].team].name);
        for (i = 1; i < cfg_maxplayers; i++) {
            width = text_width(g_teams[g_players[i].team].name);
            if (*teamw < width)
                *teamw = width;
        }
    } else
        *teamw = 0;
    return;
}

/* shuffle_ints (3cc4:0128) */
void shuffle_ints(int *list, int count)
{
    int temp, j;
    int n;

    for (n = count; n > 1; n--) {
        j = random_below(n);
        temp = list[j];
        list[j] = *list;
        *list = temp;
        list++;
    }
}

/* sort_players_by_rank (3cc4:0184): best player first; players with the same
 * rank in random order */
void sort_players_by_rank(int *order, int shuffle)
{
    int pos;
    int first, last;
    int used[10];
    int i, best;

    for (i = 0; i < cfg_maxplayers; i++)
        used[i] = 0;
    for (pos = 0; pos != cfg_maxplayers; pos++) {
        best = -1;
        for (i = 0; i < cfg_maxplayers; i++) {
            if (used[i] != 0)
                continue;
            if (best == -1)
                best = i;
            else if (player_compare_rank(&g_players[best], &g_players[i]) < 0)
                best = i;
        }
        order[pos] = best;
        used[best] = 1;
    }
    if (shuffle != 0)
        for (i = 0; cfg_maxplayers - 1 > i; i++)
            if (player_compare_rank(&g_players[order[i]], &g_players[order[i + 1]]) == 0) {
                first = i;
                while (cfg_maxplayers - 1 > i
                       && player_compare_rank(&g_players[order[i]], &g_players[order[i + 1]]) == 0)
                    i++;
                if (cfg_maxplayers - 1 == i)
                    last = i;
                else
                    last = i + 1;
                shuffle_ints(order + first, last - first + 1);
            }
}

/* sort_teams_by_rank (3cc4:02f2): teams without members come last. The search
 * for the end of a tie compares players, not teams. */
void sort_teams_by_rank(int *order)
{
    int j;
    int pos;
    int first, last;
    int used[10], empty[10];
    int i, best;

    for (i = 0; i < cfg_maxplayers; i++) {
        used[i] = 0;
        empty[i] = 0;
    }
    for (pos = 0; pos != cfg_maxplayers; pos++) {
        best = -1;
        for (i = 0; i < cfg_maxplayers; i++) {
            if (used[i] != 0)
                continue;
            if (best == -1)
                best = i;
            else {
                if (empty[i] != 0)
                    continue;
                for (j = 0; j < cfg_maxplayers; j++)
                    if (g_players[j].team == i)
                        break;
                if (j == cfg_maxplayers)
                    empty[i] = 1;
                else if (team_compare_rank(&g_teams[best], &g_teams[i]) < 0)
                    best = i;
            }
        }
        order[pos] = best;
        used[best] = 1;
    }
    for (i = 0; cfg_maxplayers - 1 > i; i++) {
        if (empty[order[i]] != 0)
            break;
        if (team_compare_rank(&g_teams[order[i]], &g_teams[order[i + 1]]) == 0) {
            first = i;
            while (cfg_maxplayers - 1 > i
                   && player_compare_rank(&g_players[order[i]], &g_players[order[i + 1]]) == 0)
                i++;
            if (cfg_maxplayers - 1 == i)
                last = i;
            else
                last = i + 1;
            shuffle_ints(order + first, last - first + 1);
        }
    }
    return;
}

/* rankings_timeout (3cc4:04d3) */
int rankings_timeout()
{
    if (time(0) > g_rankings_close_time)
        return 1;
    return 0;
}

/* rankings_draw (3cc4:0523) */
void rankings_draw(Dialog *w)
{
    int side;
    int row_height;
    int x, y;
    int rank;
    int teamw, namew;
    char score[64];
    int i, top;

    top = w->y1 + w->widgets[0]->y1 - 5;
    if (g_round == cfg_maxrounds)
        (*g_fill_rect)(w->x1 + 4, w->y1 + 33, w->x2 - 4,
                       w->y1 + w->widgets[w->count - 1]->y1 - 1, g_color_grey45);
    else {
        (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 2, g_color_light_edge);
        (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 3, g_color_dark_edge);
        side = w->x2 - w->x1 - 8 - text_width(w->widgets[0]->label);
        side >>= 1;
        if (g_rankings_leader_color != -1 && g_rankings_show_teams == 0) {
            (*g_fill_rect)(w->x1 + 4, top + 5, w->x1 + side, top + 16, g_rankings_leader_color);
            (*g_fill_rect)(w->x2 - side, top + 5, w->x2 - 4, top + 16, g_rankings_leader_color);
        }
        draw_sunken_frame(w->x1 + 4, top + 5, w->x1 + side, top + 16);
        draw_sunken_frame(w->x2 - side, top + 5, w->x2 - 4, top + 16);
    }
    if (g_rankings_show_teams == 1) {
        x = w->x1 + 10;
        rank = 1;
        if (g_screen_bottom < 220)
            row_height = 11;
        else
            row_height = 13;
        ranking_column_widths(&namew, &teamw);
        teamw += 10;
        namew += 10;
        for (i = 0; i < cfg_maxplayers; i++)
            if (g_teams[g_team_ranking[i]].members != 0) {
                y = g_round == cfg_maxrounds ? row_height * i + 33 : row_height * i + 25;
                y += w->y1;
                if (i > 0 && team_compare_rank(&g_teams[g_team_ranking[i]],
                                               &g_teams[g_team_ranking[i - 1]]) != 0)
                    rank = i + 1;
                sprintf(g_text_buffer, "#%d", rank);
                draw_text(x, y, g_text_buffer);
                draw_text(x + 20, y, g_teams[g_team_ranking[i]].name);
                sprintf(g_text_buffer, "%d tank%s", g_teams[g_team_ranking[i]].members,
                        g_teams[g_team_ranking[i]].members == 1 ? "" : "s");
                draw_text(x + teamw + 20, y, g_text_buffer);
                sprintf(g_text_buffer, "%d", g_teams[g_team_ranking[i]].rounds);
                draw_text(x + teamw + namew + 20, y, g_text_buffer);
                strcpy(score, bigint_to_string(g_teams[g_team_ranking[i]].get_score()));
                sprintf(g_text_buffer, g_msg_dollars, score);
                draw_text(x + teamw + namew + 45, y, g_text_buffer);
            }
    }
    return;
}

/* rankings_switch_page (3cc4:0927) */
int rankings_switch_page()
{
    if (g_rankings_show_teams == 1)
        g_rankings_show_teams = 0;
    else
        g_rankings_show_teams = 1;
    dialog_switch_to_redraw(g_rankings_dialogs[g_rankings_show_teams]);
    return 0;
}

/* show_rankings (3cc4:0983) */
void show_rankings()
{
    int x, y;
    int namew, teamw;
    int title;
    int buttons[2];
    Dialog *w;
    int humans;
    int row_height;
    Dialog *w2, *w3, *w4, *w5, *w6;
    int title2;
    int buttons2[2];
    Dialog *w7, *w8;
    char score[64];
    int i, n;

    humans = 0;
    black_sky_show(1);
    if (cfg_play_mode != 1) {
        (*g_fill_rect)(g_status_name_x, g_status_y, g_status_name_right - 1, g_status_y + 11,
                       g_color_panel);
        if (g_mass_kill != 0) {
            set_draw_color(g_color_text);
            draw_text(g_status_name_x, g_status_y, g_msg_mass_kill);
        } else if (cfg_team_mode != 0) {
            n = -1;
            for (i = 0; i < cfg_maxplayers; i++)
                if (g_players[i].alive != 0)
                    n = g_players[i].team;
            if (n == -1) {
                set_draw_color(g_color_text);
                draw_text(g_status_name_x, g_status_y, g_msg_no_winner);
            } else {
                set_draw_color(g_color_text);
                draw_text(g_status_name_x, g_status_y, g_teams[n].name);
            }
        } else {
            n = -1;
            for (i = 0; i < cfg_maxplayers; i++)
                if (g_players[i].alive != 0)
                    n = i;
            if (n == -1) {
                set_draw_color(g_color_text);
                draw_text(g_status_name_x, g_status_y, g_msg_no_winner);
            } else {
                set_draw_color(g_players[n].color);
                draw_text(g_status_name_x, g_status_y, g_players[n].name);
            }
        }
    }
    for (i = 0; i < cfg_maxplayers; i++)
        if (g_players[i].computer_type == 0)
            humans++;
    set_all_player_palettes();
    sort_players_by_rank(g_player_ranking, 0);
    if (cfg_team_mode != 0)
        sort_teams_by_rank(g_team_ranking);
    w = dialog_create(0, 0, 0, 0);
    w2 = w;
    w2->f0c = 1;
    if (cfg_team_mode == 0)
        title = dialog_add_label(w, 0, 5, g_round == cfg_maxrounds ? "" : g_msg_rankings,
                                 dialog_ok);
    else
        title = dialog_add_label(w, 0, 5, g_round == cfg_maxrounds ? "" : "Player Rankings",
                                 dialog_ok);
    w3 = w;
    w3->on_draw = rankings_draw;
    x = 10;
    n = 1;
    if (g_screen_bottom < 220)
        row_height = 11;
    else
        row_height = 13;
    ranking_column_widths(&namew, &teamw);
    namew += 10;
    if (teamw > 0)
        teamw += 10;
    for (i = 0; i < cfg_maxplayers; i++) {
        y = g_round == cfg_maxrounds ? row_height * i + 33 : row_height * i + 25;
        if (i > 0 && player_compare_rank(&g_players[g_player_ranking[i]],
                                         &g_players[g_player_ranking[i - 1]]) != 0)
            n = i + 1;
        if (i == 0)
            g_rankings_leader_color = g_players[g_player_ranking[i]].color;
        if (i == 1 && n == 1)
            g_rankings_leader_color = -1;
        sprintf(g_text_buffer, "#%d", n);
        dialog_add_label(w, x, y, g_text_buffer, dialog_ok);
        dialog_add_label(w, x + 20, y, g_players[g_player_ranking[i]].name, dialog_ok);
        if (cfg_team_mode != 0)
            dialog_add_label(w, x + namew + 20, y,
                             g_teams[g_players[g_player_ranking[i]].team].name, dialog_ok);
        sprintf(g_text_buffer, "%d", g_players[g_player_ranking[i]].rounds_won);
        dialog_add_label(w, x + namew + teamw + 20, y, g_text_buffer, dialog_ok);
        strcpy(score, bigint_to_string(g_players[g_player_ranking[i]].get_score()));
        sprintf(g_text_buffer, g_msg_dollars, score);
        dialog_add_label(w, x + namew + teamw + 45, y, g_text_buffer, dialog_ok);
    }
    if (g_round == cfg_maxrounds)
        show_final_scoring(w, &g_players[g_player_ranking[0]], y + row_height + 5);
    else {
        if (cfg_maxrounds - g_round == 1)
            strcpy(g_text_buffer, g_msg_1_round_remains);
        else
            sprintf(g_text_buffer, g_msg_rounds_remain,
                    long_to_string_commas(cfg_maxrounds - g_round));
        strcat(g_text_buffer, ".");
        i = dialog_add_label(w, x, y + row_height, g_text_buffer, dialog_ok);
        n = dialog_add_button(w, 10, row_height * 2 + y + 5, -1, -1, g_msg_go, dialog_ok, 0,
                              (Action)dialog_close_action);
        if (cfg_team_mode != 0) {
            buttons[0] = dialog_add_button(w, 5, row_height * 2 + y + 5, -1, -1, "~Teams",
                                           dialog_ok, 0, (Action)rankings_switch_page);
            buttons[1] = n;
            dialog_add_key(w, 9, dialog_ok, buttons[0], (Action)rankings_switch_page);
        }
        dialog_add_key(w, ' ', dialog_ok, n, (Action)dialog_close_action);
        dialog_add_key(w, 13, dialog_ok, n, (Action)dialog_close_action);
        dialog_fit_size(w, 10);
        dialog_center_widget(w, 0);
        dialog_center_widget(w, i);
        if (cfg_team_mode != 0)
            dialog_spread_widgets(w, buttons, 2);
        else
            dialog_center_widget(w, n);
        w4 = w;
        dialog_center(w4, 0, 0, g_screen_right, g_screen_bottom);
        g_rankings_dialogs[0] = w;
        if (cfg_team_mode != 0) {
            w = dialog_create(0, 0, 0, 0);
            g_rankings_dialogs[1] = w;
            w7 = w;
            w7->f0c = 1;
            dialog_copy_rect(w, g_rankings_dialogs[0]);
            title2 = dialog_add_label(w, g_rankings_dialogs[0]->widgets[title]->x1,
                                      g_rankings_dialogs[0]->widgets[title]->y1,
                                      g_round == cfg_maxrounds ? "" : "Team Rankings", dialog_ok);
            dialog_center_widget(w, title2);
            dialog_add_label(w, g_rankings_dialogs[0]->widgets[i]->x1,
                             g_rankings_dialogs[0]->widgets[i]->y1,
                             g_rankings_dialogs[0]->widgets[i]->label, dialog_ok);
            buttons2[0] = dialog_add_button(w, g_rankings_dialogs[0]->widgets[buttons[0]]->x1,
                              g_rankings_dialogs[0]->widgets[buttons[0]]->y1 + g_box_edge_rows,
                              -1, -1, "~Players", dialog_ok, 0, (Action)rankings_switch_page);
            buttons2[1] = dialog_add_button(w, g_rankings_dialogs[0]->widgets[buttons[1]]->x1,
                              g_rankings_dialogs[0]->widgets[buttons[1]]->y1 + g_box_edge_rows,
                              -1, -1, g_msg_go, dialog_ok, 0, (Action)dialog_close_action);
            dialog_add_key(w, 9, dialog_ok, buttons2[0], (Action)rankings_switch_page);
            dialog_add_key(w, ' ', dialog_ok, buttons2[1], (Action)dialog_close_action);
            dialog_add_key(w, 13, dialog_ok, buttons2[1], (Action)dialog_close_action);
            dialog_spread_widgets(w, buttons2, 2);
            w8 = w;
            w8->on_draw = rankings_draw;
        } else
            g_rankings_show_teams = 0;
        if (humans == 0) {
            g_rankings_close_time = time(0) + 2;
            w5 = w;
            w5->on_idle = rankings_timeout;
            if (cfg_team_mode != 0) {
                w6 = g_rankings_dialogs[0];
                w6->on_idle = rankings_timeout;
            }
        }
        dialog_run(g_rankings_dialogs[g_rankings_show_teams], 0);
        dialog_destroy(g_rankings_dialogs[0]);
        if (cfg_team_mode != 0)
            dialog_destroy(g_rankings_dialogs[1]);
        screen_wipe(g_field_left, g_field_top, g_field_right, g_field_bottom);
        draw_field_frame();
        run_shopping_phase(g_player_ranking);
    }
    return;
}

/* final_toggle_teams (3cc4:131d) */
int final_toggle_teams(Dialog *w, int i)
{
    if (g_rankings_show_teams == 1) {
        g_rankings_show_teams = 0;
        w->widgets[i]->label = "~Teams";
    } else {
        g_rankings_show_teams = 1;
        w->widgets[i]->label = "~Players";
    }
    w->widgets[i]->hotkey = label_hotkey(w->widgets[i]->label);
    rankings_draw(w);
    if (g_rankings_show_teams == 0)
        dialog_redraw_parts(w, 2);
    dialog_update_enabled(w);
    return 0;
}

/* final_toggle_names (3cc4:13dd): player names or computer types */
int final_toggle_names(Dialog *w, int button)
{
    int n;
    char *name;
    int names;
    int i;

    if (strcmp(w->widgets[button]->label, g_msg_name) == 0)
        names = 1;
    else
        names = 0;
    for (n = 0; n < cfg_maxplayers; n++) {
        i = (cfg_team_mode == 0 ? n * 4 : n * 5) + 2;
        if (names != 0)
            name = g_players[g_player_ranking[n]].name;
        else
            name = player_type_name(&g_players[g_player_ranking[n]], 1);
        set_draw_color(g_color_panel);
        draw_text(w->widgets[i]->x1 + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
        set_draw_color(g_color_text);
        delete[] w->widgets[i]->label;
        w->widgets[i]->label = string_new_copy(name);
        draw_text(w->widgets[i]->x1 + w->x1, w->widgets[i]->y1 + w->y1, w->widgets[i]->label);
    }
    if (names != 0) {
        if (cfg_team_mode == 0)
            w->widgets[button]->label = g_msg_type;
        else
            w->widgets[button]->label = "T~ype";
    } else
        w->widgets[button]->label = g_msg_name;
    w->widgets[button]->hotkey = label_hotkey(w->widgets[button]->label);
    dialog_update_enabled(w);
    return 0;
}

/* final_choice_button (3cc4:163b) */
int final_choice_button(Dialog *w, int i)
{
    g_leave_game = w->widgets[i]->value;
    return 1;
}

/* final_rotate_palette (3cc4:1666) */
int final_rotate_palette()
{
    (*g_palette_rotate)(180, 40);
    return 0;
}

/* final_draw_background (3cc4:1686): frames in the colour of the winner */
void final_draw_background(Dialog *w)
{
    int x1, x2;
    int i, n;

    set_setup_background_palette(g_current_player);
    (*g_palette_rotate)(180, 40);
    i = 179;
    n = 1;
    for (;;) {
        if (++i == 220)
            i = 180;
        set_draw_color(i);
        if (w->x1 - n < 0)
            break;
        if (w->x2 + n > g_screen_right)
            break;
        if (w->y1 - n < 0)
            break;
        if (w->y2 + n > g_screen_bottom)
            break;
        draw_frame(w->x1 - n, w->y1 - n, w->x2 + n, w->y2 + n);
        n++;
    }
    x1 = w->x1 - n;
    if (x1 < 0)
        x1 = 0;
    x2 = w->x2 + n;
    if (x2 > g_screen_right)
        x2 = g_screen_right;
    for (i = 0; w->x1 - n >= i; i++)
        (*g_vline)(i, 0, g_screen_bottom, g_color_black);
    for (i = 0; w->y1 - n >= i; i++)
        (*g_hline)(x1, x2, i, g_color_black);
    for (i = w->y2 + n; i <= g_screen_bottom; i++)
        (*g_hline)(x1, x2, i, g_color_black);
    for (i = w->x2 + n; i <= g_screen_right; i++)
        (*g_vline)(i, 0, g_screen_bottom, g_color_black);
    set_draw_color(g_color_white);
    n = (g_screen_right - text_width(g_msg_final_scoring) * 2 - 4) / 2;
    draw_title_text(n, w->y1 + 5, g_msg_final_scoring);
}

/* any_computer_players (3cc4:189e) */
int any_computer_players()
{
    int i;

    for (i = 0; i < cfg_maxplayers; i++)
        if (g_players[i].computer_type != 0)
            return 1;
    return 0;
}

/* final_players_shown (3cc4:18cf) */
int final_players_shown()
{
    if (g_rankings_show_teams == 1)
        return 0;
    return 1;
}

/* show_final_scoring (3cc4:18ef) */
void show_final_scoring(Dialog *w, Player *p, int y)
{
    int buttons[4];
    Dialog *w2, *w3, *w4;
    int n;

    g_current_player = p;
    w2 = w;
    w2->on_draw = final_draw_background;
    n = 2;
    buttons[0] = dialog_add_button(w, 10, y, -1, -1, g_msg_quit, dialog_ok, 0,
                                   (Action)final_choice_button);
    buttons[1] = dialog_add_button(w, 10, y, -1, -1, g_msg_new_game_button, dialog_ok, 1,
                                   (Action)final_choice_button);
    if (any_computer_players() != 0) {
        if (cfg_team_mode != 0)
            buttons[n++] = dialog_add_button(w, 10, y, -1, -1, "T~ype", final_players_shown, 0,
                                             (Action)final_toggle_names);
        else
            buttons[n++] = dialog_add_button(w, 10, y, -1, -1, g_msg_type, final_players_shown, 0,
                                             (Action)final_toggle_names);
    }
    if (cfg_team_mode != 0) {
        buttons[n++] = dialog_add_button(w, 10, y, -1, -1, "~Players", dialog_ok, 0,
                                         (Action)final_toggle_teams);
        if (g_rankings_show_teams == 0) {
            w->widgets[buttons[n - 1]]->label = "~Teams";
            w->widgets[buttons[n - 1]]->hotkey = label_hotkey(w->widgets[buttons[n - 1]]->label);
        }
    }
    dialog_fit_size(w, 10);
    dialog_center_widget(w, 0);
    dialog_spread_widgets(w, buttons, n);
    w3 = w;
    w3->on_idle = final_rotate_palette;
    w4 = w;
    dialog_center(w4, 0, 0, g_screen_right, g_screen_bottom);
    dialog_run(w, 0);
    dialog_destroy(w);
    return;
}
