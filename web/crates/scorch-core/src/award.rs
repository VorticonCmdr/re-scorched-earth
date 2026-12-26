//! `award.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;
use crate::teams::TeamId;

/// `award_survivors`
pub fn award_survivors(g: &mut Game) {
    todo!()
}

/// `award_round_win` (4098:00f3)
pub fn award_round_win(g: &mut Game) {
    todo!()
}

/// `award_kill` (4098:0263): pay or fine, and add to the victim's grudge.
pub fn award_kill(g: &mut Game, killer: PlayerId, victim: PlayerId) {
    todo!()
}

/// `award_damage` (4098:0308): 30 per health point, 2 per shield point; half of it is charged for hitting friends.
pub fn award_damage(g: &mut Game, shooter: PlayerId, target: PlayerId, amount: i32, hit_shield: i16) {
    todo!()
}

/// `award_money` (4098:0459): score, cash and team.
pub fn award_money(g: &mut Game, p: PlayerId, amount: i32) {
    todo!()
}

/// `team_add_score` (4098:052d)
pub fn team_add_score(g: &mut Game, t: TeamId, amount: i32) {
    todo!()
}
