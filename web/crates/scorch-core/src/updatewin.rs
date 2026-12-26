//! `updatewin.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::exe::Exe;
use crate::exe::addresses::updatewin as at;
use crate::state::Game;

pub struct State {
    pub update_x: i16,
    pub update_in_shop: bool,
    pub update_y: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { update_x: exe.get(&at::G_UPDATE_X), update_in_shop: false, update_y: 0 }
    }
}

/// `update_window_draw` (4c2f:0025): round, walls and mountain name; in the shop the round and the earned interest.
pub fn update_window_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `show_update` (4c2f:0230): 0 = during play (key U), 1 = in the shop.
pub fn show_update(g: &mut Game, in_shop: bool) {
    todo!()
}

/// `kibitzing_draw` (4c2f:035b)
pub fn kibitzing_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `show_no_kibitzing` (4c2f:0390): window for key K.
pub fn show_no_kibitzing(g: &mut Game) {
    todo!()
}
