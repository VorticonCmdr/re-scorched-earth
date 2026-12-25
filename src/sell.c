/* sell.c -- the shop "sell" price (Ghidra segment 40f5).
 *
 *     BCC -c -ml -N -v sell.c           (-N ON)
 *
 * price * quantity * factor / bundle_size, as a whole number.
 * factor is 0.8 normally, 0.65 once FREE_MARKET is on.
 */

typedef struct {
    char far *name;         /* +0x00 */
    char    _a[6 - 4];      /* +0x04 */
    int     bundle_size;    /* +0x06 */
    char    _b[0x1a - 0x08];/* +0x08 */
    long    price;          /* +0x1a */
    char    _c[0x34 - 0x1e];/* +0x1e; sizeof == 0x34 */
} Weapon;

extern Weapon  g_weapons[];         /* 0x11f6 */
extern int     cfg_free_market;     /* 0x514a */
extern int     g_sell_quantity;     /* 0xec6e */
extern int     g_sell_item;         /* 0xec76 */
extern double  g_sell_factor;       /* 0x613c: 0.8 -> 0.65 under FREE_MARKET */
extern double  g_sell_factor_free;  /* 0x6144: 0.65 */

struct item {
    char   _a[0x0e];
    int    key_code;    /* +0x0e */
    char   _b[0x26 - 0x10];
    double value;       /* +0x26 */
    char   _c[0x48 - 0x2e];
    int    f48;         /* +0x48 */
    int    f4a;         /* +0x4a */
    int    f4c;         /* +0x4c */
    int    ybase;       /* +0x4e */
};

struct splayer {
    char     _a[0x28];
    int      f28;       /* +0x28 */
    char     _b[0xb2 - 0x2a];
    int far *inv;       /* +0xb2 */
};

struct win {
    int x;              /* +0x00 */
    int y;              /* +0x02 */
    int x2;             /* +0x04 */
    char _pad[0x14 - 6];
    void (*on_draw)();  /* +0x14 far fn ptr */
    void (*on_change)();/* +0x18 */
    void (*on_f1c)();   /* +0x1c */
    struct item far *items[1];  /* +0x20 */
};

extern void (*g_hline)();           /* 0xef0c: x1, x2, y, colour */
extern int  g_color_light_edge;     /* 0xef2e */
extern int  g_color_dark_edge;      /* 0xef30 */
extern int  g_color_text;           /* 0xef22 */
extern int  g_sell_qty_ctrl;        /* 0xec72 */
extern int  g_sell_price_ctrl;      /* 0xec74 */
extern void draw_item_value();      /* 1f71:0135: x, y, value */
extern void set_text_color();       /* 3ea1:028f */
extern void credit_player();        /* 1089:0166: player, long amount */
extern void adjust_quantity();      /* 3f19:58e6: dlg, ctrl, delta */

extern int  g_color_panel;          /* 0xef28 */
extern int  g_sell_qty_index;       /* 0xec6c: items[] index of the amount ctrl */
extern int  g_sell_done;            /* 0xec70 */
extern struct splayer far *g_sell_player;  /* 0xec78 */

extern long  format_offer_amount();  /* 3e50:00f0 */
extern int   sprintf();              /* 0000:5754 */
extern int   text_width();           /* 4589:0b87 */
extern void  draw_text();            /* 4589:0684: x, y, far string */

extern char far *g_sell_fmt_num;     /* 0x20bc: far-ptr format variable */
extern char far *g_sell_fmt_line;    /* 0x2348: far-ptr format variable */
extern char      g_sell_label[];     /* 0x614c: near "For sale" style string */
extern char      g_sell_buf_num[];   /* 0xe15e: formatted amount */
extern char      g_sell_buf_line[];  /* 0xe05e: full offer line */

/* --- sell_item_dialog (40f5:0350) support --------------------------------- */
extern int  g_item_parachute;        /* 0xd554 */
extern int  g_screen_right;          /* 0xef3e */
extern int  g_screen_bottom;         /* 0xef3a */
extern char far *g_sell_title;       /* 0x234c: far-ptr string variable */
extern char far *g_sell_fmt2;        /* 0x2340: far-ptr format variable */
extern char far *g_sell_spin_label;  /* 0x2344: far-ptr string variable */
extern char far *g_sell_btn1;        /* 0x2350: far-ptr string variable */
extern char far *g_sell_btn2;        /* 0x2354: far-ptr string variable */
extern char      g_sell_fmt3[];      /* 0x6153: near format string */

