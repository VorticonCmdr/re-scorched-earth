//! `dirtcolumns.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::dirtcolumns as at;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub dirt_alloc_flag: bool,
    pub dirt_columns: Table<Table<i16>>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { dirt_alloc_flag: exe.get(&at::G_DIRT_ALLOC_FLAG) != 0, dirt_columns: Table::default() }
    }
}

/// `alloc_dirt_columns` (262c:000c): allocate the three screen-width int arrays that drop_dirt fills.
pub fn alloc_dirt_columns(g: &mut Game) {
    todo!()
}

/// `mark_dirt_radius` (262c:0078): mark the columns a circle of the given radius around x touches so their dirt can
/// fall; wraps across the field when the wall type is 1 (wrap-around).
pub fn mark_dirt_radius(g: &mut Game, x: i16, radius: i16) {
    todo!()
}

/// `mark_dirt_columns` (262c:0104): widen the dirty column range (min,max) to include (a,b), clipped to the playing
/// field.
pub fn mark_dirt_columns(g: &mut Game, a: i16, b: i16) {
    todo!()
}

/// `earth_disrupter_hit` (262c:013e): the Earth Disrupter weapon's screen effect -- flash palette index 0x50
/// through 100 steps of a cross-fade between the current landscape colour and a bright tint, then restore the
/// colour and redraw.
pub fn earth_disrupter_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `settle_dirt` (262c:0238): once per frame, maybe start a round of dirt settling -- always when the config is
/// 100%, otherwise at random with the configured probability, provided a round is not already in progress.
pub fn settle_dirt(g: &mut Game) {
    todo!()
}

/// `redraw_shields` (262c:029f): iterate the active shields and redraw each one whose active flag (+0x18) is set.
pub fn redraw_shields(g: &mut Game) {
    todo!()
}
