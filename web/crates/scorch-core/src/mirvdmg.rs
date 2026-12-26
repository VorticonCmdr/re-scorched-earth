//! `mirvdmg.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::mirvdmg as at;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub mirv_hits: i16,
    pub mirv_landed: Table<(i16, i16)>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { mirv_hits: exe.get(&at::G_MIRV_HITS), mirv_landed: Table::new(100) }
    }
}

/// `mirv_apply_damage`: 0xe56c
pub fn mirv_apply_damage(g: &mut Game) {
    todo!()
}

/// `mirv_hit` (35d5:0239): blast of one warhead; nothing before the split.
pub fn mirv_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `mirv_split` (35d5:041b): at the top of the flight, spawn 5 or 9 warheads.
pub fn mirv_split(g: &mut Game, i: i16) {
    todo!()
}
