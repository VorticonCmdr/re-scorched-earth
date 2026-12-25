/* statshld.c -- status panel: shield cell (Ghidra segment 4713).
 *
 *     BCC -c -ml -N statshld.c      (-N ON: stack-check prologue present)
 *
 * status_draw_shield (4713:0000, len 0x164, myoff 0):
 *   Draws the shield status cell for player p: clears the cell, then either a
 *   "no shield selected" small icon (icon 3 if the tank still has shield
 *   energy, else greyed icon 0xa), or the selected shield's count and item
 *   icon (highlighted in the tank colour when that shield is the active one,
 *   else black).  Always ends with the shield-energy percentage, black when
 *   the chosen shield is the live one, else grey.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/STATSHLD.OBJ STATSHLD_TEXT 4713:0000 0x164 0x0
 */

struct shield { char _pad0[0xe]; int sel; /* +0x0e: chosen kind, <0 = none */ };

struct player {
    char _pad0[0x1a];
    int  color;                     /* +0x1a: tank colour */
    char _pad1[0x7a];
    int  shield_energy;             /* +0x96 */
    char _pad2[0x1a];
    int  far *shield_counts;        /* +0xb2: per-kind counts */
    char _pad3[0x10];
    struct shield far *active_shield; /* +0xc6 */
};

extern struct shield far *g_current_shield; /* 0xe1de */
extern void (*g_fill_rect)();               /* 0xef14: x1,y1,x2,y2,colour */

extern int  g_color_panel;      /* 0xef28 */
extern int  g_color_black;      /* 0xef2c */
extern int  g_color_disabled;   /* 0xef24 */
extern int  g_color_text;       /* 0xef22 */
extern int  g_status_y;         /* 0x518e */
extern int  g_shield_x_num;     /* 0xe9f4 */
extern int  g_shield_x_icon;    /* 0xe9f6 */
extern int  g_shield_x_pct;     /* 0xe9f8 */
extern int  g_shield_x_right;   /* 0xe9fa */
extern char g_text_buffer[];    /* 0xe05e */

extern void draw_small_icon();      /* 0x2f71:0210 */
extern void draw_item_icon();       /* 0x2f71:00c7 */
extern void set_draw_color();       /* 0x3ea1:028f */
extern void draw_text();            /* 0x4589:0684 */
extern int  player_shield_percent();/* 0x3a16:121f */
extern int  sprintf();              /* 0:5754 */

status_draw_shield(p)
struct player far *p;
{
    (*g_fill_rect)(g_shield_x_num, g_status_y + 0xc, g_shield_x_right - 1,
                   g_status_y + 0x17, g_color_panel);

    if (g_current_shield->sel < 0) {
        if (p->shield_energy > 0)
            draw_small_icon(g_shield_x_icon, g_status_y + 0xc, 3, g_color_black);
        else
            draw_small_icon(g_shield_x_icon, g_status_y + 0xc, 0xa, g_color_disabled);
    } else {
        set_draw_color(g_color_text);
        draw_text(g_shield_x_num, g_status_y + 0xc, "%d",
                  p->shield_counts[g_current_shield->sel]);
        draw_item_icon(g_shield_x_icon, g_status_y + 0xc, g_current_shield->sel,
                       (p->shield_energy > 0 && p->active_shield == g_current_shield)
                           ? p->color + 5 : g_color_text);
    }

    set_draw_color((p->shield_energy != 0 && p->active_shield == g_current_shield)
                       ? g_color_text : g_color_disabled);
    sprintf(g_text_buffer, "%d%%", player_shield_percent(p));
    draw_text(g_shield_x_pct, g_status_y + 0xc, g_text_buffer);
    return;
}
