//! `oldshot.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub old_shot_stopped: bool,
    pub old_shot_bounce: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { old_shot_stopped: false, old_shot_bounce: 0 }
    }
}

/// `old_simulate_shot` (1d84:0007): fly a test shot from (x,y) at the given power and angle, integrating drag,
/// gravity and wind and walking each step with walk_line/old_shot_step, bouncing off walls up to a few times, until
/// the shot stops. Unused in the shipped game. * The FP constants are plain literals: BC4 pools them in _DATA in
/// first-use order (0x00b6-0x00e1, 0x2c bytes), storing a positive one that fits a float exactly as a dword. As
/// `extern float` they load in the wrong order.
pub fn old_simulate_shot(g: &mut Game, x: i16, y: i16, power: i16, angle: i16) {
    todo!()
}

/// `old_shot_stop` (1d84:0280): record the point the shot stopped at and raise the stop flag.
pub fn old_shot_stop(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `old_shot_step` (1d84:02a4): walk_line callback. Returns 1 while the pixel is free to fly through; on leaving
/// the field it either stops the shot (no wall or wrap) or flags a bounce (side = 1, top = 2); inside the field it
/// stops when the pixel is solid and not the firing tank's own colour.
pub fn old_shot_step(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}
