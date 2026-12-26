//! The Tank Control Panel and the Auto Defense panel (`controlpanel.c`, segment 27a8).

use crate::dialog::{
    DialogId, Enabled, Outcome, dialog_add_action_label, dialog_add_checkbox, dialog_add_label, dialog_add_slider,
    dialog_add_text_field, dialog_center_widget, dialog_create, dialog_destroy, dialog_fit_size, dialog_ok,
    dialog_restore_background, dialog_run, dialog_update_enabled, slider_animate_knob,
};
use crate::draw3d::draw_sunken_frame;
use crate::drawicon::{draw_item_icon, draw_small_icon};
use crate::drawtank::draw_all_tanks;
use crate::exe::addresses::controlpanel as at;
use crate::exe::addresses::messages;
use crate::exe::addresses::shield::G_SHIELD_KIND_COUNT;
use crate::exe::{At, Exe, FarPtr, Text};
use crate::firewall::assert_failed;
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::platform::num::low_word;
use crate::platform::printf::format;
use crate::player::{player_damage, player_fuel, player_set_guidance, player_shield_percent, tank_can_move};
use crate::pointer::{pointer_hide, pointer_show};
use crate::shield::{Rect, shield_activate};
use crate::speaker::beep;
use crate::state::Game;
use crate::statshld::{status_draw_battery, status_draw_parachute, status_draw_shield, status_draw_trigger, status_y};
use crate::table::Table;
use crate::tankpanel::tank_move_panel;
use crate::vgacolor::set_vga_color;

pub struct State {
    /// Stops of the sliders: x of each, then 1 for each that the player owns
    pub guidance_widoff: Table<i16>,
    pub shield_widoff: Table<i16>,
    pub control_panel_active: bool,
    pub control_panel_drawn: bool,
    pub panel_geom_dirty: bool,
    pub wid_shield_btn: i16,
    pub wid_guidance: i16,
    pub wid_shield: i16,
    pub wid_x40: i16,
    pub wid_trigger: i16,
    pub wid_pchute_icon: i16,
    pub wid_parachute: i16,
    pub wid_x48: i16,
    pub wid_x4a: i16,
    pub panel_win: Option<DialogId>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            guidance_widoff: Table::from(exe.all(&at::G_GUIDANCE_WIDOFF)),
            shield_widoff: Table::from(exe.all(&at::G_SHIELD_WIDOFF)),
            control_panel_active: exe.get(&at::G_CONTROL_PANEL_ACTIVE) != 0,
            control_panel_drawn: exe.get(&at::G_CONTROL_PANEL_DRAWN) != 0,
            panel_geom_dirty: exe.get(&at::G_PANEL_GEOM_DIRTY) != 0,
            wid_shield_btn: 0,
            wid_guidance: 0,
            wid_shield: 0,
            wid_x40: 0,
            wid_trigger: 0,
            wid_pchute_icon: 0,
            wid_parachute: 0,
            wid_x48: 0,
            wid_x4a: 0,
            panel_win: None,
        }
    }
}

/// `panel_guidance_enabled` (27a8:000d): the player owns a guidance item; never in the Auto Defense panel.
fn panel_guidance_enabled(g: &mut Game) -> bool {
    let count = guidance_count(g);
    !g.game.auto_defense_panel && (count + 2..(count + 1) * 2).any(|i| g.controlpanel.guidance_widoff[i] != 0)
}

/// `panel_shield_can_engage` (27a8:004f)
fn panel_shield_can_engage(g: &mut Game) -> bool {
    let p = &g[g.game.current_player];
    let current = g.game.current_shield;
    if g.shield.shield_types[current].item < 0 {
        p.shield_energy != 0
    } else {
        p.shield != current || p.shield_energy != g.shield.shield_types[current].energy
    }
}

/// How many of an item the current player has
fn owned(g: &Game, item: i16) -> i16 {
    g[g.game.current_player].inventory[item]
}

/// `panel_battery_enabled` (27a8:00bc): owns a battery, outside Auto Defense.
fn panel_battery_enabled(g: &mut Game) -> bool {
    !g.game.auto_defense_panel && owned(g, g.game.item_battery) > 0
}

