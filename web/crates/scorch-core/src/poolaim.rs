//! `poolaim.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `poolshark_aim`: 11b5:abc : commit the aim (masked)
pub fn poolshark_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `poolshark_after_shot` (415d:0241): with rubber/spring walls, nudge the aim angle toward the ceiling-bounce
/// solution after watching where the shot landed, and give up (drop the target) after enough tries. Only runs for
/// wall type 3/4.
pub fn poolshark_after_shot(g: &mut Game, p: PlayerId) {
    todo!()
}
