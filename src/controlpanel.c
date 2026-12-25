/* controlpanel.c -- the tank control panel (Ghidra segment 27a8).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v controlpanel.c  (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far (byte-exact): panel_guidance_enabled,
 * panel_battery_enabled, panel_fuel_enabled, panel_parachute_enabled,
 * panel_trigger_enabled, key_is_digit, panel_threshold_enabled,
 * panel_update_guidance_stops.
 *
 * WIP: panel_shield_can_engage -- correct length (0x6d) and logic, but BC4
 * places its two converged return blocks (return 1 / return 0) in the opposite
 * order from the 1995 binary (13 content diffs).  Every source shape tried
 * (&&, separate statements, inverted senses, if/else) gives the same swap; it
 * is a genuine block-order residual, not reachable from the source.
 */

struct shield {
    int  id;                  /* +0x00 */
    int  f2;                  /* +0x02 */
    char _b[0x0e - 0x04];
    int  fe;                  /* +0x0e; sizeof == 0x10 */
};

struct player {
    char _a0[0x1a];
    int  f1a;                 /* +0x1a: active-shield bar colour */
    char _a1[0x28 - 0x1c];
    int  f28;                 /* +0x28 */
    int  f2a;                 /* +0x2a: contact-trigger armed flag */
    char _b[0x96 - 0x2c];
    int  f96;                 /* +0x96 */
    char _c1[0x9a - 0x98];
    int  f9a;                 /* +0x9a: guidance-item group base */
    char _c2[0xb2 - 0x9c];
    int far *inv;             /* +0xb2: per-item owned counts */
    char _d[0xc6 - 0xb6];
    struct shield far *fc6;   /* +0xc6 */
};

/* control-panel dialog records */
struct cp_item {
    char _a[0x0e];
    int  value;               /* +0x0e */
    char _b[0x1e - 0x10];
    int far *f1e;             /* +0x1e: far ptr to the widget's x-offset table */
    char _c[0x48 - 0x22];
    int  f48;                 /* +0x48 */
    int  f4a;                 /* +0x4a */
    char _d[0x4e - 0x4c];
    int  f4e;                 /* +0x4e */
    int  f50;                 /* +0x50 */
};
struct cp_win {
    int  x;                   /* +0x00 */
    int  y;                   /* +0x02 */
    int  x2;                  /* +0x04 */
    char _a[0x20 - 6];
    struct cp_item far *items[1];  /* +0x20 */
};

extern int g_panel_mode;      /* 0x5108: 1 in the Auto Defense panel       */
extern int g_guidance_base;   /* 0x1be4: first guidance item group index   */
extern int g_inventory[];     /* 0x1be6: per-item owned counts             */
extern int g_guidance_stops[];/* 0x1be8: per-slider-stop enable flags      */

extern struct player far *g_current_player;  /* 0x5182 */
extern struct shield far *g_current_shield;  /* 0xe1de */
extern int g_item_parachute;       /* 0xd554 */
extern int g_item_battery;         /* 0xd556 */
extern int g_item_contact_trigger; /* 0xd566 */
extern int g_item_no_guidance;     /* 0xd548 */

extern int fuel_tank_present();    /* 2a16:06be */
extern int fuel_remaining();       /* 2a16:06e9 */

extern int  cfg_status_bar;        /* 0x5142: STATUS_BAR config flag */
extern void play_tone();           /* 4571:0007: freq, duration */
extern void status_bar_save();     /* 44e7:01c5 */
extern void status_bar_restore();  /* 44e7:0147 */
extern void status_draw_trigger(); /* 3713:0229: (player) */

