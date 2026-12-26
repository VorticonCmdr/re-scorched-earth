/* sysmenu.c -- the System Menu and the Yes/No box (Ghidra segment 4891).
 *
 *     BCC -c -ml -N -v sysmenu.c
 */

struct widget {
    int  type;                          /* +0x00: 1, 5 = with a text column */
    char _p02[0x0c];
    int  value;                         /* +0x0e */
    char _p10[0x38];
    int  x1, y1, x2, y2;                /* +0x48 */
};
struct dialog {
    int  x1, y1, x2, y2;                /* +0x00 */
    int  count;                         /* +0x08 */
    int  f0a;
    int  f0c;                           /* +0x0c */
    char _p0e[6];
    void (*on_draw)();                  /* +0x14 */
    char _p18[8];
    struct widget *widgets[1];          /* +0x20 */
};

extern int  g_traces_on_screen;              /* 0x50f8: shot traces on screen */
extern int  g_in_round;                 /* 0x50e2 */
extern int  g_mass_kill;                /* 0xe1e2 */
extern int  g_game_running;             /* 0x51a0 */
extern int  g_leave_game;               /* 0x50f6 */
extern int  g_can_reassign;             /* 0x519e */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  cfg_sound;                  /* 0xef46 */
extern int  cfg_fly_sound;              /* 0x5146 */

int g_saved_fly_sound = -1;             /* 0x648e: -1 = not saved yet */
int g_yes_no_answer;                    /* 0xee46 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_screen_right, g_screen_bottom;
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern char *g_msg_system_menu;         /* 0x2224 */
extern char *g_msg_clear_screen;        /* 0x2228 */
extern char *g_msg_mass_kill_button;           /* 0x222c */
extern char *g_msg_quit_game;                /* 0x2230 */
extern char *g_msg_reassign;            /* 0x2238 */
extern char *g_msg_reassign_teams;      /* 0x223c */
extern char *g_msg_save_game;           /* 0x2240 */
extern char *g_msg_restore_game;        /* 0x2244 */
extern char *g_msg_new_game;            /* 0x2248 */
extern char *g_msg_sound;               /* 0x2158 */
extern char *g_msg_yes;                 /* 0x2250 */
extern char *g_msg_no;                  /* 0x2254 */
extern char *g_msg_ask_quit;            /* 0x2258 */
extern char *g_msg_ask_new_game;        /* 0x225c */
extern char *g_msg_ask_mass_kill;       /* 0x2260 */
extern int  (*g_get_pixel)();           /* 0xeef8 */
extern void (*g_hline)();               /* 0xef0c */

extern struct dialog *dialog_create();  /* 0x3f19:00e2 */
extern void dialog_center();            /* 0x3f19:019c */
extern void dialog_destroy();           /* 0x3f19:024c */
extern void dialog_restore_background();/* 0x3f19:033b */
extern int  dialog_run();               /* 0x3f19:045d */
extern int  dialog_ok();                /* 0x3f19:17d0 */
extern int  dialog_add_label();         /* 0x3f19:2577 */
extern int  dialog_add_button();        /* 0x3f19:2a9b */
extern void dialog_center_widget();     /* 0x3f19:2c62 */
extern int  dialog_add_checkbox();      /* 0x3f19:2f39 */
extern void dialog_fit_size();          /* 0x3f19:36db */
extern void dialog_spread_widgets();    /* 0x3f19:4808 */
extern void reassign_players_dialog();  /* 0x2e76:0650 */
extern void configure_teams_dialog();   /* 0x3a4c:0646 */
extern void save_game();                /* 0x300b:04ab */
extern void load_game();                /* 0x300b:0686 */
extern void quit_program();             /* 0x23a1:054a */
extern void remove_all_projectiles();   /* 0x1a4a:0a90 */
extern int  kb_set_mode();              /* 0x21e6:0039 */
extern int  kb_poll_scan();             /* 0x21e6:0220 */
extern int  pointer_get();              /* 0x44e7:0533 */
extern void speaker_off();              /* 0x4571:0168 */
extern int  text_width();               /* 0x4589:0b87 */
extern void draw_sky_pixel();           /* 0x32c2:1519 */
extern void debug_printf();             /* 0x3e60:000d */
void clear_traces(), sysmenu_mass_kill(), sysmenu_quit(), sysmenu_new_game();
int ask_yes_no();

