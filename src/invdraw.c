/* invdraw.c -- Inventory window draw callback (Ghidra segment 4755).
 *
 *     BCC -c -ml -N -v invdraw.c       (-N ON: stack-check prologue present)
 *
 * inventory_draw (4755:0001, len 0x1c5, myoff 0):
 *   Draws the two top rules, the column separators, the row separators, then
 *   for each owned item the count ("%d") and its icon, and finally the cell
 *   cursor.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/INVDRAW.OBJ INVDRAW_TEXT 4755:0001 0x1c5 0x0
 *
 * Calls:
 *   (*g_hline) 0xef0c, (*g_vline) 0xef10  (far ptr globals -> masked)
 *   set_draw_color 3ea1:028f, sprintf 0:5754, draw_text 4589:0684,
 *   draw_icon 1f71:00c7                   (far -> masked)
 *   inventory_draw_cursor 4755:01c6       (forward intra-module -> far-call-opt)
 */

struct invfont {
    char _pad[0x4e];
    int  line_h;        /* +0x4e */
};

struct invwin {
    int x;              /* +0x00 */
    int y;              /* +0x02 */
    int x2;             /* +0x04 */
    int y2;             /* +0x06 */
    char _pad8[0x18];   /* +0x08 .. +0x1f */
    struct invfont far *font;   /* +0x20 */
};

struct invplayer {
    char _pad0[0x1a];
    int  color;         /* +0x1a */
    char _pad1[0x96];   /* +0x1c .. +0xb1 */
    int  far *counts;   /* +0xb2 : per-item owned counts */
};

extern int (*g_hline)();            /* 0xef0c */
extern int (*g_vline)();            /* 0xef10 */
extern struct invplayer far *g_current_player;  /* 0xee2e */
extern int  g_inv_count;            /* 0xee2c : number of owned items */
extern int  g_inv_cols;             /* 0x6482 : columns in the grid */
extern int  g_inv_cursor_col;       /* 0xee28 */
extern int  g_inv_cursor_row;       /* 0xee2a */
extern int  g_owned_items[];        /* 0xed60 : item ids, one per cell */
extern char g_num_buffer[];         /* 0xe05e */
extern int  g_rule_light;           /* 0xef2e */
extern int  g_rule_dark;            /* 0xef30 */
extern int  g_icon_color;           /* 0xef22 */

extern void set_draw_color();       /* 3ea1:028f */
extern int  sprintf();              /* 0:5754 */
extern void draw_text();            /* 4589:0684 (x,y,s) */
extern void draw_icon();            /* 1f71:00c7 (x,y,id,color) */
extern int  inventory_draw_cursor();/* 4755:01c6 (win,col,row,remove) */

inventory_draw(win)
struct invwin far *win;
{
    int xpos;           /* [bp-2] */
    int ypos;           /* [bp-4] */
    register int i;     /* di */

    (*g_hline)(win->x + 5, win->x2 - 5, win->y + win->font->line_h + 2, g_rule_light);
    (*g_hline)(win->x + 5, win->x2 - 5, win->y + win->font->line_h + 3, g_rule_dark);

    for (i = 1; i < g_inv_cols; i++)
        (*g_vline)(i * 0x1e + win->x + 3, win->y + 0x18, win->y2 - 3,
                   g_current_player->color);

    for (i = 0; (g_inv_count - 1) / g_inv_cols > i; i++)
        (*g_hline)(win->x + 4, win->x2 - 4, win->y + i * 0xf + 0x26,
                   g_current_player->color);

    set_draw_color(g_icon_color);
    for (i = 0; i < g_inv_count; i++) {
        xpos = (i % g_inv_cols) * 0x1e + win->x + 6;
        ypos = win->y + (i / g_inv_cols) * 0xf + 0x19;
        sprintf(g_num_buffer, "%d", g_current_player->counts[g_owned_items[i]]);
        draw_text(xpos, ypos, g_num_buffer);
        draw_icon(xpos + 0xd, ypos, g_owned_items[i], g_icon_color);
    }
    return inventory_draw_cursor(win, g_inv_cursor_col, g_inv_cursor_row, 0);
}
