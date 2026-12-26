//! `aisolve.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `ai_solve_shot`: 4b6b:033c
pub fn ai_solve_shot(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `spoiler_aim` (44b2:0163): if the current target is gone or marked unreachable, build a list of living, not-yet-
/// unreachable tanks, pick one at random, fire a full-power lob (angle 65 or 115 toward the target's side) and
/// solve it. If the solve marks it unreachable, retry with another target while any remain.
pub fn spoiler_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `spoiler_after_shot` (44b2:02f3): after the shot lands, keep aiming at whatever the spoiler most wants dead. If
/// the current target died, drop it. Otherwise switch to the tank the shot actually hit, or the one that deflected
/// it, when either is a tank worth going after; failing that, just correct the current aim.
pub fn spoiler_after_shot(g: &mut Game, p: PlayerId) {
    todo!()
}