/// `panel_fuel_enabled` (27a8:00f2): has a tank that can move, and fuel.
fn panel_fuel_enabled(g: &mut Game) -> bool {
    let p = g.game.current_player;
    !g.game.auto_defense_panel && tank_can_move(g, p) && player_fuel(g, p) > 0
}

/// `panel_parachute_enabled` (27a8:013a)
fn panel_parachute_enabled(g: &mut Game) -> bool {
    owned(g, g.game.item_parachute) > 0
}

/// `panel_trigger_enabled` (27a8:0169): owns a contact trigger, outside Auto Defense.
fn panel_trigger_enabled(g: &mut Game) -> bool {
    !g.game.auto_defense_panel && owned(g, g.game.item_contact_trigger) > 0
}

/// `key_is_digit` (27a8:019f)
fn key_is_digit(_: &mut Game, c: i16) -> bool {
    (0x30..=0x39).contains(&c)
}

/// `panel_threshold_enabled` (27a8:01c5)
fn panel_threshold_enabled(g: &mut Game) -> bool {
    g[g.game.current_player].parachute_ready
}

/// C: `g_guidance_count`, which nothing changes
fn guidance_count(g: &Game) -> i16 {
    g.exe.get(&at::G_GUIDANCE_COUNT)
}

/// C: `g_shield_kind_count`, which nothing changes
fn shield_count(g: &Game) -> i16 {
    g.exe.get(&G_SHIELD_KIND_COUNT)
}

/// `panel_update_guidance_stops` (27a8:01e9): the slider stops only at guidance items that the player owns.
fn panel_update_guidance_stops(g: &mut Game) {
    let count = guidance_count(g);
    for i in 1..=count {
        g.controlpanel.guidance_widoff[count + i + 1] = (owned(g, i + g.game.item_no_guidance) != 0).into();
    }
}

/// The open panel
fn panel(g: &Game) -> DialogId {
    g.controlpanel.panel_win.expect("the control panel is open")
}

/// Text or disabled
fn color_if(g: &Game, on: bool) -> i16 {
    if on { g.gfxvars.color_text } else { g.gfxvars.color_disabled }
}

/// A number behind the text of a widget
fn draw_value(g: &mut Game, widget: i16, fmt: &At<Text>, value: i16) {
    let w = panel(g);
    let (x, y) = (g.widget(w, widget).text_x + g[w].x1, g[w].y1 + g.widget(w, widget).y1);
    let text = format(g.exe.text(fmt), &[value.into()]);
    draw_text(g, x, y, &text);
}

/// Clears the place behind the text of a widget, up to `margin` pixels from the edge.
fn clear_value(g: &mut Game, widget: i16, margin: i16) {
    let w = panel(g);
    let (d, v) = (&g[w], g.widget(w, widget));
    g.fill_rect(v.text_x + d.x1, d.y1 + v.y1, d.x2 - margin, d.y1 + v.y2, g.gfxvars.color_panel);
}

/// The parachute next to the threshold
fn draw_parachute_icon(g: &mut Game, on: bool) {
    let w = panel(g);
    let v = g.widget(w, g.controlpanel.wid_pchute_icon);
    let (x, y) = (v.x1 + g[w].x1 - 0xd, g[w].y1 + v.y1 + 1);
    set_draw_color(g, color_if(g, on));
    draw_small_icon(g, x, y, 8, g.gfxvars.draw_color);
}

/// An item under a slider: count and icon
fn draw_stop(g: &mut Game, x: i16, y: i16, item: i16, color: i16) {
    let text = format(g.exe.text(&at::LIT_03), &[owned(g, item).into()]);
    draw_text(g, x - 0x11, y, &text);
    g.game.text_buffer = text;
    draw_item_icon(g, x - 5, y, item, color);
}

