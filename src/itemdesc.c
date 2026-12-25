/* itemdesc.c -- the item-description panel (Ghidra segment 2ff4).
 *
 *     BCC -c -ml -N -v itemdesc.c      (-N on)
 *
 * Reconstructed so far: item_description_draw (segment-leading).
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

extern void (*g_hline)();       /* 0xef0c: driver x1, x2, y, colour */
extern int g_item_sel;          /* 0xd086 */
extern int g_color_light_edge;  /* 0xef2e */
extern int g_color_dark_edge;   /* 0xef30 */

/* item_description_draw (2ff4:0008): two separator lines below the title. */
item_description_draw(dlg)
struct ddlg far *dlg;
{
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[g_item_sel]->ybase + 2, g_color_light_edge);
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[g_item_sel]->ybase + 3, g_color_dark_edge);
}
