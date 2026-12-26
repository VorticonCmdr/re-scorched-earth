//! `meteor.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub meteor_tail: Table<(i16, i16)>,
    pub meteor_phase: i16,
    pub meteor_color: i16,
    pub meteor_pixels: Table<i16>,
    pub meteor_pixel_count: i16,
    pub meteor_cx: i16,
    pub meteor_cy: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            meteor_tail: Table::new(15),
            meteor_phase: 0,
            meteor_color: 0,
            meteor_pixels: Table::default(),
            meteor_pixel_count: 0,
            meteor_cx: 0,
            meteor_cy: 0,
        }
    }
}

/// `meteor_strike`: 0xe56a
pub fn meteor_strike(g: &mut Game) {
    todo!()
}

/// `meteor_fly` (3581:00d4): a curved path (circle arithmetic in fixed point) with a 15 pixel tail and a rising
/// tone, until it hits something.
pub fn meteor_fly(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, mx: i16, my: i16) {
    todo!()
}

/// `meteor_crater_pixel` (3581:0359): walk_disc callback; collects dirt pixels.
pub fn meteor_crater_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `meteor_hit` (3581:03f1): like a Baby Nuke on a tank, else a small crater.
pub fn meteor_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `meteor_erase_tail` (3581:04ec)
pub fn meteor_erase_tail(g: &mut Game) {
    todo!()
}
