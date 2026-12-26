//! `reassign.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::reassign as at;
use crate::state::Game;

pub struct State {
    pub type_width_known: bool,
    pub name_width: i16,
    pub type_width: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { type_width_known: exe.get(&at::G_TYPE_WIDTH_KNOWN) != 0, name_width: 0, type_width: 0 }
    }
}

/// `max_int` (3e76:000c): the larger of two ints.
pub fn max_int(g: &mut Game, a: i16, b: i16) -> i16 {
    todo!()
}

/// `reassign_type_width` (3e76:002e): widest computer type name, once
pub fn reassign_type_width(g: &mut Game) {
    todo!()
}

/// `reassign_measure_columns` (3e76:00b2)
pub fn reassign_measure_columns(g: &mut Game) -> (i16, i16) {
    todo!()
}

/// `reassign_player_button` (3e76:0157): edit player i, redraw what changed
pub fn reassign_player_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `reassign_draw` (3e76:0436)
pub fn reassign_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `reassign_resize` (3e76:059a)
pub fn reassign_resize(g: &mut Game, w: DialogId) {
    todo!()
}

/// `reassign_players_dialog` (3e76:0650)
pub fn reassign_players_dialog(g: &mut Game) {
    todo!()
}
