//! `mainmenu.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::Action;
use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::mainmenu as at;
use crate::state::Game;

/// Draws icon `n`: x, y, n, colour, and one more value that the caller knows.
pub type IconDraw = fn(&mut Game, i16, i16, i16, i16, i16);

pub struct State {
    pub quiet_sky: bool,
    pub cfg_graphics_mode_saved: i16,
    pub settings_unsaved: bool,
    pub menu_ecd4: i16,
    pub menu_ecd6: i16,
    pub cfg_attack_comments: Vec<u8>,
    pub cfg_die_comments: Vec<u8>,
    pub small_menu: i16,
    pub icon_draw: Option<IconDraw>,
    pub icon_count: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            quiet_sky: exe.get(&at::G_QUIET_SKY) != 0,
            cfg_graphics_mode_saved: exe.get(&at::CFG_GRAPHICS_MODE_SAVED),
            settings_unsaved: exe.get(&at::G_SETTINGS_UNSAVED) != 0,
            menu_ecd4: 0,
            menu_ecd6: 0,
            cfg_attack_comments: Vec::new(),
            cfg_die_comments: Vec::new(),
            small_menu: 0,
            icon_draw: None,
            icon_count: 0,
        }
    }
}

/// `pointer_option_enabled` (44ed:0000)
pub fn pointer_option_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `mouse_present` (44ed:0027)
pub fn mouse_present(g: &mut Game) -> bool {
    todo!()
}

/// `joystick_present` (44ed:003c)
pub fn joystick_present(g: &mut Game) {
    todo!()
}

/// `get_unused_flag_50f4` (44ed:0051)
pub fn get_unused_flag_50f4(g: &mut Game) {
    todo!()
}

/// `is_filename_char` (44ed:0066)
pub fn is_filename_char(g: &mut Game, key: i16) -> bool {
    todo!()
}

/// `main_menu_changed` (44ed:0090)
pub fn main_menu_changed(g: &mut Game, w: DialogId) -> Outcome {
    todo!()
}

/// `menu_start_clicked` (44ed:014c)
pub fn menu_start_clicked(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `menu_save_clicked` (44ed:0161)
pub fn menu_save_clicked(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `sky_option_enabled` (44ed:018e)
pub fn sky_option_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `run_settings_submenu` (44ed:01af)
pub fn run_settings_submenu(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `settings_unsaved` (44ed:16ec)
pub fn settings_unsaved(g: &mut Game) -> bool {
    todo!()
}

/// `icon_grid_draw` (44ed:1701)
pub fn icon_grid_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `icon_grid_dialog` (44ed:1789): not used. The sizes are never set.
pub fn icon_grid_dialog(
    g: &mut Game,
    unused: i16,
    count: i16,
    columns: i16,
    draw: IconDraw,
    on_press: Action,
) -> DialogId {
    todo!()
}

/// `run_main_menu` (44ed:1870)
pub fn run_main_menu(g: &mut Game) {
    todo!()
}
