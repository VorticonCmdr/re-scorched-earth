/* controlpanel.c -- the tank control panel (Ghidra segment 27a8).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v -w-pro controlpanel.c  (this module HAS the stack check -> -N on)
 *
 * Complete: 18/18 functions, TEXT 0x16ee.  The only unmasked bytes are the
 * linker's 9a->90 on forward calls.  -w-pro only silences the prototype warning,
 * which otherwise stops BCC at 100 warnings.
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
    int  f2c;                 /* +0x2c: shield-engage threshold */
    char _b[0x96 - 0x2e];
    int  f96;                 /* +0x96 */
    char _c1[0x9a - 0x98];
    int  f9a;                 /* +0x9a: guidance-item group base */
    char _c2a[0xa2 - 0x9c];
    long health;              /* +0xa2: current health (long) */
    char _c2b[0xb2 - 0xa6];
    int far *inv;             /* +0xb2: per-item owned counts */
    char far *name;           /* +0xb6: player name string */
    char _d[0xc6 - 0xba];
    struct shield far *fc6;   /* +0xc6 */
};

/* control-panel dialog records */
struct cp_item {
    char _a00[0x02];
    int  f2;                  /* +0x02: shown/active flag */
    char _a01[0x0c - 0x04];
    int  f0c;                 /* +0x0c */
    int  value;               /* +0x0e */
    char _b0[0x16 - 0x10];
    char far *f16;            /* +0x16: edit-field text pointer */
    char _b1[0x1e - 0x1a];
    int far *f1e;             /* +0x1e: far ptr to the widget's x-offset table */
    char _c[0x48 - 0x22];
    int  f48;                 /* +0x48 */
    int  f4a;                 /* +0x4a */
    int  f4c;                 /* +0x4c */
    int  f4e;                 /* +0x4e */
    int  f50;                 /* +0x50 */
};
struct cp_win {
    int  x;                   /* +0x00 */
    int  y;                   /* +0x02 */
    int  x2;                  /* +0x04 */
    char _a0[0x0c - 6];
    int  f0c;                 /* +0x0c */
    char _a1[0x14 - 0x0e];
    void (far *on_draw)();    /* +0x14 */
    void (far *on_change)();  /* +0x18 */
    char _a2[0x20 - 0x1c];
    struct cp_item far *items[1];  /* +0x20 */
};

extern int g_auto_defense_panel;      /* 0x5108: 1 in the Auto Defense panel       */
extern int g_guidance_count;   /* 0x1be4: first guidance item group index   */
extern int g_guidance_widoff[];/* 0x1be6: slider stops: x of each, then a flag for each */
extern int g_shield_widoff[];/* 0x1bfe: the same for the shields */

extern struct player far *g_current_player;  /* 0x5182 */
extern struct shield far *g_current_shield;  /* 0xe1de */
extern int g_item_parachute;       /* 0xd554 */
extern int g_item_battery;         /* 0xd556 */
extern int g_item_contact_trigger; /* 0xd566 */
extern int g_item_no_guidance;     /* 0xd548 */

extern int tank_can_move();    /* 2a16:06be */
extern int player_fuel();       /* 2a16:06e9 */

extern int  cfg_status_bar;        /* 0x5142: STATUS_BAR config flag */
extern void beep();           /* 4571:0007: freq, duration */
extern void pointer_hide();     /* 44e7:01c5 */
extern void pointer_show();  /* 44e7:0147 */
extern void status_draw_trigger(); /* 3713:0229: (player) */

extern int  g_wid_trigger;         /* 0xce42: items[] index of the trigger widget   */
extern int  g_wid_guidance;        /* 0xce3c: items[] index of the guidance widget  */
extern int  g_wid_shield;          /* 0xce3e: items[] index of the shield widget    */
extern struct shield g_shield_types[];  /* 0x616c: shield table, stride 0x10             */
extern void player_set_guidance();        /* 2a16:14e9: (player, group) */
extern void status_draw_shield();  /* 3713:0000: (player) */
extern void dialog_update_enabled();          /* 3f19:37bc: (dlg) */
extern void toggle_contact_trigger();  /* 27a8:0e45 (same module) */
extern void toggle_parachute();    /* 27a8:11d5 (same module, defined below) */
extern int  use_battery();         /* 27a8:13dd (same module) */
extern void control_panel_draw_shields();  /* 27a8:0eb7 (same module) */
extern void shield_activate();     /* 3191:0455: (player, shield, dlg) */
extern void dialog_restore_background();            /* 3f19:033b: (dlg) */
extern void slider_animate_knob();    /* 3f19:3fb1: (x2, x1, y) */
extern void draw_all_tanks();         /* 3912:0465 */
extern void tank_move_panel(); /* 2667:0004 */
extern int  g_control_panel_active;/* 0x1c16 */
extern struct shield far *g_shield_ptrs[];  /* 0x61cc */

