//! `roller.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::roller as at;
use crate::state::Game;

pub struct State {
    pub step_accum: f64,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { step_accum: exe.get(&at::G_STEP_ACCUM) }
    }
}

/// `roller_hit`: defined below; roller_hit stores it as the step fn
pub fn roller_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `roller_step`
pub fn roller_step(g: &mut Game) -> bool {
    todo!()
}
