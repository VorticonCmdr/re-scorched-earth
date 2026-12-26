//! `riotfire.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub riot_match: i16,
    pub riot_color: i16,
    pub riot_min_col: i16,
    pub riot_max_col: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { riot_match: 0, riot_color: 0, riot_min_col: 0, riot_max_col: 0 }
    }
}

/// `riot_charge_fire`: 0xec52
pub fn riot_charge_fire(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `riot_arc_pixel` (3f76:0111): walk_line callback; draws or clears one pixel of an arc and notes the range of
/// changed columns.
pub fn riot_arc_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `riot_arc` (3f76:01c1): one arc, as straight pieces.
pub fn riot_arc(g: &mut Game, x: i16, y: i16, angle1: i16, angle2: i16, radius: i16, draw: bool) {
    todo!()
}

/// `riot_bomb_hit` (3f76:03bd): clears a disc of dirt, no damage.
pub fn riot_bomb_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}