/* sysmenu_can_clear (4891:0001) */
int sysmenu_can_clear()
{
    return g_traces_on_screen;
}

/* sysmenu_can_mass_kill (4891:0016): during a round, once */
int sysmenu_can_mass_kill()
{
    if (g_in_round != 0 && g_mass_kill == 0)
        return 1;
    return 0;
}

/* sysmenu_can_new_game (4891:003d) */
int sysmenu_can_new_game()
{
    if (g_game_running != 0 && g_leave_game == 0)
        return 1;
    return 0;
}

/* sysmenu_can_reassign (4891:0064) */
int sysmenu_can_reassign()
{
    return g_can_reassign;
}

/* sysmenu_can_save (4891:0079): in a game but not during a round */
int sysmenu_can_save()
{
    return g_can_reassign != 0 && g_in_round == 0;
}

/* sysmenu_can_restore (4891:00a0) */
int sysmenu_can_restore()
{
    return !g_leave_game;
}

/* sysmenu_button (4891:00ba) */
int sysmenu_button(w, i)
struct dialog *w;
int i;
{
    dialog_restore_background(w);
    switch (w->widgets[i]->value) {
    case 0:
        clear_traces();
        break;
    case 1:
        sysmenu_mass_kill();
        break;
    case 2:
        sysmenu_quit();
        break;
    case 3:
        reassign_players_dialog();
        break;
    case 4:
        sysmenu_new_game();
        break;
    case 5:
        save_game();
        break;
    case 6:
        load_game();
        break;
    case 7:
        configure_teams_dialog();
        break;
    }
    return 2;
}

/* sysmenu_draw_line (4891:0145) */
void sysmenu_draw_line(w)
struct dialog *w;
{
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 2, g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 3, g_color_dark_edge);
}

/* sysmenu_can_reassign_teams (4891:01c1) */
int sysmenu_can_reassign_teams()
{
    return g_can_reassign != 0 && cfg_team_mode != 0;
}

/* system_menu (4891:01e8) */
void system_menu()
{
    int old_mode;
    struct dialog *w;
    int sound, i;
    struct dialog *w2, *w3;
    register int row, x;

    if (g_screen_bottom <= 200)
        row = 20;
    else
        row = 24;
    if (cfg_sound != 0)
        speaker_off();
    w = dialog_create(0, 0, 0, 0);
    dialog_add_label(w, 0, 5, g_msg_system_menu, dialog_ok);
    w2 = w;
    w2->on_draw = sysmenu_draw_line;
    dialog_add_button(w, 10, row + 5, -1, -1, g_msg_clear_screen, sysmenu_can_clear, 0,
                      sysmenu_button);
    dialog_add_button(w, 10, row * 2 + 5, -1, -1, g_msg_mass_kill_button, sysmenu_can_mass_kill, 1,
                      sysmenu_button);
    dialog_add_button(w, 10, row * 3 + 5, -1, -1, g_msg_reassign, sysmenu_can_reassign, 3,
                      sysmenu_button);
    dialog_add_button(w, 10, row * 4 + 5, -1, -1, g_msg_reassign_teams,
                      sysmenu_can_reassign_teams, 7, sysmenu_button);
    sound = dialog_add_checkbox(w, 10, row * 5 + 5, g_msg_sound, dialog_ok, cfg_sound);
    x = 0;
    for (i = 0; w->count > i; i++)
        if ((w->widgets[i]->type == 1 || w->widgets[i]->type == 5) && w->widgets[i]->x2 > x)
            x = w->widgets[i]->x2;
    x += 10;
    dialog_add_button(w, x, row + 5, -1, -1, g_msg_save_game, sysmenu_can_save, 5,
                      sysmenu_button);
    dialog_add_button(w, x, row * 2 + 5, -1, -1, g_msg_restore_game, sysmenu_can_restore, 6,
                      sysmenu_button);
    dialog_add_button(w, x, row * 3 + 5, -1, -1, g_msg_new_game, sysmenu_can_new_game, 4,
                      sysmenu_button);
    dialog_add_button(w, x, row * 4 + 5, -1, -1, g_msg_quit_game, dialog_ok, 2, sysmenu_button);
    dialog_fit_size(w, 10);
    dialog_center_widget(w, 0);
    w3 = w;
    dialog_center(w3, 0, 0, g_screen_right, g_screen_bottom);
    old_mode = kb_set_mode(1);
    dialog_run(w, 1);
    kb_set_mode(old_mode);
    cfg_sound = w->widgets[sound]->value;
    dialog_destroy(w);
    if (g_saved_fly_sound == -1)
        g_saved_fly_sound = cfg_fly_sound;
    if (cfg_sound == 0)
        cfg_fly_sound = 0;
    else
        cfg_fly_sound = g_saved_fly_sound;
    while (kb_poll_scan() != 0x80)
        ;
    while (pointer_get(0L, 0L) != 0)
        ;
    return;
}