extern void tk_default();            /* 3f19:17d0: default handler far-ptr */
extern void tk_handler_5c8d();       /* 3f19:5c8d */
extern void win_cb_f1c();            /* 0dbc:0874 */
extern void win_begin();             /* 0dbc:05f0 */
extern void win_commit();            /* 0dbc:2aee: (player) */

extern struct win far *tk_open();    /* 3f19:00e2 */
extern int  tk_add_label();          /* 3f19:2577 */
extern int  tk_add_spinner();        /* 3f19:2cd1 */
extern int  tk_add_edit();           /* 3f19:2a9b */
extern void tk_add_key();            /* 3f19:2862 */
extern void tk_set_font();           /* 3f19:36db */
extern void tk_set_bounds();         /* 3f19:019c */
extern void tk_show();               /* 3f19:2c62 */
extern void tk_set_focus();          /* 3f19:4808 */
extern void tk_run();                /* 3f19:045d */
extern void tk_free();               /* 3f19:024c */

/* sell_offer (40f5:0005): cash the player is offered for the sell panel's lot. */
long sell_offer()
{
    if (cfg_free_market)
        g_sell_factor = g_sell_factor_free;
    return (long)((double)((long)g_sell_quantity * g_weapons[g_sell_item].price)
                  * g_sell_factor
                  / g_weapons[g_sell_item].bundle_size);
}

/* sell_draw_offer (40f5:0070): format and centre the current cash offer in the
 * sell panel. */
void sell_draw_offer(dlg)
struct win far *dlg;
{
    int  x;
    int  width;
    long offer;

    offer = sell_offer();
    sprintf(g_sell_buf_num, g_sell_fmt_num, format_offer_amount(offer));
    sprintf(g_sell_buf_line, g_sell_label, g_sell_fmt_line, g_sell_buf_num);
    width = text_width(g_sell_buf_line);
    x = (dlg->x2 - dlg->x - width) >> 1;
    draw_text(dlg->x + x, dlg->y + 0x44, g_sell_buf_line);
}

/* sell_dialog_draw (40f5:0110): paint the sell panel -- two raised-edge lines
 * under the selected item, the item-name labels, then the cash offer. */
void sell_dialog_draw(dlg)
struct win far *dlg;
{
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[g_sell_qty_ctrl]->ybase + 2,
               g_color_light_edge);
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[g_sell_qty_ctrl]->ybase + 3,
               g_color_dark_edge);
    draw_item_value(dlg->items[g_sell_price_ctrl]->f48 + dlg->x - 13,
                    dlg->y + dlg->items[g_sell_price_ctrl]->f4a, g_sell_item);
    draw_item_value(dlg->items[g_sell_price_ctrl]->f4c + dlg->x + 2,
                    dlg->y + dlg->items[g_sell_price_ctrl]->f4a, g_sell_item);
    set_text_color(g_color_text);
    sell_draw_offer(dlg);
}

/* sell_quantity_changed (40f5:023f): if the amount spinner moved, repaint the
 * offer with the new quantity. */
int sell_quantity_changed(dlg)
struct win far *dlg;
{
    if ((int)dlg->items[g_sell_qty_index]->value != g_sell_quantity) {
        set_text_color(g_color_panel);
        sell_draw_offer(dlg);
        g_sell_quantity = (int)dlg->items[g_sell_qty_index]->value;
        set_text_color(g_color_text);
        sell_draw_offer(dlg);
    }
    return 0;
}

/* sell_accept (40f5:02bc): remove the lot from inventory, pay the player, and
 * close the panel. */
int sell_accept()
{
    g_sell_player->inv[g_sell_item] -= g_sell_quantity;
    credit_player(g_sell_player, sell_offer());
    g_sell_done = 1;
    return 1;
}

/* sell_dialog_key (40f5:0303): left/right arrow on the amount spinner steps the
 * quantity. */
int sell_dialog_key(dlg, key)
struct win far *dlg;
int key;
{
    switch (dlg->items[key]->key_code) {
    case 0xffb8:
        adjust_quantity(dlg, g_sell_qty_index, 1);
        break;
    case 0xffb0:
        adjust_quantity(dlg, g_sell_qty_index, -1);
        break;
    }
    return 0;
}

