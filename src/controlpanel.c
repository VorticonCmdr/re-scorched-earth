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

/* --- control_panel_draw (27a8:023e) externs --- */
extern void (*g_draw_hline)();     /* 0xef0c */
extern void draw_bevel();          /* 3dab:0180 */
extern void draw_small_icon();     /* 1f71:00c7 */
extern int  g_5100;                /* 0x5100 */
extern char g_buf1c1c[], g_buf1c1f[], g_buf1c22[], g_buf1c25[];
extern int  g_wid_x40, g_wid_x4a, g_wid_x48;  /* 0xce40/0xce4a/0xce48 */
extern char far *g_lbl_move;       /* 0x2284 */
extern int  g_widoff_a[];          /* 0x1be6 */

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

    (*g_draw_hline)(g_panel_win->x + 4, g_panel_win->x2 - 4,
                    g_panel_win->y + 0x20, g_current_player->f1a);
    (*g_draw_hline)(g_panel_win->x + 4, g_panel_win->x2 - 4,
                    g_panel_win->y + 0x57, g_current_player->f1a);
    (*g_draw_hline)(g_panel_win->x + 4, g_panel_win->x2 - 4,
                    g_panel_win->y + 0x7c, g_current_player->f1a);
    if (g_panel_mode != 0) {
        dy = win->y;
        c = win->x2 - win->x - 8 - text_width(g_current_player->name);
        c >>= 1;
        (*g_fill_rect)(win->x + 4, dy + 5, win->x + c, dy + 0x10,
                       g_current_player->f1a);
        (*g_fill_rect)(win->x2 - c, dy + 5, win->x2 - 4, dy + 0x10,
                       g_current_player->f1a);
        draw_bevel(win->x + 4, dy + 5, win->x + c, dy + 0x10);
        draw_bevel(win->x2 - c, dy + 5, win->x2 - 4, dy + 0x10);
    } else {
        set_text_color(g_color_text);
        draw_text(win->items[g_wid_x40]->f50 + win->x,
                  win->y + win->items[g_wid_x40]->f4a,
                  g_buf1c1c, g_current_player->health);
        if (g_current_player->inv[g_item_battery] == 0)
            set_text_color(g_color_dim);
        draw_text(win->items[g_wid_x4a]->f50 + win->x,
                  win->y + win->items[g_wid_x4a]->f4a,
                  g_buf1c1f, g_current_player->inv[g_item_battery]);
    }
    if (g_5100 != 0) {
        if (win->items[g_wid_pchute_icon]->f2 != 0)
            set_text_color(g_color_text);
        else
            set_text_color(g_color_dim);
        draw_item_icon(win->items[g_wid_pchute_icon]->f48 + win->x - 0xd,
                       win->y + win->items[g_wid_pchute_icon]->f4a + 1,
                       8, g_pchute_icon);
    }
    if (win->items[g_wid_x48]->f2 != 0)
        set_text_color(g_color_text);
    else
        set_text_color(g_color_dim);
    draw_text(win->items[g_wid_x48]->f4c + win->x,
              win->y + win->items[g_wid_x48]->f4a,
              g_buf1c22, fuel_remaining(g_current_player));
    panel_update_guidance_stops();
    if (panel_guidance_enabled)
        set_text_color(g_color_text);
    else
        set_text_color(g_color_dim);
    draw_text(g_panel_win->x + 8, g_panel_win->y + 0x67, g_lbl_move);
    for (i = 1; i <= g_guidance_base; i++) {
        if (g_guidance_stops[g_guidance_base + i] == 0)
            continue;
        sprintf(g_text_buf, g_buf1c25,
                g_current_player->inv[g_item_no_guidance + i]);
        draw_text(g_widoff_a[i] + g_panel_win->x - 0x11,
                  g_panel_win->y + 0x67, g_text_buf);
        draw_small_icon(g_widoff_a[i] + g_panel_win->x - 5,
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

/* --- tank_control_panel (27a8:0930) externs --- */
extern int  g_panel_geom_dirty;    /* 0x1c1a */
extern int  g_shield_count;        /* 0x61e4 */
extern int  g_widoff_a[];          /* 0x1be6 */
extern int  g_widoff_b[];          /* 0x1bfe */
extern char far *g_lbl_move;       /* 0x2284 */
extern int  g_wid_x40;             /* 0xce40 */
extern int  g_wid_x48;             /* 0xce48 */
extern int  g_wid_x4a;             /* 0xce4a */
extern int  g_wid_shield_btn;      /* 0xce3a */
extern char far *g_s2390, *g_s227c, *g_s2038, *g_s2330, *g_s2334,
               *g_s2338, *g_s2220, *g_s2394, *g_s228c;
extern char g_buf1c29[], g_buf1c2c[], g_buf1c33[], g_buf1c35[],
            g_buf1c3c[], g_buf1c3f[], g_buf1c42[];
extern int  text_width();          /* 4589:0b87 */
extern void panel_backdrop();      /* 456b:0005 */
extern struct cp_win far *tk_open();  /* 3f19:00e2 */
extern int  tk_add_label();        /* 3f19:2577 */
extern int  tk_add_button();       /* 3f19:26c2 */
extern int  tk_add_toggle();       /* 3f19:2f39 */
extern int  tk_add_edit();         /* 3f19:30be */
extern int  tk_add_slider();       /* 3f19:3dfa */
extern void tk_set_font();         /* 3f19:36db */
extern void tk_show();             /* 3f19:2c62 */
extern void tk_run();              /* 3f19:045d */
extern void tk_free();             /* 3f19:024c */
extern void control_panel_draw();  /* 27a8:023e (not yet reconstructed) */
extern int  str_to_int();          /* 0:3f49 */
extern void tk_default();          /* 3f19:17d0 (passed by far address) */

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

    g_shield_anim = 1;
    if (g_panel_geom_dirty != 0) {
        int w, j;

        w = text_width(g_lbl_move) - 0x17;
        g_panel_geom_dirty = 0;
        for (j = 1; j <= g_guidance_base; j++)
            g_widoff_a[j] += w;
        for (j = 1; j <= g_shield_count; j++)
            g_widoff_b[j] += w;
    }
    g_control_panel_active = 1;
    panel_backdrop(0xa0, 0x14, 0x3c, 0x14);
    win = tk_open(0x1e, 0x32, 0xb4, 0x8e);
    g_panel_win = win;
    w_a = win; w_a->on_draw = control_panel_draw;
    w_b = win; w_b->f0c = 1;
    w_c = win; w_c->on_change = control_panel_after_action;
    panel_update_guidance_stops();
    if (g_panel_mode != 0) {
        label1 = tk_add_label(win, 0, 5, g_current_player->name, tk_default);
        label2 = tk_add_label(win, 0, 0x13, g_s2390, tk_default);
    } else {
        g_wid_x40 = tk_add_label(win, 6, 5, g_s227c, tk_default);
        win->items[g_wid_x40]->f50 = win->items[g_wid_x40]->f4c + 5;
        g_wid_x4a = tk_add_button(win, 6, 0x13, g_s2038,
                                  panel_battery_enabled, 1, control_panel_action);
        win->items[g_wid_x4a]->f50 += 5;
        win->items[g_wid_x4a]->f4c += text_width(g_buf1c29) + 0xa;
    }
    sprintf(g_text_buf, g_buf1c2c, g_s2330,
            g_current_player->inv[g_item_parachute]);
    g_wid_parachute = tk_add_button(win, 6, 0x22, g_text_buf,
                                    panel_parachute_enabled, 2, control_panel_action);
    win->items[g_wid_parachute]->f50 += 5;
    win->items[g_wid_parachute]->f4c += text_width(g_buf1c33) * 2
                                        + text_width(g_s2220) + 5;
    sprintf(g_text_buf, g_buf1c35, g_s2334,
            g_current_player->inv[g_item_contact_trigger]);
    g_wid_trigger = tk_add_toggle(win, 0x5f, 0x59, g_text_buf,
                                  panel_trigger_enabled, g_current_player->f2a);
    sprintf(g_text_buf, g_buf1c3c, g_current_player->f2c);
    g_wid_pchute_icon = tk_add_edit(win, 0xb5, 0x22, 0, 0,
                                    panel_threshold_enabled, g_text_buf,
                                    key_is_digit, 3);
    win->items[g_wid_pchute_icon]->f0c = 0x76;
    tk_add_label(win, 6, 0x59, g_s2338, panel_guidance_enabled);
    g_wid_guidance = tk_add_slider(win, g_guidance_base + 1, g_widoff_a, 0x72,
                                   panel_guidance_enabled,
                                   g_current_player->f9a - g_item_no_guidance,
                                   g_s2338);
    win->items[g_wid_guidance]->f4a -= 0x11;
    g_wid_shield = tk_add_slider(win, g_shield_count + 1, g_widoff_b, 0x4c,
                                 tk_default, g_current_shield->id, g_buf1c3f);
    win->items[g_wid_shield]->f4a -= 0x11;
    g_wid_shield_btn = tk_add_button(win, 6, 0x30, g_s2394,
                                     panel_shield_can_engage, 4, control_panel_action);
    g_wid_x48 = tk_add_button(win, 6, 0x7f, g_s228c,
                              panel_fuel_enabled, 3, control_panel_action);
    win->items[g_wid_x48]->f50 += 5;
    win->items[g_wid_x48]->f4c += text_width(g_buf1c42) + 0xa;
    tk_set_font(win, 0xa);
    if (g_panel_mode != 0) {
        tk_show(win, label1);
        tk_show(win, label2);
    }
    tk_run(win, 1);
    s = win->items[g_wid_pchute_icon]->f16;
    g_current_player->f2c = str_to_int(s);
    tk_free(win);
    redraw_main();
    g_control_panel_active = 0;
    g_shield_anim = 0;
    return;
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

/* --- control_panel_draw_shields (27a8:0eb7) externs --- */
extern void assert_failed();        /* 2d0b:00da: (file, long line) */
extern char g_cp_assert_file[];     /* 0x1c47: __FILE__ string (ds:off)      */
extern char far *g_shield_names;    /* 0x2284: multi-line shield-name string */
extern char g_fmt_shieldcount[];    /* 0x1c52: near "%d"-style count format  */
extern int  g_shield_widoff[];      /* 0x1bfe: per-shield x-offset table     */
extern int  g_shield_stops[];       /* 0x1c00: shield slider-stop enables    */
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

    if (g_shield_anim)              /* assert() macro: empty true arm */
        ;
    else
        assert_failed(g_cp_assert_file, 360L);
    if (g_current_player->f96 > 0)
        active = g_current_player->fc6;
    else
        active = 0;
    if (active == 0)
        set_text_color(0xa0);
    else
        set_text_color(g_color_text);
    draw_text(g_panel_win->x + 8, g_panel_win->y + 0x3e, g_shield_names);
    for (i = 1; i <= g_shield_kind_count; i++) {
        if (g_current_player->inv[g_shields[i].fe] != 0)
            g_shield_stops[g_shield_kind_count + i] = 1;
        else
            g_shield_stops[g_shield_kind_count + i] = 0;
        if (g_current_player->inv[g_shields[i].fe] <= 0)
            continue;
        if (&g_shields[i] == active)
            set_text_color(0xa0);
        else
            set_text_color(g_color_text);
        sprintf(g_text_buf, g_fmt_shieldcount,
                g_current_player->inv[g_shields[i].fe]);
        draw_text(g_shield_widoff[i] + g_panel_win->x - 0x11,
                  g_panel_win->y + 0x3e, g_text_buf);
        draw_small_icon(g_shield_widoff[i] + g_panel_win->x - 5,
                        g_panel_win->y + 0x3e, g_shields[i].fe,
                        &g_shields[i] == active ? 0xa0 : g_color_text);
    }
    draw_bevel(g_panel_win->x2 - 0x6a, g_panel_win->y + 0x30,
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

/* --- use_battery (27a8:13dd) externs --- */
extern void player_damage();        /* 2a16:0fe8: (player, amount, flag)      */
extern void status_draw_battery();   /* 3713:036b: (player)                    */
extern char g_fmt_health[];         /* 0x1c5b */
extern char g_fmt_power[];          /* 0x1c5e */
extern char g_fmt_battery[];        /* 0x1c62 */
extern int  g_status_power_x1;      /* 0xe9ea */
extern int  g_status_power_x2;      /* 0xe9ec */
extern int  g_status_y;             /* 0x518e */

/* use_battery (27a8:13dd): with use set, spend one battery for 10 health (beep
 * and leave if there is none, in the Auto Defense panel, or at full health) and
 * redraw the health line and the status bar; always redraw the battery line. */
int use_battery(use)
int use;
{
    if (use != 0) {
        if (g_panel_mode != 0 || g_current_player->inv[g_item_battery] == 0) {
            play_tone(0xc8, 0x28);
            return;
        }
        if (g_current_player->health >= 100) {
            play_tone(0xc8, 0x28);
            return;
        }
        play_tone(0x7d0, 0x28);
        g_current_player->inv[g_item_battery]--;
        player_damage(g_current_player, -10, 1);
        if (g_shield_anim != 0) {
            (*g_fill_rect)(g_panel_win->items[g_wid_x40]->f50 + g_panel_win->x,
                           g_panel_win->y + g_panel_win->items[g_wid_x40]->f4a,
                           g_panel_win->x2 - 3,
                           g_panel_win->y + g_panel_win->items[g_wid_x40]->f4e,
                           g_color_panel);
            set_text_color(g_color_text);
            draw_text(g_panel_win->items[g_wid_x40]->f50 + g_panel_win->x,
                      g_panel_win->y + g_panel_win->items[g_wid_x40]->f4a,
                      g_fmt_health, g_current_player->health);
        }
        if (g_panel_mode == 0 && cfg_status_bar != 0) {
            status_bar_save();
            (*g_fill_rect)(g_status_power_x1, g_status_y + 0x0c,
                           g_status_power_x2 - 1, g_status_y + 0x17,
                           g_color_panel);
            set_text_color(g_color_text);
            sprintf(g_text_buf, g_fmt_power, g_current_player->health * 10);
            draw_text(g_status_power_x1, g_status_y + 0x0c, g_text_buf);
            status_draw_battery(g_current_player);
            status_bar_restore();
        }
    }
    if (g_shield_anim != 0) {
        (*g_fill_rect)(g_panel_win->items[g_wid_x4a]->f50 + g_panel_win->x,
                       g_panel_win->y + g_panel_win->items[g_wid_x4a]->f4a,
                       g_panel_win->x2 - 3,
                       g_panel_win->y + g_panel_win->items[g_wid_x4a]->f4e,
                       g_color_panel);
        set_text_color(g_current_player->inv[g_item_battery] != 0
                       ? g_color_text : g_color_dim);
        draw_text(g_panel_win->items[g_wid_x4a]->f50 + g_panel_win->x,
                  g_panel_win->y + g_panel_win->items[g_wid_x4a]->f4a,
                  g_fmt_battery, g_current_player->inv[g_item_battery]);
        tk_refresh(g_panel_win);
    }
    status_bar_restore();
    return;
}
