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
extern void draw_item_icon_shaded();      /* 1f71:0135: x, y, value */
extern void set_draw_color();       /* 3ea1:028f */
extern void player_add_cash();        /* 1089:0166: player, long amount */
extern void spinner_step();      /* 3f19:58e6: dlg, ctrl, delta */

extern int  g_color_panel;          /* 0xef28 */
extern int  g_sell_qty_index;       /* 0xec6c: items[] index of the amount ctrl */
extern int  g_sell_done;            /* 0xec70 */
extern struct splayer far *g_sell_player;  /* 0xec78 */

extern long  long_to_string_commas();  /* 3e50:00f0 */
extern int   sprintf();              /* 0000:5754 */
extern int   text_width();           /* 4589:0b87 */
extern void  draw_text();            /* 4589:0684: x, y, far string */

extern char far *g_msg_dollars;     /* 0x20bc: far-ptr format variable */
extern char far *g_msg_offer;    /* 0x2348: far-ptr format variable */
extern char      g_sell_label[];     /* 0x614c: near "For sale" style string */
extern char      g_text_buffer2[];   /* 0xe15e: formatted amount */
extern char      g_text_buffer[];  /* 0xe05e: full offer line */

/* --- sell_item_dialog (40f5:0350) support --------------------------------- */
extern int  g_item_parachute;        /* 0xd554 */
extern int  g_screen_right;          /* 0xef3e */
extern int  g_screen_bottom;         /* 0xef3a */
extern char far *g_msg_sell_equipment;       /* 0x234c: far-ptr string variable */
extern char far *g_msg_amount_in_stock;        /* 0x2340: far-ptr format variable */
extern char far *g_msg_quantity_to_sell;  /* 0x2344: far-ptr string variable */
extern char far *g_msg_accept;        /* 0x2350: far-ptr string variable */
extern char far *g_msg_reject;        /* 0x2354: far-ptr string variable */
extern char      g_sell_fmt3[];      /* 0x6153: near format string */

extern void dialog_ok();            /* 3f19:17d0: default handler far-ptr */
extern void dialog_close_action();       /* 3f19:5c8d */
extern void shop_animate_palette();            /* 0dbc:0874 */
extern void shop_draw_cash();             /* 0dbc:05f0 */
extern void shop_update_cash_bars();            /* 0dbc:2aee: (player) */

extern struct win far *dialog_create();    /* 3f19:00e2 */
extern int  dialog_add_label();          /* 3f19:2577 */
extern int  dialog_add_spinner();        /* 3f19:2cd1 */
extern int  dialog_add_button();           /* 3f19:2a9b */
extern void dialog_add_key();            /* 3f19:2862 */
extern void dialog_fit_size();           /* 3f19:36db */
extern void dialog_center();         /* 3f19:019c */
extern void dialog_center_widget();               /* 3f19:2c62 */
extern void dialog_spread_widgets();          /* 3f19:4808 */
extern void dialog_run();                /* 3f19:045d */
extern void dialog_destroy();               /* 3f19:024c */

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
    sprintf(g_text_buffer2, g_msg_dollars, long_to_string_commas(offer));
    sprintf(g_text_buffer, g_sell_label, g_msg_offer, g_text_buffer2);
    width = text_width(g_text_buffer);
    x = (dlg->x2 - dlg->x - width) >> 1;
    draw_text(dlg->x + x, dlg->y + 0x44, g_text_buffer);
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
    draw_item_icon_shaded(dlg->items[g_sell_price_ctrl]->f48 + dlg->x - 13,
                    dlg->y + dlg->items[g_sell_price_ctrl]->f4a, g_sell_item);
    draw_item_icon_shaded(dlg->items[g_sell_price_ctrl]->f4c + dlg->x + 2,
                    dlg->y + dlg->items[g_sell_price_ctrl]->f4a, g_sell_item);
    set_draw_color(g_color_text);
    sell_draw_offer(dlg);
}

/* sell_quantity_changed (40f5:023f): if the amount spinner moved, repaint the
 * offer with the new quantity. */
int sell_quantity_changed(dlg)
struct win far *dlg;
{
    if ((int)dlg->items[g_sell_qty_index]->value != g_sell_quantity) {
        set_draw_color(g_color_panel);
        sell_draw_offer(dlg);
        g_sell_quantity = (int)dlg->items[g_sell_qty_index]->value;
        set_draw_color(g_color_text);
        sell_draw_offer(dlg);
    }
    return 0;
}

/* sell_accept (40f5:02bc): remove the lot from inventory, pay the player, and
 * close the panel. */
