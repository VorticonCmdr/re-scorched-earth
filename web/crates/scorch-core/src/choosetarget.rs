//! `choosetarget.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `choose_target_dialog` (1a69:0002): the "Choose Target" box. Left click sets an exact aim point, right click
/// locks onto the nearest tank, a digit key picks a tank by number. Writes the current player's target / target_x /
/// target_y.
pub fn choose_target_dialog(g: &mut Game) {
    todo!()
}

/// `target_nth_tank` (1a69:02b1): the n-th living tank counting from the left of the field becomes the current
/// player's target. Returns the tank, or null when that tank is the current player (self) or there is none.
pub fn target_nth_tank(g: &mut Game, n: i16) -> Option<PlayerId> {
    todo!()
}
