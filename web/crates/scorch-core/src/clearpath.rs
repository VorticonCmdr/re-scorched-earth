//! `clearpath.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::player::PlayerId;
use crate::state::Game;

pub struct State {
    pub path_blocked: i16,
    pub path_count: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { path_blocked: 0, path_count: 0 }
    }
}

/// `clear_path_pixel` (2276:000d): 0xcc9c
pub fn clear_path_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `clear_path_length` (2276:005e): open pixels before an obstacle, -1 if none.
pub fn clear_path_length(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> i16 {
    todo!()
}

/// `barrel_clear_distance` (2276:00a5): the same for 1000 pixels from the barrel. Original bug: the sine is added
/// to y, so it looks down.
pub fn barrel_clear_distance(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `count_tanks_by_side` (2276:014e): living tanks left and right of p, and the side with more of them: -1 left, 1 right, by chance if equal.
pub fn count_tanks_by_side(g: &mut Game, p: PlayerId) -> (i16, i16, i16) {
    todo!()
}

/// `count_enemies_by_side` (2276:01e7): the same without allied tanks (`not_a_target`).
pub fn count_enemies_by_side(g: &mut Game, p: PlayerId) -> (i16, i16, i16) {
    todo!()
}

/// `barrel_is_clear` (2276:0286): 0 if the angle is above 85, the power below 150 or something stands within 30
/// pixels; *dist gets the free distance.
pub fn barrel_is_clear(g: &mut Game, p: PlayerId) -> Option<i16> {
    todo!()
}
