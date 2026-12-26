//! `droptanks.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::droptanks as at;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub fall_ticks: i16,
    pub unsupported: Table<bool>,
    pub has_fallen: Table<bool>,
    pub fall_damage: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            fall_ticks: exe.get(&at::G_FALL_TICKS),
            unsupported: Table::new(10),
            has_fallen: Table::new(10),
            fall_damage: Table::new(10),
        }
    }
}

/// `drop_tanks` (2975:0008)
pub fn drop_tanks(g: &mut Game) {
    todo!()
}

/// `predict_fall_damage` (2975:01a6)
pub fn predict_fall_damage(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `find_unsupported_tanks` (2975:0318): returns how many tanks have to fall
pub fn find_unsupported_tanks(g: &mut Game) -> i16 {
    todo!()
}

/// `fall_step` (2975:048c): one pixel for every falling tank; returns how many have landed. The two g_get_pixel
/// calls for the drift of a parachute have their arguments in the wrong order in the shipped program.
pub fn fall_step(g: &mut Game) -> i16 {
    todo!()
}