extern struct cp_win far *g_panel_win;  /* 0xce4c: the open control-panel window */
extern int  g_control_panel_drawn;         /* 0x1c18: non-zero while the bar animates   */
extern int  g_color_panel;         /* 0xef28 */
extern int  g_color_text;          /* 0xef22 */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_wid_parachute;       /* 0xce46: items[] index of the parachute widget */
extern int  g_wid_pchute_icon;     /* 0xce44: items[] index of the parachute icon   */
extern void set_draw_color();      /* 3ea1:028f */
extern void draw_text();           /* 4589:0684: (x, y, far string) */
extern void draw_small_icon();      /* 1f71:0210: (x, y, size, bitmap) */
extern void status_draw_parachute(); /* 3713:032e: (player) */
extern char      g_pchute_fmt[];   /* 0x1c56: near format string (passed as ds:off) */
extern int  sprintf();
extern char      g_text_buffer[];     /* 0xe05e: formatted-text buffer */
extern char far *g_msg_deployed;    /* 0x221c */
extern char far *g_msg_passive;   /* 0x2220 */
extern int       g_draw_color;    /* 0x6e2a: parachute glyph */
extern void (*g_fill_rect)();      /* 0xef14: (x1,y1,x2,y2,colour) far-ptr */

/* panel_guidance_enabled (27a8:000d): widget callback -- 1 if the player owns
 * any guidance item; always 0 in the Auto Defense panel. */