extern int  g_wid_trigger;         /* 0xce42: items[] index of the trigger widget   */
extern int  g_wid_guidance;        /* 0xce3c: items[] index of the guidance widget  */
extern int  g_wid_shield;          /* 0xce3e: items[] index of the shield widget    */
extern struct shield g_shields[];  /* 0x616c: shield table, stride 0x10             */
extern void set_guidance();        /* 2a16:14e9: (player, group) */
extern void status_draw_shield();  /* 3713:0000: (player) */
extern void tk_refresh();          /* 3f19:37bc: (dlg) */
extern void toggle_contact_trigger();  /* 27a8:0e45 (same module) */
extern void toggle_parachute();    /* 27a8:11d5 (same module, defined below) */
extern int  use_battery();         /* 27a8:13dd (same module) */
extern void control_panel_draw_shields();  /* 27a8:0eb7 (same module) */
extern void shield_activate();     /* 3191:0455: (player, shield, dlg) */
extern void tk_close();            /* 3f19:033b: (dlg) */
extern void draw_shield_line();    /* 3f19:3fb1: (x2, x1, y) */
extern void redraw_main();         /* 3912:0465 */
extern void panel_close_cleanup(); /* 2667:0004 */
extern int  g_control_panel_active;/* 0x1c16 */
extern struct shield far *g_shield_ptrs[];  /* 0x61cc */

extern struct cp_win far *g_panel_win;  /* 0xce4c: the open control-panel window */
extern int  g_shield_anim;         /* 0x1c18: non-zero while the bar animates   */
extern int  g_color_panel;         /* 0xef28 */
extern int  g_color_text;          /* 0xef22 */
extern int  g_color_dim;           /* 0xef24 */
extern int  g_wid_parachute;       /* 0xce46: items[] index of the parachute widget */
extern int  g_wid_pchute_icon;     /* 0xce44: items[] index of the parachute icon   */
extern void set_text_color();      /* 3ea1:028f */
extern void draw_text();           /* 4589:0684: (x, y, far string) */
extern void draw_item_icon();      /* 1f71:0210: (x, y, size, bitmap) */
extern void status_draw_parachute(); /* 3713:032e: (player) */
extern char      g_pchute_fmt[];   /* 0x1c56: near format string (passed as ds:off) */
extern int  sprintf();
extern char      g_text_buf[];     /* 0xe05e: formatted-text buffer */
extern char far *g_pchute_on_a;    /* 0x221c */
extern char far *g_pchute_off_a;   /* 0x2220 */
extern int       g_pchute_icon;    /* 0x6e2a: parachute glyph */
extern void (*g_fill_rect)();      /* 0xef14: (x1,y1,x2,y2,colour) far-ptr */

/* panel_guidance_enabled (27a8:000d): widget callback -- 1 if the player owns
 * any guidance item; always 0 in the Auto Defense panel. */
int panel_guidance_enabled()
{
    int i;

    if (g_panel_mode == 1)
        return 0;
    for (i = g_guidance_base + 2; i < (g_guidance_base + 1) * 2; i++) {
        if (g_inventory[i] != 0)
            return 1;
    }
    return 0;
}

/* panel_shield_can_engage (27a8:004f): 1 when the shield widget should be
 * active for the current player. */
int panel_shield_can_engage()
{
    struct shield far *p;

    if (g_current_shield->fe < 0) {
        if (g_current_player->f96 != 0)
            return 1;
    } else {
        p = g_current_player->fc6;
        if (p != g_current_shield || g_current_player->f96 != p->f2)
            return 1;
    }
    return 0;
}

/* panel_battery_enabled (27a8:00bc): owns a battery, outside Auto Defense. */
int panel_battery_enabled()
{
    if (g_panel_mode == 0 && g_current_player->inv[g_item_battery] > 0)
        return 1;
    return 0;
}

/* panel_fuel_enabled (27a8:00f2): has a fuel tank with fuel left. */
int panel_fuel_enabled()
{
    if (g_panel_mode == 0 && fuel_tank_present(g_current_player) &&
        fuel_remaining(g_current_player) > 0)
        return 1;
    return 0;
}

/* panel_parachute_enabled (27a8:013a): owns a parachute. */
int panel_parachute_enabled()
{
    if (g_current_player->inv[g_item_parachute] > 0)
        return 1;
    return 0;
}

