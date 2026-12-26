//! `statshld.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `status_draw_shield`: 0:5754
pub fn status_draw_shield(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `status_draw_guidance` (4713:0164)
pub fn status_draw_guidance(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `status_draw_trigger` (4713:0229)
pub fn status_draw_trigger(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `status_draw_fuel` (4713:0265)
pub fn status_draw_fuel(g: &mut Game, p: PlayerId, erase: bool) {
    todo!()
}

/// `status_draw_parachute` (4713:032e)
pub fn status_draw_parachute(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `status_draw_battery` (4713:036b)
pub fn status_draw_battery(g: &mut Game, p: PlayerId) {
    todo!()
}
