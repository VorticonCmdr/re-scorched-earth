//! `syncround.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `play_round_synchronous` (4855:000e): PLAY_MODE Synchronous -- all players aim in turn, then all shots fly
/// together.
pub fn play_round_synchronous(g: &mut Game, start: i16) {
    todo!()
}

/// `tank_outline_draw_pixel` (4855:02dd): outline callback -- paint colour 0xff on a field pixel that is currently
/// sky.
pub fn tank_outline_draw_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `tank_outline_erase_pixel` (4855:0329): outline callback -- restore the sky where the outline colour 0xff was
/// painted.
pub fn tank_outline_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `tank_outline` (4855:0373): white outline of a tank; mode 0 draws it, otherwise removes it; never with the black
/// sky.
pub fn tank_outline(g: &mut Game, tank: PlayerId, mode: bool) {
    todo!()
}