int panel_guidance_enabled()
{
    int i;

    if (g_auto_defense_panel == 1)
        return 0;
    for (i = g_guidance_count + 2; i < (g_guidance_count + 1) * 2; i++) {
        if (g_guidance_widoff[i] != 0)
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
    if (g_auto_defense_panel == 0 && g_current_player->inv[g_item_battery] > 0)
        return 1;
    return 0;
}

/* panel_fuel_enabled (27a8:00f2): has a fuel tank with fuel left. */
int panel_fuel_enabled()
{
    if (g_auto_defense_panel == 0 && tank_can_move(g_current_player) &&
        player_fuel(g_current_player) > 0)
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
    if (g_auto_defense_panel == 0 && g_current_player->inv[g_item_contact_trigger] > 0)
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

    for (i = 1; i <= g_guidance_count; i++) {
        if (g_current_player->inv[i + g_item_no_guidance] != 0)
            g_guidance_widoff[g_guidance_count + i + 1] = 1;
        else
            g_guidance_widoff[g_guidance_count + i + 1] = 0;
    }
    return;
}

/* --- control_panel_draw (27a8:023e) externs --- */
extern void (*g_hline)();     /* 0xef0c */
extern void draw_sunken_frame();          /* 3dab:0180 */
extern void draw_item_icon();     /* 1f71:00c7 */
extern int  g_unused_5100;                /* 0x5100 */
extern char g_buf1c1c[], g_buf1c1f[], g_buf1c22[], g_buf1c25[];
extern int  g_wid_x40, g_wid_x4a, g_wid_x48;  /* 0xce40/0xce4a/0xce48 */
extern char far *g_msg_none;       /* 0x2284 */

/* control_panel_draw (27a8:023e): the panel's on_draw callback -- three
 * separator lines, then either the centred player name (defense mode) or the
 * health / batteries / fuel / guidance rows (normal mode), the guidance-item
 * icons and counts, and finally the parachute and shield sub-panels. */
void control_panel_draw(win)
struct cp_win far *win;
{
    int c;
    int dy;
    register int i;

    (*g_hline)(g_panel_win->x + 4, g_panel_win->x2 - 4,
                    g_panel_win->y + 0x20, g_current_player->f1a);
    (*g_hline)(g_panel_win->x + 4, g_panel_win->x2 - 4,
                    g_panel_win->y + 0x57, g_current_player->f1a);
    (*g_hline)(g_panel_win->x + 4, g_panel_win->x2 - 4,
                    g_panel_win->y + 0x7c, g_current_player->f1a);
    if (g_auto_defense_panel != 0) {
        dy = win->y;
        c = win->x2 - win->x - 8 - text_width(g_current_player->name);
        c >>= 1;
        (*g_fill_rect)(win->x + 4, dy + 5, win->x + c, dy + 0x10,
                       g_current_player->f1a);
        (*g_fill_rect)(win->x2 - c, dy + 5, win->x2 - 4, dy + 0x10,
                       g_current_player->f1a);
        draw_sunken_frame(win->x + 4, dy + 5, win->x + c, dy + 0x10);
        draw_sunken_frame(win->x2 - c, dy + 5, win->x2 - 4, dy + 0x10);
    } else {
        set_draw_color(g_color_text);
        draw_text(win->items[g_wid_x40]->f50 + win->x,
                  win->y + win->items[g_wid_x40]->f4a,
                  g_buf1c1c, g_current_player->health);
        if (g_current_player->inv[g_item_battery] == 0)
            set_draw_color(g_color_disabled);
        draw_text(win->items[g_wid_x4a]->f50 + win->x,
                  win->y + win->items[g_wid_x4a]->f4a,
                  g_buf1c1f, g_current_player->inv[g_item_battery]);
    }
    if (g_unused_5100 != 0) {
        if (win->items[g_wid_pchute_icon]->f2 != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_small_icon(win->items[g_wid_pchute_icon]->f48 + win->x - 0xd,
                       win->y + win->items[g_wid_pchute_icon]->f4a + 1,
                       8, g_draw_color);
    }
    if (win->items[g_wid_x48]->f2 != 0)
        set_draw_color(g_color_text);
    else
        set_draw_color(g_color_disabled);
    draw_text(win->items[g_wid_x48]->f4c + win->x,
              win->y + win->items[g_wid_x48]->f4a,
              g_buf1c22, player_fuel(g_current_player));
    panel_update_guidance_stops();
    if (panel_guidance_enabled)
        set_draw_color(g_color_text);
    else
        set_draw_color(g_color_disabled);
    draw_text(g_panel_win->x + 8, g_panel_win->y + 0x67, g_msg_none);
    for (i = 1; i <= g_guidance_count; i++) {
        if (g_guidance_widoff[g_guidance_count + i + 1] == 0)
            continue;
        sprintf(g_text_buffer, g_buf1c25,
                g_current_player->inv[g_item_no_guidance + i]);
        draw_text(g_guidance_widoff[i] + g_panel_win->x - 0x11,
                  g_panel_win->y + 0x67, g_text_buffer);
        draw_item_icon(g_guidance_widoff[i] + g_panel_win->x - 5,
                        g_panel_win->y + 0x67, g_item_no_guidance + i,
                        g_color_text);
    }
    toggle_parachute(0);
    control_panel_draw_shields();
    return;
}

/* control_panel_after_action (27a8:067f): after the panel closes, copy any
 * widget whose value changed back onto the player -- the contact trigger (via
 * toggle_contact_trigger), the guidance group, and the active shield -- then
 * refresh.  Three independent change checks; the shield block also holds the
 * final dialog_update_enabled, so an unchanged shield skips it. */
int control_panel_after_action(dlg)
struct cp_win far *dlg;
{
    if (dlg->items[g_wid_trigger]->value != g_current_player->f2a)
        toggle_contact_trigger(1);

    if (dlg->items[g_wid_guidance]->value != g_current_player->f9a - g_item_no_guidance)
        player_set_guidance(g_current_player, dlg->items[g_wid_guidance]->value + g_item_no_guidance);

    if (dlg->items[g_wid_shield]->value != g_current_shield->id) {
        g_current_shield = &g_shield_types[dlg->items[g_wid_shield]->value];
        if (g_auto_defense_panel == 0 && cfg_status_bar != 0)
            status_draw_shield(g_current_player);
        dialog_update_enabled(dlg);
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
        beep(0x64, 0x14);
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
                slider_animate_knob(
                    dlg->items[g_wid_shield]->f1e[g_current_shield->id + 1] + dlg->x,
                    dlg->items[g_wid_shield]->f1e[0] + dlg->x,
                    dlg->y + dlg->items[g_wid_shield]->f4e - 7);
                dlg->items[g_wid_shield]->value = 0;
                g_current_shield = g_shield_ptrs[0];
            }
            dialog_update_enabled(dlg);
        }
        break;
    case 3:
        dialog_restore_background(dlg);
        draw_all_tanks();
        g_control_panel_active = 0;
        g_control_panel_drawn = 0;
        tank_move_panel();
        return 2;
    }
    return 0;
}

