//! `shotfall.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::state::Game;

/// `is_shot_falling` (4bac:0000): true once the shot's vertical velocity is negative (now descending).
pub fn is_shot_falling(g: &mut Game, i: i16) -> bool {
    todo!()
}

/// `is_shot_near_tank` (4bac:003d): true when shot i is within 15 pixels in both x and y of some other living tank.
/// Unused.
pub fn is_shot_near_tank(g: &mut Game, i: i16) {
    todo!()
}

/// `is_path_clear` (4bac:010c): scan a row from x toward target in one direction; dirt (0x50..0x68) blocks, a tank
/// pixel (>=0x69) counts as clear and the scan continues, sky (<0x50) is clear.
pub fn is_path_clear(g: &mut Game, x: i16, target: i16, y: i16, dir: i16) -> bool {
    todo!()
}

/// `choose_horz_direction` (4bac:01b7): which way (+1/-1) is shorter from a to b; with wrap-around walls the sign
/// is reversed (a known game bug).
pub fn choose_horz_direction(g: &mut Game, a: i16, b: i16) -> i16 {
    todo!()
}

/// `horz_guidance_start` (4bac:01b7): horz_guidance_start (4bac:022c, last): decide which way a guided shot should
/// steer. A descending shot aims toward its target column (reversing around wrap walls when the direct path is
/// blocked); otherwise it uses the sign of its offset, giving up (0) when the path stays blocked.
pub fn horz_guidance_start(g: &mut Game, i: i16, a: i16, b: i16) -> i16 {
    todo!()
}
