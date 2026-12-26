//! `tosser.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `tosser_aim`: sign of a coordinate difference, computed in double like the 1995 code
pub fn tosser_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `tosser_after_shot` (4b6b:00fe): after the shot lands, retarget the enemy nearest the impact and on the same
/// side of it as the shooter. If the barrel-facing side has no enemies left, drop the target. Otherwise prefer the
/// tank the shot hit, else just correct the aim.
pub fn tosser_after_shot(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `ai_correct_aim` (4b6b:033c): nudge the current shot after it lands. If it flew past the target (impact farther
/// from us than the target), cut power; if it fell short, add power, and -- when the shot died above the target
/// (hit a hill), and we are not in a cavern whose mid-line is below the impact -- steepen the barrel a couple of
/// degrees toward vertical.
pub fn ai_correct_aim(g: &mut Game, p: PlayerId) {
    todo!()
}