/// `control_panel_draw` (27a8:023e): the panel's on_draw callback
fn control_panel_draw(g: &mut Game, w: DialogId) {
    let p = g.game.current_player;
    let (x1, y1, x2, color) = (g[w].x1, g[w].y1, g[w].x2, g[p].color);
    for y in [0x20, 0x57, 0x7c] {
        g.hline(x1 + 4, x2 - 4, y1 + y, color);
    }
    if g.game.auto_defense_panel {
        let side = (x2 - x1 - 8 - text_width(g, &g[p].name)) >> 1;
        let bars = [(x1 + 4, x1 + side), (x2 - side, x2 - 4)];
        for (left, right) in bars {
            g.fill_rect(left, y1 + 5, right, y1 + 0x10, color);
        }
        for (left, right) in bars {
            draw_sunken_frame(g, left, y1 + 5, right, y1 + 0x10);
        }
    } else {
        set_draw_color(g, g.gfxvars.color_text);
        draw_value(g, g.controlpanel.wid_x40, &at::LIT_00, low_word(g[p].health.into()));
        let batteries = owned(g, g.game.item_battery);
        if batteries == 0 {
            set_draw_color(g, g.gfxvars.color_disabled);
        }
        draw_value(g, g.controlpanel.wid_x4a, &at::LIT_01, batteries);
    }
    draw_parachute_icon(g, g.widget(w, g.controlpanel.wid_pchute_icon).enabled);
    let fuel = g.widget(w, g.controlpanel.wid_x48);
    let (x, y, on) = (fuel.x2 + x1, y1 + fuel.y1, fuel.enabled);
    set_draw_color(g, color_if(g, on));
    let text = format(g.exe.text(&at::LIT_02), &[player_fuel(g, p).into()]);
    draw_text(g, x, y, &text);
    panel_update_guidance_stops(g);
    // the slider of the original uses this very table
    let stops = g.controlpanel.guidance_widoff.clone();
    g.widget_mut(w, g.controlpanel.wid_guidance).positions.clone_from(&stops);
    // Original fault: this should depend on panel_guidance_enabled(), but C tests its address.
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, x1 + 8, y1 + 0x67, g.exe.pointed(&messages::G_MSG_NONE));
    let count = guidance_count(g);
    for i in 1..=count {
        if stops[count + i + 1] != 0 {
            draw_stop(g, stops[i] + x1, y1 + 0x67, g.game.item_no_guidance + i, g.gfxvars.color_text);
        }
    }
    toggle_parachute(g, false);
    control_panel_draw_shields(g);
}

/// `control_panel_after_action` (27a8:067f): what a widget changed goes to the player.
fn control_panel_after_action(g: &mut Game, w: DialogId) -> Outcome {
    let p = g.game.current_player;
    let c = &g.controlpanel;
    let value = |i| g.widget(w, i).value;
    let (trigger, guidance, shield) = (value(c.wid_trigger), value(c.wid_guidance), value(c.wid_shield));
    if trigger != g[p].trigger_on.into() {
        toggle_contact_trigger(g);
    }
    let guidance = guidance + g.game.item_no_guidance;
    if guidance != g[p].guidance {
        player_set_guidance(g, p, guidance);
    }
    if shield != g.game.current_shield {
        g.game.current_shield = shield;
        if !g.game.auto_defense_panel && g.game.cfg_status_bar {
            status_draw_shield(g, p);
        }
        dialog_update_enabled(g, w);
    }
    Outcome::Stay
}

/// `control_panel_action` (27a8:076e): the action depends on the value of the widget.
fn control_panel_action(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    let value = g.widget(w, i).value;
    match value {
        1 => use_battery(g),
        2 => {
            beep(g, 100, 20);
            toggle_parachute(g, true);
        }
        3 => {
            dialog_restore_background(g, w);
            draw_all_tanks(g);
            g.controlpanel.control_panel_active = false;
            g.controlpanel.control_panel_drawn = false;
            tank_move_panel(g);
            return Outcome::CloseAsIs;
        }
        4 if panel_shield_can_engage(g) => engage_shield(g, w),
        _ => {}
    }
    Outcome::Stay
}

fn engage_shield(g: &mut Game, w: DialogId) {
    let p = g.game.current_player;
    let current = g.game.current_shield;
    let (x1, y1, x2, y2) = (g[w].x1, g[w].y1, g[w].x2, g[w].y2);
    shield_activate(g, p, current, Some(Rect { x1, y1, x2, y2 }));
    g.fill_rect(x1 + 5, y1 + 0x3e, x2 - 5, y1 + 0x48, g.gfxvars.color_panel);
    control_panel_draw_shields(g);
    let item = g.shield.shield_types[current].item;
    if item >= 0 && owned(g, item) <= 0 {
        let id = g.controlpanel.wid_shield;
        let slider = g.widget(w, id);
        // Original fault: + 1 is the next place on the slider, not the one where the knob is.
        let (from, to, y) = (slider.positions[current + 1], slider.positions[0], y1 + slider.y2 - 7);
        slider_animate_knob(g, from + x1, to + x1, y);
        g.widget_mut(w, id).value = 0;
        g.game.current_shield = 0;
    }
    dialog_update_enabled(g, w);
}

