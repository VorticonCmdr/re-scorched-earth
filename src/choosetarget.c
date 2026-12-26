/* choosetarget.c -- the "Choose Target" dialog module (Ghidra segment 1a69).
 *
 *     BCC -c -ml -N -v choosetarget.c       (-N on; DOS name CHOOSETA.C)
 *
 * Module functions (seg 1a69, in order): choose_target_dialog (0002),
 * target_nth_tank (02b1).  Both reconstructed.
 *
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CHOOSETA.OBJ CHOOSETA_TEXT 1a69:0002 0x2af 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CHOOSETA.OBJ CHOOSETA_TEXT 1a69:02b1 0x148 0x2af
 */

struct player {
    char _a[0x0e];
    int x;                  /* +0x0e : tank x (screen column) */
    int y;                  /* +0x10 : tank y */
    char _b[0x06];          /* 0x12 .. 0x17 */
    int alive;              /* +0x18 */
    char _c[0x20];          /* 0x1a .. 0x39 */
    int target_x;           /* +0x3a : copy of the chosen target's x */
    int target_y;           /* +0x3c : copy of the chosen target's y */
    char _d[0x62];          /* 0x3e .. 0x9f */
    int index;              /* +0xa0 : player number 0..9 */
    char _e[0x0c];          /* 0xa2 .. 0xad */
    struct player *target;  /* +0xae : far ptr to the chosen target (+0xae/+0xb0) */
    char _f[0x18];          /* 0xb2 .. 0xc9 : pad to the 0xca record size */
};

extern struct player g_players[10];     /* 0xd568, records of 0xca bytes */
extern struct player *g_current_player;  /* 0x5182 */
extern int cfg_maxplayers;               /* 0x50d4 */
extern int g_living_players;             /* 0xe340 */
extern int g_field_right;                /* 0xef3c */
extern int next_player();                /* 3a16:1606 (&pos, &out) */

extern int g_field_left;                 /* 0xef42 */
extern int g_field_top;                  /* 0xef40 */
extern int g_field_bottom;               /* 0xef38 */
extern int g_screen_right;               /* 0xef3e */
extern int g_screen_bottom;              /* 0xef3a */
extern int g_key_modifiers;              /* 0xd0b2 */
extern char far *g_msg_choose_target;    /* 0x22a0 */
extern int g_dirt_red;                   /* 0xdd4c (terrain-target sentinel address) */
extern int (*g_get_pixel)(int x, int y); /* 0xeef8 */

/* the dialog window handle the toolkit hands back (only +2/+6 are touched) */
struct twin {
    char _0[2];
    int  f2;                /* +0x02 */
    char _4[2];
    int  f6;                /* +0x06 */
};

/* the 3f19 window toolkit, the 44e7 mouse/input layer, and friends.  Every one
 * of these is an external segment, so its call is a masked relocation; only arg
 * count/order and the literal args carry bytes. */
extern struct twin far *dialog_create(int a, int b, int c, int d);               /* 3f19:00e2 */
extern int  dialog_add_label(struct twin far *w, int x, int y, char far *text, void far *t); /* 3f19:2577 */
extern void dialog_fit_size(struct twin far *w, int a);                         /* 3f19:36db */
extern void dialog_center_widget(struct twin far *w, int h);                      /* 3f19:2c62 */
extern void dialog_center(struct twin far *w, int a, int b, int r, int bot);     /* 3f19:019c */
extern void dialog_open(struct twin far *w);                                   /* 3f19:17da */
extern void dialog_restore_background(struct twin far *w);                                   /* 3f19:033b */
extern void dialog_destroy(struct twin far *w);                                  /* 3f19:024c */
extern void far dialog_ok();         /* 3f19:17d0: title/callback far ptr */
extern void pointer_show(void);       /* 44e7:0147 */
extern void pointer_hide(void);      /* 44e7:01c5 */
extern void pointer_update(void);           /* 44e7:0213 */
extern int  pointer_get(int far *px, int far *py); /* 44e7:0533 (buttons; fills x,y) */
extern int  kb_poll_scan(void);             /* 21e6:0220 */
extern int  scancode_to_char(int key, int mods); /* 465a:0013 */
extern struct player *nearest_tank(int x, int y, int r); /* 1fa0:0091 */
extern void beep(int freq, int dur);  /* 4571:0007 */

