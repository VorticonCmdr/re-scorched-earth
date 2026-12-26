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
    char _pad1[0x0c];
    int  parachute;                 /* +0x28: deployed if > 0 */
    int  contact_trigger;           /* +0x2a */
    char _pad1b[0x6a];
    int  shield_energy;             /* +0x96 */
    char _pad2[2];
    int  guidance;                  /* +0x9a: item number */
    char _pad2b[0x16];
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

extern int  g_item_no_guidance;     /* 0xd548 */
extern int  g_item_contact_trigger; /* 0xd566 */
extern int  g_item_fuel_tank;       /* 0xd564 */
extern int  g_item_parachute;       /* 0xd554 */
extern int  g_item_battery;         /* 0xd556 */
extern int  g_draw_color;           /* 0x6e2a */
extern int  cfg_status_bar;         /* 0x5142 */
extern int  g_status_battery_num_x;        /* 0xe9ec */
extern int  g_status_battery_x;       /* 0xe9ee */
extern int  g_parachute_x;          /* 0xe9f2 */
extern int  g_guidance_x_icon;      /* 0xe9fc */
extern int  g_guidance_x_right;     /* 0xe9fe */
extern int  g_trigger_x;            /* 0xea00 */
extern int  g_fuel_x_num;           /* 0xea02: 0 on screens 320 wide */
extern int  g_fuel_x_icon;          /* 0xea04 */
extern int  player_fuel();          /* 0x2a16:06e9 */
extern int  tank_can_move();        /* 0x2a16:06be */

/* status_draw_guidance (4713:0164) */
void status_draw_guidance(p)
struct player far *p;
{
    (*g_fill_rect)(g_shield_x_right, g_status_y + 0xc, g_guidance_x_right - 1,
                   g_status_y + 0x17, g_color_panel);
    if (p->guidance != g_item_no_guidance) {
        set_draw_color(g_color_text);
        sprintf(g_text_buffer, "%d", p->shield_counts[p->guidance]);
        draw_text(g_shield_x_right, g_status_y + 0xc, g_text_buffer);
        draw_item_icon(g_guidance_x_icon, g_status_y + 0xc, p->guidance, g_color_text);
    } else
        draw_small_icon(g_guidance_x_icon, g_status_y + 0xc, 0xa, g_color_text);
    return;
}

/* status_draw_trigger (4713:0229) */
void status_draw_trigger(p)
struct player far *p;
{
    draw_item_icon(g_trigger_x, g_status_y + 0xc, g_item_contact_trigger,
                   p->contact_trigger == 0 ? g_color_disabled : g_color_text);
    return;
}

/* status_draw_fuel (4713:0265) */
void status_draw_fuel(p, erase)
struct player far *p;
int erase;
{
    register int color;

    color = (player_fuel(p) == 0 || tank_can_move(p) == 0) ? g_color_disabled : g_color_text;
    if (g_fuel_x_num == 0)
        return;
    if (erase != 0)
        (*g_fill_rect)(g_fuel_x_num, g_status_y + 0xc, g_fuel_x_icon - 1,
                       g_status_y + 0x17, g_color_panel);
    set_draw_color(color);
    sprintf(g_text_buffer, "%3d", player_fuel(p));
    draw_text(g_fuel_x_num, g_status_y + 0xc, g_text_buffer);
    draw_item_icon(g_fuel_x_icon, g_status_y + 0xc, g_item_fuel_tank, color);
    return;
}

/* status_draw_parachute (4713:032e) */
void status_draw_parachute(p)
struct player far *p;
{
    if (p->parachute > 0)
        draw_item_icon(g_parachute_x, g_status_y + 0xc, g_item_parachute, g_color_text);
    else
        draw_item_icon(g_parachute_x, g_status_y + 0xc, g_item_parachute, g_color_disabled);
    return;
}

/* status_draw_battery (4713:036b) */
void status_draw_battery(p)
struct player far *p;
{
    if (cfg_status_bar == 0)
        return;
    (*g_fill_rect)(g_status_battery_num_x, g_status_y + 0xc, g_status_battery_x - 1,
                   g_status_y + 0x17, g_color_panel);
    if (p->shield_counts[g_item_battery] > 0)
        set_draw_color(g_color_text);
    else
        set_draw_color(g_color_disabled);
    sprintf(g_text_buffer, "%2d", p->shield_counts[g_item_battery]);
    draw_text(g_status_battery_num_x, g_status_y + 0xc, g_text_buffer);
    draw_item_icon(g_status_battery_x, g_status_y + 0xc, g_item_battery, g_draw_color);
    return;
}