/* sell_item_dialog (40f5:0350): build and run the modal Sell panel for one
 * inventory item -- name label, current-amount line, a quantity spinner, an
 * Accept button and left/right step keys -- then, if confirmed, commit the
 * sale.  A large dialog builder; the 3f19:* toolkit calls are masked far
 * relocations, so only argument shapes, field offsets, literals and the FP
 * spinner sequence must match.
 *
 * WIP -- NOT yet byte-exact (552/828 diffs).  The logic/structure is fully
 * reconstructed from the disassembly and compiles cleanly, but one codegen
 * shape cascades through the whole body:
 *
 *   The original stores each far-POINTER field (win->on_f1c/on_change/on_draw)
 *   with a RELOAD-SPILL-les sequence:
 *       mov dx,[bp-2]; mov ax,[bp-4]      ; reload win into dx:ax
 *       mov [bp-0xc],dx; mov [bp-0xe],ax  ; spill win to a fresh temp
 *       les bx,[bp-0xe]                   ; les the temp
 *       mov es:[bx+0x1e],seg; es:[bx+0x1c],off
 *   i.e. win is materialised into dx:ax and spilled to a NEW 4-byte temp for
 *   EACH of the three stores (temps at bp-0xc, bp-0x10, bp-0x14), plus a
 *   (double) temp at bp-0x18 and a tk_set_bounds win-copy at bp-0x1a.  That is
 *   why the original frame is `enter 0x1c` (28 bytes).
 *
 *   My `win->on_f1c = fn;` compiles to a DIRECT `les bx,[bp-4]` (no temp), so
 *   the frame is only `enter 0x0c` and every later offset shifts.  Note the
 *   asymmetry: the later field READ `win->items[ctrl_accept]` DOES use a direct
 *   les in the original -- so it is specific to far-pointer field STORES, not a
 *   uniform cast on win.  A no-op `(void far *)`/`(struct win far *)` cast is
 *   elided by BC4 (tested: still direct les), so the forcing construct is not a
 *   cast.  Deferred: needs the exact source idiom (or a debugger trace of the
 *   1995 object) that makes BC4 spill the base pointer before a far-ptr-field
 *   store.  Everything below the three stores (spinner FP block, the
 *   win->items[]->f48 edit x, the key binds, show/focus/run, and the parachute
 *   tail) is believed correct and will re-verify once the stores match. */
void sell_item_dialog(player, item)
struct splayer far *player;
int item;
{
    struct win far *win;
    int ctrl_dec;       /* bp-6 */
    int ctrl_accept;    /* bp-8 */
    int ctrl_offer;     /* bp-0xa */

    g_sell_item = item;
    g_sell_player = player;
    g_sell_done = 0;
    g_sell_quantity = 1;

    win = tk_open(0, 0, 0, 0);
    win->on_f1c = win_cb_f1c;
    win->on_change = sell_quantity_changed;
    win->on_draw = sell_dialog_draw;

    g_sell_qty_ctrl = tk_add_label(win, 0x14, 5, g_sell_title, tk_default);
    g_sell_price_ctrl = tk_add_label(win, 0xa, 0x17, g_weapons[item].name, tk_default);

    sprintf(g_sell_buf_line, g_sell_fmt3, g_sell_fmt2, player->inv[item]);
    ctrl_offer = tk_add_label(win, 0xa, 0x26, g_sell_buf_line, tk_default);

    g_sell_qty_index = tk_add_spinner(win, 0xa, 0x35, g_sell_spin_label, tk_default,
                                      1.0, 1.0, (double)player->inv[item], 1.0, 0);

    ctrl_accept = tk_add_edit(win, 0xa, 0x55, -1, -1, g_sell_btn1, tk_default, 0, sell_accept);
    ctrl_dec = tk_add_edit(win, win->items[ctrl_accept]->f48 + 0xa, 0x55, -1, -1,
                           g_sell_btn2, tk_default, 0, tk_handler_5c8d);

    tk_add_key(win, 0x48, tk_default, 0xffb8, sell_dialog_key);
    tk_add_key(win, 0x50, tk_default, 0xffb0, sell_dialog_key);

    tk_set_font(win, 0xa);
    tk_set_bounds(win, 0, 0, g_screen_right, g_screen_bottom);

    tk_show(win, g_sell_qty_ctrl);
    tk_show(win, ctrl_offer);
    tk_show(win, g_sell_price_ctrl);
    tk_show(win, g_sell_qty_index);

    tk_set_focus(win, &ctrl_accept, 2);
    tk_run(win, 1);
    tk_free(win);

    if (g_sell_done) {
        win_begin();
        win_commit(g_sell_player);
    }
    if (player->inv[g_item_parachute] <= 0 && player->f28 != 0)
        player->f28 = 0;
}
