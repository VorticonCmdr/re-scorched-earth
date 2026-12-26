//! `tanksbtw.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `tanks_between`: masked far call, raw 3191:0004, (struct Player *) -> int predicate
pub fn tanks_between(g: &mut Game, a: PlayerId, b: PlayerId) -> (i16, Option<PlayerId>) {
    todo!()
}

/// `choose_target` (24c8:018a): weigh grudges, score lead, shields, blocked line.
pub fn choose_target(g: &mut Game, p: PlayerId) -> Option<PlayerId> {
    todo!()
}

/// `cyborg_aim` (24c8:03e3)
pub fn cyborg_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `cyborg_after_shot` (24c8:0501)
pub fn cyborg_after_shot(g: &mut Game, p: PlayerId) {
    todo!()
}