struct player *target_nth_tank();   /* defined below, called from the dialog */

/* choose_target_dialog (1a69:0002): the "Choose Target" box.  Left click sets an
 * exact aim point, right click locks onto the nearest tank, a digit key picks a
 * tank by number.  Writes the current player's target / target_x / target_y. */
void choose_target_dialog()
{
    struct twin far *win;       /* [bp-4]/[bp-2] */
    int h;                      /* [bp-6]  */
    int color;                  /* [bp-8]  */
    int mx;                     /* [bp-0xa] */
    int my;                     /* [bp-0xc] */
    int buttons;                /* [bp-0xe] */
    struct twin far *scr;       /* [bp-0x12]/[bp-0x10] */
    register int flag;          /* di */
    register int ev;            /* si */

    g_current_player->target = 0;
    win = dialog_create(0, 0, 0, 0);
    h = dialog_add_label(win, 0, 8, g_msg_choose_target, dialog_ok);
    dialog_fit_size(win, 8);
    dialog_center_widget(win, h);
    scr = win;
    dialog_center(scr, 0, 0, g_screen_right, g_screen_bottom);
    win->f6 = win->f6 - win->f2 + g_field_top;
    win->f2 = g_field_top;
    dialog_open(win);
    pointer_show();

    flag = 0;
    while (kb_poll_scan() != 0x80)
        ;
    while (pointer_get((int far *) 0, (int far *) 0) != 0)
        ;
    while (flag == 0) {
        pointer_update();
        ev = kb_poll_scan();
        if (ev != 0x80) {
            ev = scancode_to_char(ev, g_key_modifiers);
            if (ev >= 0x30 && ev <= 0x39) {
                if (target_nth_tank(ev - 0x31) == 0)
                    beep(0xc8, 0x28);
                else
                    flag = 1;
            }
            while (kb_poll_scan() != 0x80)
                ;
        } else {
            if ((buttons = pointer_get(&mx, &my)) != 0
                && g_field_left <= mx && mx <= g_field_right
                && g_field_top <= my && my <= g_field_bottom) {
                if (buttons & 1) {
                    g_current_player->target_x = mx;
                    g_current_player->target_y = my;
                    g_current_player->target = 0;
                    flag = 1;
                } else {
                    g_current_player->target = nearest_tank(mx, my, 0x64);
                    if (g_current_player->target != 0) {
                        g_current_player->target_x = g_current_player->target->x;
                        g_current_player->target_y = g_current_player->target->y;
                        flag = 1;
                    } else {
                        beep(0xc8, 0x28);
                    }
                }
            }
        }
    }

    pointer_hide();
    dialog_restore_background(win);
    dialog_destroy(win);
    if (g_current_player->target == 0) {
        color = (*g_get_pixel)(g_current_player->target_x, g_current_player->target_y);
        if (color < 0x50)
            g_current_player->target = (struct player *) &g_dirt_red;
    }
    return;
}

/* target_nth_tank (1a69:02b1): the n-th living tank counting from the left of the
 * field becomes the current player's target.  Returns the tank, or null when that
 * tank is the current player (self) or there is none. */
struct player *target_nth_tank(n)
int n;
{
    struct player *p;       /* [bp-4] : iterator, then best-so-far */
    int iter;               /* [bp-6] */
    int minx;               /* [bp-8] */
    int marks[10];          /* [bp-0x1c] : 1 = skip this player number */
    int i;                  /* di : rank counter */
    int j;                  /* si : player scan */

    iter = 0;
    while (next_player(&iter, &p)) {
        if (p->alive == 0)
            marks[p->index] = 1;
        else
            marks[p->index] = 0;
    }
    for (i = 0; i < g_living_players; i++) {
        minx = g_field_right + 1;
        p = 0;
        for (j = 0; j < cfg_maxplayers; j++) {
            if (marks[j] == 0 && g_players[j].x < minx) {
                minx = g_players[j].x;
                p = &g_players[j];
            }
        }
        if (p == 0)
            return (struct player *) 0;
        marks[p->index] = 1;
        if (--n == -1) {
            if (p == g_current_player)
                return (struct player *) 0;
            g_current_player->target = p;
            g_current_player->target_x = p->x;
            g_current_player->target_y = p->y;
            return p;
        }
    }
    return (struct player *) 0;
}