/// `tank_control_panel` (27a8:0930): the Tank Control Panel, or the Auto Defense panel
pub fn tank_control_panel(g: &mut Game) {
    let exe = g.exe;
    let message = |m: &At<FarPtr>| exe.pointed(m);
    let p = g.game.current_player;
    g.controlpanel.control_panel_drawn = true;
    if std::mem::take(&mut g.controlpanel.panel_geom_dirty) {
        let extra = text_width(g, message(&messages::G_MSG_NONE)) - 0x17;
        let (guidances, shields) = (guidance_count(g), shield_count(g));
        (1..=guidances).for_each(|i| g.controlpanel.guidance_widoff[i] += extra);
        (1..=shields).for_each(|i| g.controlpanel.shield_widoff[i] += extra);
    }
    g.controlpanel.control_panel_active = true;
    set_vga_color(g, 0xa0, 0x14, 0x3c, 0x14);
    let w = dialog_create(g, 0x1e, 0x32, 0xb4, 0x8e);
    g.controlpanel.panel_win = Some(w);
    g[w].on_draw = Some(control_panel_draw);
    g[w].f0c = true;
    g[w].after_action = Some(control_panel_after_action);
    panel_update_guidance_stops(g);
    let ok: Option<Enabled> = Some(dialog_ok);
    let mut centered = Vec::new();
    if g.game.auto_defense_panel {
        let name = g[p].name.clone();
        centered.push(dialog_add_label(g, w, 0, 5, &name, ok));
        centered.push(dialog_add_label(g, w, 0, 0x13, message(&messages::G_MSG_AUTO_DEFENSE_SYSTEM), ok));
    } else {
        let power = dialog_add_label(g, w, 6, 5, message(&messages::G_MSG_REMAINING_POWER), ok);
        g.controlpanel.wid_x40 = power;
        let v = g.widget_mut(w, power);
        v.text_x = v.x2 + 5;
        let room = text_width(g, exe.text(&at::LIT_04)) + 10;
        let label = message(&messages::G_MSG_BATTERIES);
        g.controlpanel.wid_x4a = add_action(g, w, 0x13, label, panel_battery_enabled, 1, 5, room);
    }
    let count = owned(g, g.game.item_parachute);
    let label = format(exe.text(&at::LIT_05), &[message(&messages::G_MSG_PARACHUTES_BUTTON).into(), count.into()]);
    let room = text_width(g, exe.text(&at::LIT_06)) * 2 + text_width(g, message(&messages::G_MSG_PASSIVE)) + 5;
    g.controlpanel.wid_parachute = add_action(g, w, 0x22, &label, panel_parachute_enabled, 2, 5, room);
    let count = owned(g, g.game.item_contact_trigger);
    let label = format(exe.text(&at::LIT_07), &[message(&messages::G_MSG_TRIGGERS_BUTTON).into(), count.into()]);
    let on = g[p].trigger_on.into();
    g.controlpanel.wid_trigger = dialog_add_checkbox(g, w, 0x5f, 0x59, &label, Some(panel_trigger_enabled), on);
    let threshold = format(exe.text(&at::LIT_08), &[g[p].parachute_threshold.into()]);
    let field: Option<Enabled> = Some(panel_threshold_enabled);
    let field = dialog_add_text_field(g, w, 0xb5, 0x22, &[], field, &threshold, Some(key_is_digit), 3);
    g.game.text_buffer = threshold;
    g.controlpanel.wid_pchute_icon = field;
    g.widget_mut(w, field).hotkey = 0x76;
    let label = message(&messages::G_MSG_GUIDANCE_BUTTON);
    dialog_add_label(g, w, 6, 0x59, label, Some(panel_guidance_enabled));
    let value = g[p].guidance - g.game.item_no_guidance;
    let stops = g.controlpanel.guidance_widoff.clone();
    let enabled: Option<Enabled> = Some(panel_guidance_enabled);
    let slider = dialog_add_slider(g, w, guidance_count(g) + 1, &stops, 0x72, enabled, value, label);
    g.controlpanel.wid_guidance = slider;
    g.widget_mut(w, slider).y1 -= 0x11;
    let stops = g.controlpanel.shield_widoff.clone();
    let current = g.game.current_shield;
    let slider = dialog_add_slider(g, w, shield_count(g) + 1, &stops, 0x4c, ok, current, exe.text(&at::LIT_09));
    g.controlpanel.wid_shield = slider;
    g.widget_mut(w, slider).y1 -= 0x11;
    let label = message(&messages::G_MSG_ENERGY_LEFT);
    g.controlpanel.wid_shield_btn = add_action(g, w, 0x30, label, panel_shield_can_engage, 4, 0, 0);
    let room = text_width(g, exe.text(&at::LIT_10)) + 10;
    let label = message(&messages::G_MSG_FUEL_REMAINING);
    g.controlpanel.wid_x48 = add_action(g, w, 0x7f, label, panel_fuel_enabled, 3, 5, room);
    dialog_fit_size(g, w, 10);
    for label in centered {
        dialog_center_widget(g, w, label);
    }
    dialog_run(g, w, true);
    let text = &g.widget(w, field).text;
    // atol; the field takes only digits
    let digits = text.iter().take_while(|c| c.is_ascii_digit());
    let threshold = digits.fold(0, |n: i64, d| n * 10 + i64::from(d - b'0'));
    g[p].parachute_threshold = low_word(threshold);
    dialog_destroy(g, w);
    draw_all_tanks(g);
    g.controlpanel.control_panel_active = false;
    g.controlpanel.control_panel_drawn = false;
}

