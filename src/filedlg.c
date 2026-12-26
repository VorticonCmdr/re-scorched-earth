/* filedlg.c -- file name box, error box, Save Game, Restore Game (400b).
 *
 *     BCC -c -ml -N -v filedlg.c
 */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <io.h>

struct widget {
    char _p00[0x0c];
    int  hotkey;                        /* +0x0c */
    int  value;                         /* +0x0e */
    char _p10[6];
    char *input;                        /* +0x16 */
    char _p1a[0x2e];
    int  x1, y1, x2, y2;                /* +0x48 */
};
struct dialog {
    int  x1, y1, x2, y2;                /* +0x00 */
    char _p08[0x0c];
    void (*on_draw)();                  /* +0x14 */
    int  (*on_key)();                   /* +0x18 */
    char _p1c[4];
    struct widget *widgets[1];          /* +0x20 */
};
struct player { char _p00[0xca]; };

extern struct player g_players[];       /* 0xd568 */
extern struct { char _p00[12]; } g_player_keys[];     /* 0xe2c8 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_round;                    /* 0xe342 */
extern int  cfg_maxrounds;                /* 0x5160 */
extern int  g_leave_game;               /* 0x50f6 */
extern char g_text_buffer[];            /* 0xe05e */

char *g_save_signature = "scorch";      /* 0x6120: 6 characters */
int g_file_answer;                      /* 0xec54 */
int g_file_field;                       /* 0xec56 */
int g_file_has_name;                    /* 0xec58 */
char g_file_name[18];                   /* 0xec5a */
extern char *g_msg_cannot_open;      /* 0x239c */
extern char *g_msg_file;                /* 0x23c8 */
extern char *g_msg_ask_overwrite;       /* 0x23cc */
extern char *g_msg_cannot_save;         /* 0x23d4 */
extern char *g_msg_no_such_file;        /* 0x23d8 */
extern char *g_msg_cancel;              /* 0x23dc */
extern char *g_msg_error;               /* 0x23e0 */
extern char *g_msg_save_title;          /* 0x23e4 */
extern char *g_msg_restore_title;       /* 0x23e8 */
extern char *g_msg_save;                /* 0x23ec */
extern char *g_msg_restore;             /* 0x23f0 */
extern char *g_msg_not_a_save;          /* 0x23f4 */
extern char *g_msg_wrong_version;       /* 0x23f8 */
extern char *g_msg_ok;                  /* 0x2318 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_screen_right, g_screen_bottom;
extern void (*g_hline)();               /* 0xef0c */

extern struct dialog *dialog_create();  /* 0x3f19:00e2 */
extern void dialog_center();            /* 0x3f19:019c */
extern void dialog_destroy();           /* 0x3f19:024c */
extern int  dialog_run();               /* 0x3f19:045d */
extern int  dialog_ok();                /* 0x3f19:17d0 */
extern int  dialog_add_label();         /* 0x3f19:2577 */
extern int  dialog_add_key();           /* 0x3f19:2862 */
extern int  dialog_add_button();        /* 0x3f19:2a9b */
extern void dialog_center_widget();     /* 0x3f19:2c62 */
extern int  dialog_add_text_field();    /* 0x3f19:30be */
extern void dialog_fit_size();          /* 0x3f19:36db */
extern void dialog_update_enabled();    /* 0x3f19:37bc */
extern void dialog_spread_widgets();    /* 0x3f19:4808 */
extern void dialog_push_key();          /* 0x3f19:4d6a */
extern int  is_filename_char();          /* 0x34ed:0066 */
extern int  file_exists();              /* 0x146a:0470 */
extern int  ask_yes_no();               /* 0x3891:062b */
extern void player_save();              /* 0x2a16:04bf */
extern void player_load();              /* 0x2a16:05a2 */
extern void beep();                     /* 0x4571:0007 */

/* file_dialog_draw (400b:000f): the separating line under the title */
void file_dialog_draw(w)
struct dialog *w;
{
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 2, g_color_light_edge);
    (*g_hline)(w->x1 + 5, w->x2 - 5, w->y1 + w->widgets[0]->y2 + 3, g_color_dark_edge);
}

/* file_dialog_button (400b:008b) */
int file_dialog_button(w, i)
struct dialog *w;
int i;
{
    g_file_answer = w->widgets[i]->value;
    return 1;
}

/* file_dialog_check_name (400b:00b6): Save needs a name */
int file_dialog_check_name(w)
struct dialog *w;
{
    int old;

    old = g_file_has_name;
    if (strlen(w->widgets[g_file_field]->input) > 0)
        g_file_has_name = 1;
    else
        g_file_has_name = 0;
    if (old != g_file_has_name)
        dialog_update_enabled(w);
    return 0;
}

/* file_dialog_has_name (400b:0119) */
int file_dialog_has_name()
{
    return g_file_has_name;
}

