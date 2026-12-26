//! `chooser.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `chooser_aim`: 0xec88
pub fn chooser_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `chooser_after_shot` (2132:00f0): run the current method's post-shot hook, if it has one.
pub fn chooser_after_shot(g: &mut Game, p: PlayerId) {
    todo!()
}
