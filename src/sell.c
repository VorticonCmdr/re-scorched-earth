/* sell.c -- the shop "sell" price (Ghidra segment 40f5).
 *
 *     BCC -c -ml -N -v sell.c           (-N ON)
 *
 * price * quantity * factor / bundle_size, as a whole number.
 * factor is 0.8 normally, 0.65 once FREE_MARKET is on.
 */

typedef struct {
    char    _a[6];          /* +0x00 */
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
    char     _a[0xb2];
    int far *inv;       /* +0xb2 */
};

struct win {
    int x;              /* +0x00 */
    int y;              /* +0x02 */
    int x2;             /* +0x04 */
    char _pad[0x20 - 6];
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