/* ask_file_name (400b:012e): 0 if cancelled */
char *ask_file_name(title, button)
char *title, *button;
{
    struct dialog *w;
    int buttons[2];
    struct dialog *w2, *w3, *w4;

    g_file_answer = 0;
    g_file_has_name = 0;
    w = dialog_create(0, 0, 0, 0);
    dialog_add_label(w, 0, 5, title, dialog_ok);
    w2 = w;
    w2->on_draw = file_dialog_draw;
    w3 = w;
    w3->on_key = file_dialog_check_name;
    g_file_field = dialog_add_text_field(w, 15, 25, g_msg_file, dialog_ok, 0L,
                                         is_filename_char, 15);
    buttons[0] = dialog_add_button(w, 10, 45, -1, -1, button, file_dialog_has_name, 1,
                                   file_dialog_button);
    buttons[1] = dialog_add_button(w, 40, 45, -1, -1, g_msg_cancel, dialog_ok, 0,
                                   file_dialog_button);
    dialog_add_key(w, 13, file_dialog_has_name, buttons[0], file_dialog_button);
    dialog_fit_size(w, 10);
    dialog_center_widget(w, 0);
    dialog_center_widget(w, g_file_field);
    dialog_spread_widgets(w, buttons, 2);
    w4 = w;
    dialog_center(w4, 0, 0, g_screen_right, g_screen_bottom);
    dialog_push_key(w->widgets[g_file_field]->hotkey);
    dialog_run(w, 1);
    strcpy(g_file_name, w->widgets[g_file_field]->input);
    dialog_destroy(w);
    return g_file_answer == 0 ? 0 : g_file_name;
}

/* show_error_message (400b:033a) */
void show_error_message(char *format, ...)
{
    struct dialog *w;
    va_list args;
    int button;
    struct dialog *w2, *w3;

    va_start(args, format);
    vsprintf(g_text_buffer, format, args);
    w = dialog_create(0, 0, 0, 0);
    dialog_add_label(w, 0, 5, g_msg_error, dialog_ok);
    w2 = w;
    w2->on_draw = file_dialog_draw;
    dialog_add_label(w, 15, 25, g_text_buffer, dialog_ok);
    button = dialog_add_button(w, 10, 45, -1, -1, g_msg_ok, dialog_ok, 0, file_dialog_button);
    dialog_add_key(w, 13, dialog_ok, button, file_dialog_button);
    dialog_fit_size(w, 10);
    dialog_center_widget(w, 0);
    dialog_center_widget(w, 1);
    dialog_center_widget(w, 2);
    w3 = w;
    dialog_center(w3, 0, 0, g_screen_right, g_screen_bottom);
    dialog_run(w, 1);
    dialog_destroy(w);
}

/* save_game (400b:04ab) */
void save_game()
{
    FILE *f;
    char *name;
    int version, format, size;
    int i;

    version = 150;
    format = 24;
    size = sizeof(struct player);
    do {
        name = ask_file_name(g_msg_save_title, g_msg_save);
        if (name == 0)
            return;
        if (file_exists(name)) {
            sprintf(g_text_buffer, g_msg_ask_overwrite, name);
            if (ask_yes_no(g_text_buffer))
                unlink(name);
        }
    } while (file_exists(name));
    f = fopen(name, "ab");
    if (f == 0) {
        beep(200, 40);
        show_error_message(g_msg_cannot_save, name);
        return;
    }
    fwrite(g_save_signature, 1, 6, f);
    fwrite(&format, 2, 1, f);
    fwrite(&version, 2, 1, f);
    fwrite(&size, 2, 1, f);
    fwrite(&cfg_maxplayers, 2, 1, f);
    fwrite(g_player_keys, 12, cfg_maxplayers, f);
    for (i = 0; i < cfg_maxplayers; i++)
        player_save(&g_players[i], f);
    fwrite(&g_round, 2, 1, f);
    fwrite(&cfg_maxrounds, 2, 1, f);
    fclose(f);
    return;
}

/* load_game (400b:0686) */
void load_game()
{
    FILE *f;
    int version, size, format;
    char *name;
    char signature[6];
    int i;

    name = 0;
    do {
        if (name != 0) {
            beep(200, 40);
            show_error_message(g_msg_no_such_file, name);
        }
        name = ask_file_name(g_msg_restore_title, g_msg_restore);
        if (name == 0)
            return;
    } while (!file_exists(name));
    f = fopen(name, "rb");
    if (f == 0) {
        beep(200, 40);
        show_error_message(g_msg_cannot_open, name);
        return;
    }
    fread(signature, 1, 6, f);
    fread(&format, 2, 1, f);
    if (strncmp(signature, g_save_signature, 6) != 0 || format != 24) {
        fclose(f);
        beep(200, 40);
        show_error_message(g_msg_not_a_save, name);
        return;
    }
    fread(&version, 2, 1, f);
    fread(&size, 2, 1, f);
    if (version != 150 || size != sizeof(struct player)) {
        fclose(f);
        beep(200, 40);
        show_error_message(g_msg_wrong_version, name);
        return;
    }
    fread(&cfg_maxplayers, 2, 1, f);
    fread(g_player_keys, 12, cfg_maxplayers, f);
    for (i = 0; i < cfg_maxplayers; i++)
        player_load(&g_players[i], f);
    fread(&g_round, 2, 1, f);
    fread(&cfg_maxrounds, 2, 1, f);
    fclose(f);
    g_leave_game = 2;
    return;
}
