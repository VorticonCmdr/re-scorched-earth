/* comments.cpp -- what the tanks say (Ghidra segment 2144). "comments.cpp" is
 * the original name.
 *
 *     BCC -c -ml -N -v -vi comments.cpp
 */
#include <bios.h>
#include <new.h>
#include <stdio.h>
#include <string.h>
#include "player.h"

class CommentGenerator {                     /* 6 bytes */
public:
    int  count;
    char **lines;

    CommentGenerator();
    ~CommentGenerator();
    char *random();
    int  load(char *file);
};

extern int  g_fast_mode;                /* 0x50f0 */
extern int  cfg_talking_tanks;          /* 0x5118 */
extern int  cfg_talk_probability;       /* 0x511a */
extern int  cfg_talk_delay;             /* 0x511c */
extern int  g_registered;               /* 0x5198 */
extern char cfg_attack_comments[];      /* 0xecd8 */
extern char cfg_die_comments[];         /* 0xed18 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_field_right;              /* 0xef3c */
extern int  g_field_left;               /* 0xef42 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_vline)(int x, int y1, int y2, int color);       /* 0xef10 */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

extern void assert_failed(char *file, long line);               /* 0x1d0b:00da */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern char *save_screen_area(int x1, int y1, int x2, int y2);  /* 0x3ed0:000d */
extern void restore_screen_area(char *area);                    /* 0x3ed0:01f4 */
extern void out_of_memory();                                    /* 0x3f15:0004 */
extern char *string_new_copy(const char *s);                    /* 0x3f15:000e */
extern void pointer_show();                                     /* 0x44e7:0147 */
extern void pointer_hide();                                     /* 0x44e7:01c5 */
extern void draw_text(int x, int y, char *fmt, ...);            /* 0x4589:0684 */
extern int  text_width(const char *s);                          /* 0x4589:0b87 */

void tank_say(Player *p, char *s);
void wait_bios_ticks(int n);

int  g_comments_not_loaded = 1;         /* 0x0128 */
CommentGenerator g_attack_comments;          /* 0xcc8e */
CommentGenerator g_die_comments;             /* 0xcc94 */

/* comment_list_construct (2144:0009) */
CommentGenerator::CommentGenerator()
{
    count = 0;
}

/* comment_list_destruct (2144:004d) */
CommentGenerator::~CommentGenerator()
{
    int i;

    for (i = 0; i < count; i++)
        delete lines[i];
    delete lines;
}

/* comment_list_random (2144:00c9) */
char *CommentGenerator::random()
{
    if (count == 0)
        return "";
    return lines[random_below(count)];
}

/* comment_list_load (2144:0110) */
int CommentGenerator::load(char *file)
{
    FILE *f;
    char *p;
    char line[80];
    int i;

    count = 0;
    if (strlen(file) == 0)
        return -1;
    f = fopen(file, "rt");
    if (f == 0)
        return -1;
    while (fgets(line, 80, f) != 0)
        count++;
    fseek(f, 0L, SEEK_SET);
    lines = new char *[count];
    if (lines == 0) {
        count = 0;
        fclose(f);
        return -1;
        return -1;
    }
    for (i = 0; i < count; i++) {
        fgets(line, 80, f);
        p = strchr(line, '\n');
        if (p != 0)
            *p = 0;
        lines[i] = string_new_copy(line);
        if (lines[i] == 0) {
            while (--i >= 0)
                delete lines[i];
            delete lines;
            count = 0;
            fclose(f);
            return -1;
        }
    }
    fclose(f);
    return count;
}

/* load_comment_files (2144:02c7) */
void load_comment_files()
{
    g_comments_not_loaded = 0;
    set_new_handler(0);
    g_attack_comments.load(cfg_attack_comments);
    g_die_comments.load(cfg_die_comments);
    set_new_handler(out_of_memory);
}

/* say_die_comment (2144:0315) */
void say_die_comment(Player *p)
{
    char *s;

    if (g_comments_not_loaded != 0)
        load_comment_files();
    s = g_die_comments.random();
    if (*s != 0)
        tank_say(p, s);
    return;
}

/* say_attack_comment (2144:0361) */
void say_attack_comment(Player *p)
{
    static char *g_register_lines[10] = {          /* 0x012a */
        "Register Scorch!",
        "Pay for Scorch!",
        "Support Shareware!",
        "Send a check to Sprig!",
        "Buy now, play later!"
        "Scorch is Shareware!",
        "Don't forget to register!",
        "What more do you want for $20?",
        "Wow, only 20 bucks!",
        "A registered user is a happy user... be happy!",
        "Registering shareware is cool."
    };
    char *s;

    if (p == 0) {
        assert_failed("comments.cpp", 143L);
        return;
    }
    if (g_comments_not_loaded != 0)
        load_comment_files();
    if (g_registered == 0 && p->computer_type != 0 && p->target->computer_type == 0
        && random_below(100) == 2) {
        int saved;

        saved = cfg_talking_tanks;
        cfg_talking_tanks = 1;
        tank_say(p, g_register_lines[random_below(10)]);
        cfg_talking_tanks = saved;
        return;
    }
    s = g_attack_comments.random();
    if (*s != 0)
        tank_say(p, s);
    return;
}

/* draw_speech_box (2144:042c) */
void draw_speech_box(int x1, int y1, int x2, int y2)
{
    (*g_vline)(x1, y1 + 1, y2 - 1, g_color_black);
    (*g_vline)(x2, y1 + 1, y2 - 1, g_color_black);
    (*g_hline)(x1 + 1, x2 - 1, y1, g_color_black);
    (*g_hline)(x1 + 1, x2 - 1, y2, g_color_black);
    (*g_fill_rect)(x1 + 1, y1 + 1, x2 - 1, y2 - 1, g_color_white);
    return;
}

/* tank_say (2144:04bd) */
void tank_say(Player *p, char *s)
{
    int x, width, y;
    char *background;

    if (cfg_talking_tanks == 0 || cfg_talk_probability == 0 || g_fast_mode != 0)
        return;
    if (random_below(100) >= cfg_talk_probability)
        return;
    if (strlen(s) == 0)
        return;
    width = text_width(s);
    x = p->x - width / 2;
    y = p->y - 19;
    if (g_field_left + 4 >= x)
        x = g_field_left + 5;
    else if (x + width > g_field_right - 10)
        x = g_field_right - width - 11;
    pointer_hide();
    background = save_screen_area(x - 3, y - 1, x + width + 2, y + 12);
    draw_speech_box(x - 3, y - 1, x + width + 2, y + 12);
    set_draw_color(g_color_black);
    draw_text(x, y, s);
    wait_bios_ticks(cfg_talk_delay);
    restore_screen_area(background);
    pointer_show();
    return;
}

/* wait_bios_ticks (2144:05f3) */
void wait_bios_ticks(int n)
{
    long end;

    end = biostime(0, 0L) + n;
    while (biostime(0, 0L) < end)
        ;
}

/* init_comment_lists (2144:0667) and exit_comment_lists (2144:06a5) are made by
 * the compiler. */