/* --- tank_control_panel (27a8:0930) externs --- */
extern int  g_panel_geom_dirty;    /* 0x1c1a */
extern int  g_shield_kind_count;        /* 0x61e4 */
extern char far *g_msg_none;       /* 0x2284 */
extern int  g_wid_x40;             /* 0xce40 */
extern int  g_wid_x48;             /* 0xce48 */
extern int  g_wid_x4a;             /* 0xce4a */
extern int  g_wid_shield_btn;      /* 0xce3a */
extern char far *g_msg_auto_defense_system, *g_msg_remaining_power, *g_msg_batteries, *g_msg_parachutes_button, *g_msg_triggers_button,
               *g_msg_guidance_button, *g_msg_passive, *g_msg_energy_left, *g_msg_fuel_remaining;
extern char g_buf1c29[], g_buf1c2c[], g_buf1c33[], g_buf1c35[],
            g_buf1c3c[], g_buf1c3f[], g_buf1c42[];
extern int  text_width();          /* 4589:0b87 */
extern void set_vga_color();      /* 456b:0005 */
extern struct cp_win far *dialog_create();  /* 3f19:00e2 */
extern int  dialog_add_label();        /* 3f19:2577 */
extern int  dialog_add_action_label();       /* 3f19:26c2 */
extern int  dialog_add_checkbox();       /* 3f19:2f39 */
extern int  dialog_add_text_field();         /* 3f19:30be */
extern int  dialog_add_slider();       /* 3f19:3dfa */
extern void dialog_fit_size();         /* 3f19:36db */
extern void dialog_center_widget();             /* 3f19:2c62 */
extern void dialog_run();              /* 3f19:045d */
extern void dialog_destroy();             /* 3f19:024c */
extern void control_panel_draw();  /* 27a8:023e (not yet reconstructed) */
extern int  atol();          /* 0:3f49 */
extern void dialog_ok();          /* 3f19:17d0 (passed by far address) */

/* tank_control_panel (27a8:0930): build and run the main tank control-panel
 * dialog (power/angle widgets, battery/fuel/parachute/trigger buttons, the
 * guidance and shield sliders, the shield-engage threshold edit), then apply
 * the threshold edit value and redraw.  Plain C (pattern 15). */