/// A label that does something, with `room` for a value behind it, which starts `gap` pixels after the text.
fn add_action(
    g: &mut Game,
    w: DialogId,
    y: i16,
    text: &[u8],
    enabled: Enabled,
    value: i16,
    gap: i16,
    room: i16,
) -> i16 {
    let i = dialog_add_action_label(g, w, 6, y, text, Some(enabled), value, control_panel_action);
    let v = g.widget_mut(w, i);
    v.text_x += gap;
    v.x2 += room;
    i
}

/// `toggle_contact_trigger` (27a8:0e45)
pub fn toggle_contact_trigger(g: &mut Game) {
    let p = g.game.current_player;
    if owned(g, g.game.item_contact_trigger) <= 0 {
        beep(g, 200, 40);
        return;
    }
    beep(g, 20, 5);
    g[p].trigger_on = !g[p].trigger_on;
    if !g.game.auto_defense_panel && g.game.cfg_status_bar {
        pointer_hide(g);
        status_draw_trigger(g, p);
        pointer_show(g);
    }
}

/// `control_panel_draw_shields` (27a8:0eb7): count and icon of each shield, and the strength of the active one
fn control_panel_draw_shields(g: &mut Game) {
    if !g.controlpanel.control_panel_drawn {
        assert_failed(g, &at::LIT_11, 360);
    }
    let w = panel(g);
    let p = g.game.current_player;
    let (x1, y1, x2) = (g[w].x1, g[w].y1, g[w].x2);
    let active = (g[p].shield_energy > 0).then_some(g[p].shield);
    set_draw_color(g, if active.is_none() { 0xa0 } else { g.gfxvars.color_text });
    draw_text(g, x1 + 8, y1 + 0x3e, g.exe.pointed(&messages::G_MSG_NONE));
    let count = shield_count(g);
    for i in 1..=count {
        let item = g.shield.shield_types[i].item;
        g.controlpanel.shield_widoff[count + i + 1] = (owned(g, item) != 0).into();
        if owned(g, item) > 0 {
            let color = if active == Some(i) { 0xa0 } else { g.gfxvars.color_text };
            set_draw_color(g, color);
            draw_stop(g, g.controlpanel.shield_widoff[i] + x1, y1 + 0x3e, item, color);
        }
    }
    // the slider of the original uses this very table
    let stops = g.controlpanel.shield_widoff.clone();
    g.widget_mut(w, g.controlpanel.wid_shield).positions = stops;
    draw_sunken_frame(g, x2 - 0x6a, y1 + 0x30, x2 - 5, y1 + 0x3b);
    if active.is_some() {
        let percent = player_shield_percent(g, p);
        draw_strength(g, w, percent);
    }
}

