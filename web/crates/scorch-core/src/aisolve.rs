//! `aisolve.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::guidance::{self, Barrel, KeepAngle, NoPower, Physics, Shooter};
use crate::player::PlayerId;
use crate::state::Game;

/// C: `solve_power(p, x, y, keep)`, with the wanted angle of a player. Only `KeepAngle::No` changes the angle.
///
/// # Errors
/// As `guidance::solve_power`.
pub fn solve_power(g: &mut Game, p: PlayerId, x: i16, y: i16, keep: KeepAngle) -> Result<i16, NoPower> {
    let physics = Physics { gravity: g.game.cfg_gravity, wind: g.game.wind, pixel_aspect: g.gfxvars.pixel_aspect };
    let p = &mut g[p];
    let barrel = Barrel { length: p.barrel_length, base: (p.turret_dx, p.turret_dy) };
    let shooter = Shooter { x: p.x, y: p.y, barrel, facing: p.facing, health: p.health };
    guidance::solve_power(&shooter, &mut p.aim_angle, &physics, x, y, keep)
}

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