void tank_control_panel()
{
    struct cp_win far *win;
    int label1, label2;
    struct cp_win far *w_a, *w_b, *w_c;
    char far *s;

    g_control_panel_drawn = 1;
    if (g_panel_geom_dirty != 0) {
        int w, j;

        w = text_width(g_msg_none) - 0x17;
        g_panel_geom_dirty = 0;
        for (j = 1; j <= g_guidance_count; j++)
            g_guidance_widoff[j] += w;
        for (j = 1; j <= g_shield_kind_count; j++)
            g_shield_widoff[j] += w;
    }
    g_control_panel_active = 1;
    set_vga_color(0xa0, 0x14, 0x3c, 0x14);
    win = dialog_create(0x1e, 0x32, 0xb4, 0x8e);
    g_panel_win = win;
    w_a = win; w_a->on_draw = control_panel_draw;
    w_b = win; w_b->f0c = 1;
    w_c = win; w_c->on_change = control_panel_after_action;
    panel_update_guidance_stops();
    if (g_auto_defense_panel != 0) {
        label1 = dialog_add_label(win, 0, 5, g_current_player->name, dialog_ok);
        label2 = dialog_add_label(win, 0, 0x13, g_msg_auto_defense_system, dialog_ok);
    } else {
        g_wid_x40 = dialog_add_label(win, 6, 5, g_msg_remaining_power, dialog_ok);
        win->items[g_wid_x40]->f50 = win->items[g_wid_x40]->f4c + 5;
        g_wid_x4a = dialog_add_action_label(win, 6, 0x13, g_msg_batteries,
                                  panel_battery_enabled, 1, control_panel_action);
        win->items[g_wid_x4a]->f50 += 5;
        win->items[g_wid_x4a]->f4c += text_width(g_buf1c29) + 0xa;
    }
    sprintf(g_text_buffer, g_buf1c2c, g_msg_parachutes_button,
            g_current_player->inv[g_item_parachute]);
    g_wid_parachute = dialog_add_action_label(win, 6, 0x22, g_text_buffer,
                                    panel_parachute_enabled, 2, control_panel_action);
    win->items[g_wid_parachute]->f50 += 5;
    win->items[g_wid_parachute]->f4c += text_width(g_buf1c33) * 2
                                        + text_width(g_msg_passive) + 5;
    sprintf(g_text_buffer, g_buf1c35, g_msg_triggers_button,
            g_current_player->inv[g_item_contact_trigger]);
    g_wid_trigger = dialog_add_checkbox(win, 0x5f, 0x59, g_text_buffer,
                                  panel_trigger_enabled, g_current_player->f2a);
    sprintf(g_text_buffer, g_buf1c3c, g_current_player->f2c);
    g_wid_pchute_icon = dialog_add_text_field(win, 0xb5, 0x22, 0, 0,
                                    panel_threshold_enabled, g_text_buffer,
                                    key_is_digit, 3);
    win->items[g_wid_pchute_icon]->f0c = 0x76;
    dialog_add_label(win, 6, 0x59, g_msg_guidance_button, panel_guidance_enabled);
    g_wid_guidance = dialog_add_slider(win, g_guidance_count + 1, g_guidance_widoff, 0x72,
                                   panel_guidance_enabled,
                                   g_current_player->f9a - g_item_no_guidance,
                                   g_msg_guidance_button);
    win->items[g_wid_guidance]->f4a -= 0x11;
    g_wid_shield = dialog_add_slider(win, g_shield_kind_count + 1, g_shield_widoff, 0x4c,
                                 dialog_ok, g_current_shield->id, g_buf1c3f);
    win->items[g_wid_shield]->f4a -= 0x11;
    g_wid_shield_btn = dialog_add_action_label(win, 6, 0x30, g_msg_energy_left,
                                     panel_shield_can_engage, 4, control_panel_action);
    g_wid_x48 = dialog_add_action_label(win, 6, 0x7f, g_msg_fuel_remaining,
                              panel_fuel_enabled, 3, control_panel_action);
    win->items[g_wid_x48]->f50 += 5;
    win->items[g_wid_x48]->f4c += text_width(g_buf1c42) + 0xa;
    dialog_fit_size(win, 0xa);
    if (g_auto_defense_panel != 0) {
        dialog_center_widget(win, label1);
        dialog_center_widget(win, label2);
    }
    dialog_run(win, 1);
    s = win->items[g_wid_pchute_icon]->f16;
    g_current_player->f2c = atol(s);
    dialog_destroy(win);
    draw_all_tanks();
    g_control_panel_active = 0;
    g_control_panel_drawn = 0;
    return;
}

/* toggle_contact_trigger (27a8:0e45): flip the contact-trigger armed flag.  If
 * the player owns no contact trigger, just beep low and return; otherwise beep
 * high, toggle player->f2a, and (only in the normal panel with the status bar
 * on) refresh the status-bar trigger indicator. */
void toggle_contact_trigger()
{
    if (g_current_player->inv[g_item_contact_trigger] <= 0) {
        beep(0xc8, 0x28);
        return;
    }
    beep(0x14, 5);
    g_current_player->f2a ^= 1;
    if (g_auto_defense_panel == 0 && cfg_status_bar != 0) {
        pointer_hide();
        status_draw_trigger(g_current_player);
        pointer_show();
    }
}

