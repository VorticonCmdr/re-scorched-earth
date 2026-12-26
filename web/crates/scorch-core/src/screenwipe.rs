//! `screenwipe.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub wipe_x1: i16,
    pub wipe_y1: i16,
    pub wipe_x2: i16,
    pub wipe_y2: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { wipe_x1: 0, wipe_y1: 0, wipe_x2: 0, wipe_y2: 0 }
    }
}

/// `screen_wipe`: 2917:054a (case 6)
pub fn screen_wipe(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_blocks_ordered` (2917:00ca)
pub fn wipe_blocks_ordered(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_clear_block` (2917:019a): dissolve callback
pub fn wipe_clear_block(g: &mut Game, bx: i16, by: i16) {
    todo!()
}

/// `wipe_blocks_random` (2917:0201)
pub fn wipe_blocks_random(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_radial` (2917:026b): a line sweeping around the centre
pub fn wipe_radial(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_from_centre` (2917:0319): lines moving inwards, every third per pass
pub fn wipe_from_centre(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_blinds` (2917:041d)
pub fn wipe_blinds(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_columns` (2917:046c): columns falling and rising in turn
pub fn wipe_columns(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `wipe_clear_frame` (2917:04f1): clear the area between two rectangles
pub fn wipe_clear_frame(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, ix1: i16, iy1: i16, ix2: i16, iy2: i16) {
    todo!()
}

/// `wipe_shrinking_frames` (2917:054a)
pub fn wipe_shrinking_frames(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}
