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
};
struct cp_win {
    char _a[0x20];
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

struct cp_geom { int f0; int f2; int f4; };     /* panel box geometry */
extern struct cp_geom far *g_panel_geom;  /* 0xce4c */
extern int  g_shield_anim;         /* 0x1c18: non-zero while the bar animates   */
extern int  g_color_panel;         /* 0xef28 */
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
        if (g_current_player->f96 == 0)
            return 0;
    } else {
        p = g_current_player->fc6;
        if (p == g_current_shield && g_current_player->f96 == p->f2)
            return 0;
    }
    return 1;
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
            (*g_fill_rect)(g_panel_geom->f4 - 0x69, g_panel_geom->f2 + 0x31,
                           g_panel_geom->f4 - 5, g_panel_geom->f2 + 0x3a, g_color_panel);
        } else {
            top = g_panel_geom->f4 + h - 0x6a;
            if (g_panel_geom->f4 - 0x6a == top)
                top = g_panel_geom->f4 - 0x69;
            (*g_fill_rect)(g_panel_geom->f4 - 0x69, g_panel_geom->f2 + 0x31,
                           top, g_panel_geom->f2 + 0x3a, g_current_player->f1a);
        }
    }
    return;
}