/* --- control_panel_draw_shields (27a8:0eb7) externs --- */
extern void assert_failed();        /* 2d0b:00da: (file, long line) */
extern char g_cp_assert_file[];     /* 0x1c47: __FILE__ string (ds:off)      */
extern char far *g_msg_none;    /* 0x2284: multi-line shield-name string */
extern char g_fmt_shieldcount[];    /* 0x1c52: near "%d"-style count format  */
extern int  g_shield_kind_count;    /* 0x61e4: highest shield kind (5)       */
extern int  player_shield_percent();/* 2a16:121f: (player) -> energy percent */

/* control_panel_draw_shields (27a8:0eb7): draw the shield-name list, then for each
 * owned shield kind its count and icon (the active one highlighted), and finally a
 * strength bar for the active shield.  Asserts the panel exists first. */
void control_panel_draw_shields()
{
    int bar;                        /* [bp-2] */
    struct shield far *active;      /* [bp-6](off)/[bp-4](seg) */
    int i;                          /* di */

    if (g_control_panel_drawn)              /* assert() macro: empty true arm */
        ;
    else
        assert_failed(g_cp_assert_file, 360L);
    if (g_current_player->f96 > 0)
        active = g_current_player->fc6;
    else
        active = 0;
    if (active == 0)
        set_draw_color(0xa0);
    else
        set_draw_color(g_color_text);
    draw_text(g_panel_win->x + 8, g_panel_win->y + 0x3e, g_msg_none);
    for (i = 1; i <= g_shield_kind_count; i++) {
        if (g_current_player->inv[g_shield_types[i].fe] != 0)
            g_shield_widoff[g_shield_kind_count + i + 1] = 1;
        else
            g_shield_widoff[g_shield_kind_count + i + 1] = 0;
        if (g_current_player->inv[g_shield_types[i].fe] <= 0)
            continue;
        if (&g_shield_types[i] == active)
            set_draw_color(0xa0);
        else
            set_draw_color(g_color_text);
        sprintf(g_text_buffer, g_fmt_shieldcount,
                g_current_player->inv[g_shield_types[i].fe]);
        draw_text(g_shield_widoff[i] + g_panel_win->x - 0x11,
                  g_panel_win->y + 0x3e, g_text_buffer);
        draw_item_icon(g_shield_widoff[i] + g_panel_win->x - 5,
                        g_panel_win->y + 0x3e, g_shield_types[i].fe,
                        &g_shield_types[i] == active ? 0xa0 : g_color_text);
    }
    draw_sunken_frame(g_panel_win->x2 - 0x6a, g_panel_win->y + 0x30,
               g_panel_win->x2 - 5, g_panel_win->y + 0x3b);
    if (active != 0) {
        bar = player_shield_percent(g_current_player) + g_panel_win->x2 - 0x6a;
        if (g_panel_win->x2 - 0x6a == bar)
            bar = g_panel_win->x2 - 0x69;
        (*g_fill_rect)(g_panel_win->x2 - 0x69, g_panel_win->y + 0x31,
                       bar, g_panel_win->y + 0x3a, g_current_player->f1a);
    }
    return;
}

/* control_panel_draw_shield_bar (27a8:1131): draw (or clear) the shield-strength
 * bar during the charging animation.  h==0 clears it (panel colour, full box);
 * otherwise draws it h tall from the bottom (clamped off the very-bottom row).
 * Does nothing while the panel is closed (g_control_panel_drawn == 0). */