int sell_accept()
{
    g_sell_player->inv[g_sell_item] -= g_sell_quantity;
    player_add_cash(g_sell_player, sell_offer());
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
        spinner_step(dlg, g_sell_qty_index, 1);
        break;
    case 0xffb0:
        spinner_step(dlg, g_sell_qty_index, -1);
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
 * 0/828 BYTE-EXACT (-N -v).  The "far-ptr-field-store wall" was a source-shape
 * problem all along -- PATTERNS.md pattern 15.  The 1995 source uses a SEPARATE
 * pointer variable for each far-pointer field store, each assigned `= win`
 * first:
 *       w1 = win; w1->on_f1c  = shop_animate_palette;        (field 0x1c, temps bp-0xc/-0xe)
 *       w2 = win; w2->on_change = sell_quantity_changed; (0x18, bp-0x10/-0x12)
 *       w3 = win; w3->on_draw = sell_dialog_draw;  (0x14, bp-0x14/-0x16)
 *   and a FOURTH pointer for dialog_center, declared in an INNER BLOCK so it
 *   lands at bp-0x1a/-0x1c, below the hidden FP temp at bp-0x18:
 *       { struct win far *w4; w4 = win; dialog_center(w4, 0,0, right,bottom); }
 *   That makes the frame `enter 0x1c` (28 bytes).  The direct field READ
 *   `win->items[ctrl_accept]` stays a direct les (pattern 15 is per-variable:
 *   a pointer copied to its own slot before use is a separate C variable).
 *   Two tail fixes: the parachute check lives INSIDE the `if (g_sell_done)`
 *   block (the g_sell_done==0 je jumps past both), and a trailing `return;`
 *   emits the dead second epilogue (eb00).  This also unblocks identify_tank
 *   and tank_control_panel.  [[far-ptr-field-store-spill]] corrected. */
void sell_item_dialog(player, item)
struct splayer far *player;
int item;
{
    struct win far *win;
    int ctrl_dec;       /* bp-6 */
    int ctrl_accept;    /* bp-8 */
    int ctrl_offer;     /* bp-0xa */
    struct win far *w1; /* bp-0xc/-0xe  */
    struct win far *w2; /* bp-0x10/-0x12 */
    struct win far *w3; /* bp-0x14/-0x16 */

    g_sell_item = item;
    g_sell_player = player;
    g_sell_done = 0;
    g_sell_quantity = 1;

    win = dialog_create(0, 0, 0, 0);
    w1 = win;
    w1->on_f1c = shop_animate_palette;
    w2 = win;
    w2->on_change = sell_quantity_changed;
    w3 = win;
    w3->on_draw = sell_dialog_draw;

    g_sell_qty_ctrl = dialog_add_label(win, 0x14, 5, g_msg_sell_equipment, dialog_ok);
    g_sell_price_ctrl = dialog_add_label(win, 0xa, 0x17, g_weapons[item].name, dialog_ok);

    sprintf(g_text_buffer, g_sell_fmt3, g_msg_amount_in_stock, player->inv[item]);
    ctrl_offer = dialog_add_label(win, 0xa, 0x26, g_text_buffer, dialog_ok);

    g_sell_qty_index = dialog_add_spinner(win, 0xa, 0x35, g_msg_quantity_to_sell, dialog_ok,
                                      1.0, 1.0, (double)player->inv[item], 1.0, 0);

    ctrl_accept = dialog_add_button(win, 0xa, 0x55, -1, -1, g_msg_accept, dialog_ok, 0, sell_accept);
    ctrl_dec = dialog_add_button(win, win->items[ctrl_accept]->f48 + 0xa, 0x55, -1, -1,
                           g_msg_reject, dialog_ok, 0, dialog_close_action);

    dialog_add_key(win, 0x48, dialog_ok, 0xffb8, sell_dialog_key);
    dialog_add_key(win, 0x50, dialog_ok, 0xffb0, sell_dialog_key);

    dialog_fit_size(win, 0xa);
    {
        struct win far *w4;     /* bp-0x1a/-0x1c (below the hidden temp) */

        w4 = win;
        dialog_center(w4, 0, 0, g_screen_right, g_screen_bottom);
    }

    dialog_center_widget(win, g_sell_qty_ctrl);
    dialog_center_widget(win, ctrl_offer);
    dialog_center_widget(win, g_sell_price_ctrl);
    dialog_center_widget(win, g_sell_qty_index);

    dialog_spread_widgets(win, &ctrl_accept, 2);
    dialog_run(win, 1);
    dialog_destroy(win);

    if (g_sell_done) {
        shop_draw_cash();
        shop_update_cash_bars(g_sell_player);
        if (player->inv[g_item_parachute] <= 0 && player->f28 != 0)
            player->f28 = 0;
    }
    return;
}
