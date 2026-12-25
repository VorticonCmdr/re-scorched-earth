/* filedlg.c -- the file-selector dialog (Ghidra segment 400b).
 *
 *     BCC -c -ml -N -v filedlg.c       (-N on)
 *
 * file_dialog_draw (400b:000f): the separating line under the title.  Same
 * shape as item_description_draw but using items[0] (no selection index).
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
    struct ditem far *items[1]; /* +0x20 */
};

extern void (*g_hline)();       /* 0xef0c */
extern int g_color_light_edge;  /* 0xef2e */
extern int g_color_dark_edge;   /* 0xef30 */

file_dialog_draw(dlg)
struct ddlg far *dlg;
{
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[0]->ybase + 2, g_color_light_edge);
    (*g_hline)(dlg->x + 5, dlg->x2 - 5,
               dlg->y + dlg->items[0]->ybase + 3, g_color_dark_edge);
}