fn draw_strength(g: &mut Game, w: DialogId, percent: i16) {
    let (y1, x2) = (g[w].y1, g[w].x2);
    let length = if percent == 0 { 1 } else { percent };
    let color = g[g.game.current_player].color;
    g.fill_rect(x2 - 0x69, y1 + 0x31, x2 - 0x6a + length, y1 + 0x3a, color);
}

/// `control_panel_draw_shield_bar` (27a8:1131): the strength of the shield while it charges; only in an open panel
pub fn control_panel_draw_shield_bar(g: &mut Game, percent: i16) {
    if !g.controlpanel.control_panel_drawn {
        return;
    }
    let w = panel(g);
    if percent == 0 {
        let (y1, x2) = (g[w].y1, g[w].x2);
        g.fill_rect(x2 - 0x69, y1 + 0x31, x2 - 5, y1 + 0x3a, g.gfxvars.color_panel);
    } else {
        draw_strength(g, w, percent);
    }
}

/// `toggle_parachute` (27a8:11d5): deployed or passive. Without `toggle` it is only drawn.
pub fn toggle_parachute(g: &mut Game, toggle: bool) {
    let p = g.game.current_player;
    let none = owned(g, g.game.item_parachute) == 0;
    if toggle {
        if none {
            return;
        }
        g[p].parachute_ready = !g[p].parachute_ready;
    }
    if none {
        g[p].parachute_ready = false;
    }
    if g.controlpanel.control_panel_drawn {
        let w = panel(g);
        let id = g.controlpanel.wid_parachute;
        if toggle {
            clear_value(g, id, 0x2d);
        }
        set_draw_color(g, color_if(g, !none));
        let ready = g[p].parachute_ready;
        let state = g.exe.pointed(if ready { &messages::G_MSG_DEPLOYED } else { &messages::G_MSG_PASSIVE });
        let text = format(g.exe.text(&at::LIT_13), &[state.into()]);
        draw_text(g, g.widget(w, id).text_x + g[w].x1, g[w].y1 + g.widget(w, id).y1, &text);
        g.game.text_buffer = text;
        draw_parachute_icon(g, ready);
        dialog_update_enabled(g, w);
    }
    if !g.game.auto_defense_panel && g.game.cfg_status_bar {
        status_draw_parachute(g, p);
    }
}

/// `use_battery` (27a8:13dd): one battery for 10 health. Original fault: the pointer is shown once more than it was
/// hidden; the next `pointer_reset_show` repairs that.
pub fn use_battery(g: &mut Game) {
    let p = g.game.current_player;
    let battery = g.game.item_battery;
    if g.game.auto_defense_panel || owned(g, battery) == 0 || g[p].health >= 100 {
        beep(g, 200, 40);
        return;
    }
    beep(g, 2000, 40);
    g[p].inventory[battery] -= 1;
    player_damage(g, p, -10, true);
    let drawn = g.controlpanel.control_panel_drawn;
    let text = g.gfxvars.color_text;
    if drawn {
        let id = g.controlpanel.wid_x40;
        clear_value(g, id, 3);
        set_draw_color(g, text);
        draw_value(g, id, &at::LIT_14, low_word(g[p].health.into()));
    }
    if g.game.cfg_status_bar {
        pointer_hide(g);
        let (y, x) = (status_y(g) + 12, g.play.status2_x[1]);
        g.fill_rect(x, y, g.play.status2_x[2] - 1, y + 11, g.gfxvars.color_panel);
        set_draw_color(g, text);
        let power = format(g.exe.text(&at::LIT_15), &[(g[p].health * 10).into()]);
        draw_text(g, x, y, &power);
        g.game.text_buffer = power;
        status_draw_battery(g, p);
        pointer_show(g);
    }
    if drawn {
        let id = g.controlpanel.wid_x4a;
        let left = owned(g, battery);
        clear_value(g, id, 3);
        set_draw_color(g, color_if(g, left != 0));
        draw_value(g, id, &at::LIT_16, left);
        dialog_update_enabled(g, panel(g));
    }
    pointer_show(g);
}
