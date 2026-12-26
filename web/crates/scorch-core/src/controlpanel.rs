//! `controlpanel.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::controlpanel as at;
use crate::state::Game;
use crate::table::Table;

pub struct State {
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

/// `panel_guidance_enabled` (27a8:000d): widget callback -- 1 if the player owns any guidance item; always 0 in the
/// Auto Defense panel.
pub fn panel_guidance_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `panel_shield_can_engage` (27a8:004f): 1 when the shield widget should be active for the current player.
pub fn panel_shield_can_engage(g: &mut Game) -> bool {
    todo!()
}

/// `panel_battery_enabled` (27a8:00bc): owns a battery, outside Auto Defense.
pub fn panel_battery_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `panel_fuel_enabled` (27a8:00f2): has a fuel tank with fuel left.
pub fn panel_fuel_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `panel_parachute_enabled` (27a8:013a): owns a parachute.
pub fn panel_parachute_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `panel_trigger_enabled` (27a8:0169): owns a contact trigger, outside Auto Defense.
pub fn panel_trigger_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `key_is_digit` (27a8:019f): 1 for '0'..'9'.
pub fn key_is_digit(g: &mut Game, c: i16) -> bool {
    todo!()
}

/// `panel_threshold_enabled` (27a8:01c5): the threshold widget is active.
pub fn panel_threshold_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `panel_update_guidance_stops` (27a8:01e9): set each slider-stop flag from whether the player owns the matching
/// guidance item.
pub fn panel_update_guidance_stops(g: &mut Game) {
    todo!()
}

/// `control_panel_draw` (27a8:023e): the panel's on_draw callback -- three separator lines, then either the centred
/// player name (defense mode) or the health / batteries / fuel / guidance rows (normal mode), the guidance-item
/// icons and counts, and finally the parachute and shield sub-panels.
pub fn control_panel_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `control_panel_after_action` (27a8:067f): after the panel closes, copy any widget whose value changed back onto
/// the player -- the contact trigger (via toggle_contact_trigger), the guidance group, and the active shield --
/// then refresh. Three independent change checks; the shield block also holds the final dialog_update_enabled, so
/// an unchanged shield skips it.
pub fn control_panel_after_action(g: &mut Game, dlg: DialogId) -> bool {
    todo!()
}

/// `control_panel_action` (27a8:076e): a widget's action callback. Dispatch on the triggering widget's value: 1 =
/// use a battery, 2 = toggle the parachute, 3 = move the tank (closes the panel, returns 2), 4 = engage the
/// selected shield.
pub fn control_panel_action(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `tank_control_panel` (27a8:0930): build and run the main tank control-panel dialog (power/angle widgets,
/// battery/fuel/parachute/trigger buttons, the guidance and shield sliders, the shield-engage threshold edit), then
/// apply the threshold edit value and redraw. Plain C (pattern 15).
pub fn tank_control_panel(g: &mut Game) {
    todo!()
}

/// `toggle_contact_trigger` (27a8:0e45): flip the contact-trigger armed flag. If the player owns no contact
/// trigger, just beep low and return; otherwise beep high, toggle player->f2a, and (only in the normal panel with
/// the status bar on) refresh the status-bar trigger indicator.
pub fn toggle_contact_trigger(g: &mut Game) {
    todo!()
}

/// `control_panel_draw_shields` (27a8:0eb7): draw the shield-name list, then for each owned shield kind its count
/// and icon (the active one highlighted), and finally a strength bar for the active shield. Asserts the panel
/// exists first.
pub fn control_panel_draw_shields(g: &mut Game) {
    todo!()
}

/// `control_panel_draw_shield_bar` (27a8:1131): draw (or clear) the shield-strength bar during the charging
/// animation. h==0 clears it (panel colour, full box); otherwise draws it h tall from the bottom (clamped off the
/// very-bottom row). Does nothing while the panel is closed (g_control_panel_drawn == 0).
pub fn control_panel_draw_shield_bar(g: &mut Game, h: i16) {
    todo!()
}

/// `toggle_parachute` (27a8:11d5): arm/disarm the parachute. With toggle set, flip player->f28 (only if a parachute
/// is owned); normalise f28 to 0 when none is owned. While the panel is open redraw the parachute widget -- its box
/// (only when toggling), its "deployed/passive" label in the owned/not colour, and its icon -- then refresh. Always
/// update the status bar in the normal panel.
pub fn toggle_parachute(g: &mut Game, toggle: i16) {
    todo!()
}

/// `use_battery` (27a8:13dd): with use set, spend one battery for 10 health (beep and leave if there is none, in
/// the Auto Defense panel, or at full health) and redraw the health line and the status bar; always redraw the
/// battery line.
pub fn use_battery(g: &mut Game, engage: i16) {
    todo!()
}