/* panel_trigger_enabled (27a8:0169): owns a contact trigger, outside Auto
 * Defense. */
int panel_trigger_enabled()
{
    if (g_panel_mode == 0 && g_current_player->inv[g_item_contact_trigger] > 0)
        return 1;
    return 0;
}

/* key_is_digit (27a8:019f): 1 for '0'..'9'. */
int key_is_digit(c)
int c;
{
    return (c >= '0' && c <= '9');
}

/* panel_threshold_enabled (27a8:01c5): the threshold widget is active. */
int panel_threshold_enabled()
{
    if (g_current_player->f28 != 0)
        return 1;
    return 0;
}

/* panel_update_guidance_stops (27a8:01e9): set each slider-stop flag from
 * whether the player owns the matching guidance item. */
void panel_update_guidance_stops()
{
    int i;

    for (i = 1; i <= g_guidance_base; i++) {
        if (g_current_player->inv[i + g_item_no_guidance] != 0)
            g_guidance_stops[g_guidance_base + i] = 1;
        else
            g_guidance_stops[g_guidance_base + i] = 0;
    }
    return;
}

/* control_panel_after_action (27a8:067f): after the panel closes, copy any
 * widget whose value changed back onto the player -- the contact trigger (via
 * toggle_contact_trigger), the guidance group, and the active shield -- then
 * refresh.  Three independent change checks; the shield block also holds the
 * final tk_refresh, so an unchanged shield skips it. */
int control_panel_after_action(dlg)
struct cp_win far *dlg;
{
    if (dlg->items[g_wid_trigger]->value != g_current_player->f2a)
        toggle_contact_trigger(1);

    if (dlg->items[g_wid_guidance]->value != g_current_player->f9a - g_item_no_guidance)
        set_guidance(g_current_player, dlg->items[g_wid_guidance]->value + g_item_no_guidance);

    if (dlg->items[g_wid_shield]->value != g_current_shield->id) {
        g_current_shield = &g_shields[dlg->items[g_wid_shield]->value];
        if (g_panel_mode == 0 && cfg_status_bar != 0)
            status_draw_shield(g_current_player);
        tk_refresh(dlg);
    }
    return 0;
}

/* control_panel_action (27a8:076e): a widget's action callback.  Dispatch on the
 * triggering widget's value: 1 = use a battery, 2 = toggle the parachute, 3 = move
 * the tank (closes the panel, returns 2), 4 = engage the selected shield. */
int control_panel_action(dlg, which)
struct cp_win far *dlg;
int which;
{
    switch (dlg->items[which]->value) {
    case 1:
        use_battery(1);
        break;
    case 2:
        play_tone(0x64, 0x14);
        toggle_parachute(1);
        break;
    case 4:
        if (panel_shield_can_engage() != 0) {
            shield_activate(g_current_player, g_current_shield, dlg);
            (*g_fill_rect)(g_panel_win->x + 5, g_panel_win->y + 0x3e,
                           g_panel_win->x2 - 5, g_panel_win->y + 0x48, g_color_panel);
            control_panel_draw_shields();
            if (g_current_shield->fe >= 0 &&
                g_current_player->inv[g_current_shield->fe] <= 0) {
                draw_shield_line(
                    dlg->items[g_wid_shield]->f1e[g_current_shield->id + 1] + dlg->x,
                    dlg->items[g_wid_shield]->f1e[0] + dlg->x,
                    dlg->y + dlg->items[g_wid_shield]->f4e - 7);
                dlg->items[g_wid_shield]->value = 0;
                g_current_shield = g_shield_ptrs[0];
            }
            tk_refresh(dlg);
        }
        break;
    case 3:
        tk_close(dlg);
        redraw_main();
        g_control_panel_active = 0;
        g_shield_anim = 0;
        panel_close_cleanup();
        return 2;
    }
    return 0;
}