/* sysmenu_quit (4891:0561) */
void sysmenu_quit()
{
    if (ask_yes_no(g_msg_ask_quit))
        quit_program();
    return;
}

/* sysmenu_new_game (4891:058c) */
void sysmenu_new_game()
{
    if (g_leave_game != 0)
        return;
    if (ask_yes_no(g_msg_ask_new_game)) {
        g_leave_game = 1;
        remove_all_projectiles();
    }
    return;
}

/* sysmenu_mass_kill (4891:05c6) */
void sysmenu_mass_kill()
{
    if (g_mass_kill != 0)
        return;
    if (ask_yes_no(g_msg_ask_mass_kill)) {
        g_mass_kill = 1;
        remove_all_projectiles();
    }
    return;
}

/* yes_no_button (4891:0600) */
int yes_no_button(w, i)
struct dialog *w;
int i;
{
    g_yes_no_answer = w->widgets[i]->value;
    return 1;
}

/* ask_yes_no (4891:062b) */
int ask_yes_no(question)
char *question;
{
    struct dialog *w;
    int buttons[2];
    struct dialog *w2, *w3;
    register int width, n;

    width = text_width(question) + 20;
    n = text_width(g_msg_yes) + text_width(g_msg_no) + 30;
    if (n > width)
        width = n;
    w = dialog_create(0, 0, width, 53);
    w2 = w;
    w2->f0c = 1;
    w3 = w;
    dialog_center(w3, 0, 0, g_screen_right, g_screen_bottom);
    dialog_center_widget(w, dialog_add_label(w, 0, 10, question, dialog_ok));
    buttons[0] = dialog_add_button(w, 0, 27, -1, -1, g_msg_yes, dialog_ok, 1, yes_no_button);
    buttons[1] = dialog_add_button(w, 0, 27, -1, -1, g_msg_no, dialog_ok, 0, yes_no_button);
    dialog_spread_widgets(w, buttons, 2);
    dialog_run(w, 1);
    dialog_destroy(w);
    return g_yes_no_answer;
}

/* clear_traces (4891:0795) */
void clear_traces()
{
    int c;
    register int x, y;

    for (y = g_field_top; y <= g_field_bottom; y++)
        for (x = g_field_left; x <= g_field_right; x++) {
            c = (*g_get_pixel)(x, y);
            if (c >= 0x6e && c <= 0x77)
                draw_sky_pixel(x, y);
        }
    g_traces_on_screen = 0;
    return;
}

/* debug_print_and_poll (4891:07ee): nothing calls it */
int debug_print_and_poll(text)
char *text;
{
    debug_printf("%s\n", text);
    return kb_poll_scan();
}
