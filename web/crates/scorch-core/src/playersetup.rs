//! `playersetup.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::playersetup as at;
use crate::platform::x87::X87;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub setup_last_tank_type: i16,
    pub setup_last_page: i16,
    pub setup_last_computer_type: i16,
    pub setup_done_enabled: bool,
    pub setup_idle_count: i16,
    pub setup_first_page: i16,
    pub setup_is_edit: bool,
    pub setup_done: i16,
    pub setup_height: i16,
    pub setup_type: i16,
    pub setup_keys: Table<i16>,
    pub setup_tank: i16,
    pub setup_page_slider: i16,
    pub setup_name: i16,
    pub setup_dialogs: [Option<DialogId>; 3],
    pub setup_page: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            setup_last_tank_type: exe.get(&at::G_SETUP_LAST_TANK_TYPE),
            setup_last_page: exe.get(&at::G_SETUP_LAST_PAGE),
            setup_last_computer_type: exe.get(&at::G_SETUP_LAST_COMPUTER_TYPE),
            setup_done_enabled: exe.get(&at::G_SETUP_DONE_ENABLED) != 0,
            setup_idle_count: exe.get(&at::G_SETUP_IDLE_COUNT),
            setup_first_page: exe.get(&at::G_SETUP_FIRST_PAGE),
            setup_is_edit: exe.get(&at::G_SETUP_IS_EDIT) != 0,
            setup_done: 0,
            setup_height: 0,
            setup_type: 0,
            setup_keys: Table::new(6),
            setup_tank: 0,
            setup_page_slider: 0,
            setup_name: 0,
            setup_dialogs: [None; 3],
            setup_page: 0,
        }
    }
}

/// `key_has_glyph` (3014:000e)
pub fn key_has_glyph(g: &mut Game, key: i16) -> bool {
    todo!()
}

/// `set_setup_background_palette` (3014:0029)
pub fn set_setup_background_palette(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `setup_players` (3014:00d2)
pub fn setup_players(g: &mut Game) {
    todo!()
}

/// `player_setup_done_enabled` (3014:02fe)
pub fn player_setup_done_enabled(g: &mut Game) -> bool {
    todo!()
}

/// `player_setup_draw` (3014:0330)
pub fn player_setup_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `player_setup_idle` (3014:0860)
pub fn player_setup_idle(g: &mut Game) -> bool {
    todo!()
}

/// `player_setup_keys_complete` (3014:0899)
pub fn player_setup_keys_complete(g: &mut Game) -> bool {
    todo!()
}

/// `is_unregistered` (3014:08d8): humans cannot take the last tank type then
pub fn is_unregistered(g: &mut Game) -> bool {
    todo!()
}

/// `player_setup_after_action` (3014:08f8)
pub fn player_setup_after_action(g: &mut Game, w: DialogId) -> Outcome {
    todo!()
}

/// `player_setup_key_allowed` (3014:0c11): refuses a key that is in use
pub fn player_setup_key_allowed(g: &mut Game, key: i16) -> bool {
    todo!()
}

/// `widest_computer_type_name` (3014:0ca5)
pub fn widest_computer_type_name(g: &mut Game, names: &[&[u8]]) -> i16 {
    todo!()
}

/// `player_setup_run` (3014:0cee)
pub fn player_setup_run(g: &mut Game) {
    todo!()
}

/// `player_setup_edit` (3014:10bd): the same screen for reassigning players
pub fn player_setup_edit(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `player_setup_create` (3014:14cb): page 1 borrows the shared widgets of page 0
pub fn player_setup_create(g: &mut Game, page: i16) -> DialogId {
    todo!()
}

/// `set_player_palette` (3014:19e5)
pub fn set_player_palette(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `set_all_player_palettes` (3014:1a52)
pub fn set_all_player_palettes(g: &mut Game) {
    todo!()
}

/// `player_name_taken` (3014:1b47)
pub fn player_name_taken(g: &mut Game, p: PlayerId) -> bool {
    todo!()
}

/// `barrel_scale_stub` (3014:1bb4)
pub fn barrel_scale_stub(g: &mut Game) -> X87 {
    todo!()
}