void control_panel_draw_shield_bar(h)
register int h;
{
    register int top;

    if (g_control_panel_drawn != 0) {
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

    if (g_control_panel_drawn != 0) {
        if (toggle != 0)
            (*g_fill_rect)(g_panel_win->items[g_wid_parachute]->f50 + g_panel_win->x,
                           g_panel_win->y + g_panel_win->items[g_wid_parachute]->f4a,
                           g_panel_win->x2 - 0x2d,
                           g_panel_win->y + g_panel_win->items[g_wid_parachute]->f4e,
                           g_color_panel);

        if (g_current_player->inv[g_item_parachute] == 0)
            set_draw_color(g_color_disabled);
        else
            set_draw_color(g_color_text);
        sprintf(g_text_buffer, g_pchute_fmt,
                g_current_player->f28 != 0 ? g_msg_deployed : g_msg_passive);
        draw_text(g_panel_win->items[g_wid_parachute]->f50 + g_panel_win->x,
                  g_panel_win->y + g_panel_win->items[g_wid_parachute]->f4a, g_text_buffer);
        if (g_current_player->f28 != 0)
            set_draw_color(g_color_text);
        else
            set_draw_color(g_color_disabled);
        draw_small_icon(g_panel_win->items[g_wid_pchute_icon]->f48 + g_panel_win->x - 0xd,
                       g_panel_win->y + g_panel_win->items[g_wid_pchute_icon]->f4a + 1,
                       8, g_draw_color);
        dialog_update_enabled(g_panel_win);
    }
    if (g_auto_defense_panel == 0 && cfg_status_bar != 0)
        status_draw_parachute(g_current_player);
    return;
}

/* --- use_battery (27a8:13dd) externs --- */
extern void player_damage();        /* 2a16:0fe8: (player, amount, flag)      */
extern void status_draw_battery();   /* 3713:036b: (player)                    */
extern char g_fmt_health[];         /* 0x1c5b */
extern char g_fmt_power[];          /* 0x1c5e */
extern char g_fmt_battery[];        /* 0x1c62 */
extern int  g_status_max_power_x;      /* 0xe9ea */
extern int  g_status_battery_num_x;      /* 0xe9ec */
extern int  g_status_y;             /* 0x518e */

/* use_battery (27a8:13dd): with use set, spend one battery for 10 health (beep
 * and leave if there is none, in the Auto Defense panel, or at full health) and
 * redraw the health line and the status bar; always redraw the battery line. */
int use_battery(use)
int use;
{
    if (use != 0) {
        if (g_auto_defense_panel != 0 || g_current_player->inv[g_item_battery] == 0) {
            beep(0xc8, 0x28);
            return;
        }
        if (g_current_player->health >= 100) {
            beep(0xc8, 0x28);
            return;
        }
        beep(0x7d0, 0x28);
        g_current_player->inv[g_item_battery]--;
        player_damage(g_current_player, -10, 1);
        if (g_control_panel_drawn != 0) {
            (*g_fill_rect)(g_panel_win->items[g_wid_x40]->f50 + g_panel_win->x,
                           g_panel_win->y + g_panel_win->items[g_wid_x40]->f4a,
                           g_panel_win->x2 - 3,
                           g_panel_win->y + g_panel_win->items[g_wid_x40]->f4e,
                           g_color_panel);
            set_draw_color(g_color_text);
            draw_text(g_panel_win->items[g_wid_x40]->f50 + g_panel_win->x,
                      g_panel_win->y + g_panel_win->items[g_wid_x40]->f4a,
                      g_fmt_health, g_current_player->health);
        }
        if (g_auto_defense_panel == 0 && cfg_status_bar != 0) {
            pointer_hide();
            (*g_fill_rect)(g_status_max_power_x, g_status_y + 0x0c,
                           g_status_battery_num_x - 1, g_status_y + 0x17,
                           g_color_panel);
            set_draw_color(g_color_text);
            sprintf(g_text_buffer, g_fmt_power, g_current_player->health * 10);
            draw_text(g_status_max_power_x, g_status_y + 0x0c, g_text_buffer);
            status_draw_battery(g_current_player);
            pointer_show();
        }
    }
    if (g_control_panel_drawn != 0) {
        (*g_fill_rect)(g_panel_win->items[g_wid_x4a]->f50 + g_panel_win->x,
                       g_panel_win->y + g_panel_win->items[g_wid_x4a]->f4a,
                       g_panel_win->x2 - 3,
                       g_panel_win->y + g_panel_win->items[g_wid_x4a]->f4e,
                       g_color_panel);
        set_draw_color(g_current_player->inv[g_item_battery] != 0
                       ? g_color_text : g_color_disabled);
        draw_text(g_panel_win->items[g_wid_x4a]->f50 + g_panel_win->x,
                  g_panel_win->y + g_panel_win->items[g_wid_x4a]->f4a,
                  g_fmt_battery, g_current_player->inv[g_item_battery]);
        dialog_update_enabled(g_panel_win);
    }
    pointer_show();
    return;
}