/* toggle_contact_trigger (27a8:0e45): flip the contact-trigger armed flag.  If
 * the player owns no contact trigger, just beep low and return; otherwise beep
 * high, toggle player->f2a, and (only in the normal panel with the status bar
 * on) refresh the status-bar trigger indicator. */
void toggle_contact_trigger()
{
    if (g_current_player->inv[g_item_contact_trigger] <= 0) {
        play_tone(0xc8, 0x28);
        return;
    }
    play_tone(0x14, 5);
    g_current_player->f2a ^= 1;
    if (g_panel_mode == 0 && cfg_status_bar != 0) {
        status_bar_save();
        status_draw_trigger(g_current_player);
        status_bar_restore();
    }
}

/* control_panel_draw_shield_bar (27a8:1131): draw (or clear) the shield-strength
 * bar during the charging animation.  h==0 clears it (panel colour, full box);
 * otherwise draws it h tall from the bottom (clamped off the very-bottom row).
 * Does nothing while the panel is closed (g_shield_anim == 0). */
void control_panel_draw_shield_bar(h)
register int h;
{
    register int top;

    if (g_shield_anim != 0) {
        if (h == 0) {
            (*g_fill_rect)(g_panel_win->x2 - 0x69, g_panel_win->y + 0x31,
                           g_panel_win->x2 - 5, g_panel_win->y + 0x3a, g_color_panel);
        } else {
            top = g_panel_win->x2 + h - 0x6a;
            if (g_panel_win->x2 - 0x6a == top)
                top = g_panel_win->x2 - 0x69;
            (*g_fill_rect)(g_panel_win->x2 - 0x69, g_panel_win->y + 0x31,
                           top, g_panel_win->y + 0x3a, g_current_player->f1a);
        }
    }
    return;
}

/* toggle_parachute (27a8:11d5): arm/disarm the parachute.  With toggle set, flip
 * player->f28 (only if a parachute is owned); normalise f28 to 0 when none is
 * owned.  While the panel is open redraw the parachute widget -- its box (only
 * when toggling), its "deployed/passive" label in the owned/not colour, and its
 * icon -- then refresh.  Always update the status bar in the normal panel. */
void toggle_parachute(toggle)
register int toggle;
{
    if (toggle != 0) {
        if (g_current_player->inv[g_item_parachute] == 0)
            return;
        g_current_player->f28 ^= 1;
    }
    if (g_current_player->inv[g_item_parachute] == 0)
        g_current_player->f28 = 0;

    if (g_shield_anim != 0) {
        if (toggle != 0)
            (*g_fill_rect)(g_panel_win->items[g_wid_parachute]->f50 + g_panel_win->x,
                           g_panel_win->y + g_panel_win->items[g_wid_parachute]->f4a,
                           g_panel_win->x2 - 0x2d,
                           g_panel_win->y + g_panel_win->items[g_wid_parachute]->f4e,
                           g_color_panel);

        if (g_current_player->inv[g_item_parachute] == 0)
            set_text_color(g_color_dim);
        else
            set_text_color(g_color_text);
        sprintf(g_text_buf, g_pchute_fmt,
                g_current_player->f28 != 0 ? g_pchute_on_a : g_pchute_off_a);
        draw_text(g_panel_win->items[g_wid_parachute]->f50 + g_panel_win->x,
                  g_panel_win->y + g_panel_win->items[g_wid_parachute]->f4a, g_text_buf);
        if (g_current_player->f28 != 0)
            set_text_color(g_color_text);
        else
            set_text_color(g_color_dim);
        draw_item_icon(g_panel_win->items[g_wid_pchute_icon]->f48 + g_panel_win->x - 0xd,
                       g_panel_win->y + g_panel_win->items[g_wid_pchute_icon]->f4a + 1,
                       8, g_pchute_icon);
        tk_refresh(g_panel_win);
    }
    if (g_panel_mode == 0 && cfg_status_bar != 0)
        status_draw_parachute(g_current_player);
    return;
}
