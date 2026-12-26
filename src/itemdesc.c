/* itemdesc.c -- the item-description panel (Ghidra segment 2ff4).
 *
 *     BCC -c -ml -N -v itemdesc.c      (-N on)
 *
 * Module functions (seg 2ff4, in order): item_description_draw (0008),
 * item_description_done (0098), show_item_description (00ad).  All reconstructed.
 */

struct ditem {
    char _pad0[0x4e];
    int  ybase;                 /* +0x4e */
};

struct ddlg {
    int  x;                     /* +0x00 */
    int  y;                     /* +0x02 */
    int  x2;                    /* +0x04 */
    char _pad6[0x20 - 6];
    struct ditem far *items[1]; /* +0x20: array of far pointers (stride 4) */
};

/* show_item_description's view of the same window handle */
struct twin {
    char _0[0x14];
    void (*draw)();             /* +0x14: the window's draw callback (far fn ptr) */
};

struct weapon {
    char far *name;             /* +0x00 */
    char _pad[0x34 - 4];
};

extern int (*g_hline)();        /* 0xef0c: driver x1, x2, y, colour */

int g_item_sel;                         /* 0xd086 */
extern int g_color_light_edge;  /* 0xef2e */
extern int g_color_dark_edge;   /* 0xef30 */

extern struct weapon g_weapons[]; /* 0x11f6, stride 0x34 */
extern int g_screen_right;      /* 0xef3e */
extern int g_screen_bottom;     /* 0xef3a */
extern char far *g_msg_description;    /* 0x233c/0x233e : "Description" title */
extern char far *g_msg_done;    /* 0x2278/0x227a : "Done" label */

/* the 3f19 window toolkit (external segment -> masked calls) */
extern struct twin far *dialog_create();  /* 3f19:00e2 (a,b,c,d) -> handle */
extern int  dialog_add_label();        /* 3f19:2577 (win,a,b,text,font) -> id */
extern int  dialog_add_key();       /* 4f19:2862 (win, key, handler, ctrl, action) */
extern int  dialog_add_button();            /* 4f19:2a9b (win,...,cb) -> id (variadic) */
extern void dialog_fit_size();           /* 3f19:36db (win,a) */
extern void dialog_center();              /* 3f19:019c (win,a,b,r,bot) */
extern void dialog_center_widget();         /* 3f19:2c62 (win,id) */
extern void dialog_run();               /* 3f19:045d (win,a) */
extern void dialog_destroy();             /* 3f19:024c (win) */
extern void far dialog_ok();    /* 3f19:17d0 : shared title/font far ptr */

/* item_description_draw (2ff4:0008): two separator lines below the title. */
item_description_draw(dlg)
struct ddlg far *dlg;
{
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[g_item_sel]->ybase + 2, g_color_light_edge);
    return (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[g_item_sel]->ybase + 3, g_color_dark_edge);
}

/* item_description_done (2ff4:0098): the Done button's action -- close the window. */
item_description_done()
{
    return 1;
}

/* show_item_description (2ff4:00ad): open the "Description" window for an inventory
 * item -- just its name and a Done button. */
void show_item_description(ctx, item)
char far *ctx;
int item;
{
    struct twin far *win;       /* bp-2/bp-4 */
    int ctrl_name;              /* bp-6 */
    struct twin far *win2;      /* bp-8/bp-0xa */
    struct twin far *win3;      /* bp-0xc/bp-0xe */
    register int done_ctrl;     /* si */

    win = dialog_create(0, 0, 0, 0);
    win2 = win;
    win2->draw = item_description_draw;
    g_item_sel = dialog_add_label(win, 0x14, 5, g_msg_description, dialog_ok);
    ctrl_name = dialog_add_label(win, 0xa, 0x17, g_weapons[item].name, dialog_ok);
    done_ctrl = dialog_add_button(win, 0xa, 0x55, -1, -1, g_msg_done, dialog_ok, 0,
                          item_description_done);
    dialog_add_key(win, 0xd, dialog_ok, done_ctrl, item_description_done);
    dialog_fit_size(win, 0xa);
    win3 = win;
    dialog_center(win3, 0, 0, g_screen_right, g_screen_bottom);
    dialog_center_widget(win, g_item_sel);
    dialog_center_widget(win, ctrl_name);
    dialog_center_widget(win, done_ctrl);
    dialog_run(win, 1);
    dialog_destroy(win);
}
