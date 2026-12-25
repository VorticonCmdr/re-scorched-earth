/* statshld.c -- status panel: shield cell (Ghidra segment 4713).
 *
 *     BCC -c -ml -N -v statshld.c      (-N ON: stack-check prologue present)
 *
 * status_draw_shield (4713:0000, len 0x164, myoff 0):   BYTE-EXACT 0/356 (-N)
 *   Draws the shield status cell for player p: clears the cell, then either a
 *   "no shield selected" small icon (icon 3 if the tank still has shield
 *   energy, else greyed icon 0xa), or the selected shield's count and item
 *   icon (highlighted in the tank colour when that shield is the active one,
 *   else black).  Always ends with the shield-energy percentage.
 *
 * DECISIVE shapes (a draft that used ternaries/`!=0` was 97 diffs):
 *  - the two "highlight?colour:plain" choices are NOT ternary function args
 *    (a ternary arg materialises to ax then pushes once); they are if/else with
 *    two FULL calls each, which BC4 tail-merges, pushing the colour per-arm.
 *  - the icon-highlight test uses shield_energy `> 0` (jle); the percent-colour
 *    test uses shield_energy `!= 0` (je) -- different operators, read off the jcc.
 *  - the percent-colour if/else is INVERTED vs the natural form: written
 *    `if (se==0 || active!=current) set_draw_color(disabled); else ...(text);`
 *    so `text` is the jumped-to (else) arm, matching the build's `je` to the
 *    second block.  See [[branch-placement-idiom]].
 *  - the tail is `return draw_text(...);` (draw_text declared int), giving the
 *    single trailing eb00; `draw_text(...); return;` adds a dead eb02. See
 *    [[exit-jump-idiom]].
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
extern int  draw_text();            /* 0x4589:0684 */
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
        if (p->shield_energy > 0 && p->active_shield == g_current_shield)
            draw_item_icon(g_shield_x_icon, g_status_y + 0xc,
                           g_current_shield->sel, p->color + 5);
        else
            draw_item_icon(g_shield_x_icon, g_status_y + 0xc,
                           g_current_shield->sel, g_color_text);
    }

    if (p->shield_energy == 0 || p->active_shield != g_current_shield)
        set_draw_color(g_color_disabled);
    else
        set_draw_color(g_color_text);
    sprintf(g_text_buffer, "%d%%", player_shield_percent(p));
    return draw_text(g_shield_x_pct, g_status_y + 0xc, g_text_buffer);
}
