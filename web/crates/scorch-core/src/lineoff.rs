//! `lineoff.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::player::PlayerId;
use crate::state::Game;

pub struct State {
    pub shooter_has_clear_line: bool,
    pub line_is_clear: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { shooter_has_clear_line: false, line_is_clear: false }
    }
}

/// `line_of_fire_step` (420d:0004): one pixel on the shot line; a colour in the dirt range (0x50,0x68) clears the
/// line-is-clear flag and stops.
pub fn line_of_fire_step(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `line_of_fire_clear` (420d:0049): 1 if the straight line crosses no dirt.
pub fn line_of_fire_clear(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> bool {
    todo!()
}

/// `shooter_aim` (420d:007e): aim straight at the nearest enemy that is not below, preferring those with a clear
/// line; without any, use the Tosser.
pub fn shooter_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `shooter_after_shot` (420d:0380)
pub fn shooter_after_shot(g: &mut Game, p: PlayerId) {
    todo!()
}
