//! `cash.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::bigint::BigInt;
use crate::player::PlayerId;
use crate::state::Game;
use crate::teams::TeamId;

/// `player_get_cash` (2089:0038)
pub fn player_get_cash(g: &mut Game, p: PlayerId) -> BigInt {
    todo!()
}

/// `player_get_interest` (2089:00de)
pub fn player_get_interest(g: &mut Game, p: PlayerId) -> BigInt {
    todo!()
}

/// `player_add_cash` (2089:0166): never below 0
pub fn player_add_cash(g: &mut Game, p: PlayerId, amount: i32) {
    todo!()
}

/// `team_get_cash` (2089:028c)
pub fn team_get_cash(g: &mut Game, t: TeamId) -> BigInt {
    todo!()
}

/// `team_get_interest` (2089:02f4)
pub fn team_get_interest(g: &mut Game, t: TeamId) -> BigInt {
    todo!()
}

/// `team_add_cash` (2089:037c): never below 0
pub fn team_add_cash(g: &mut Game, t: TeamId, amount: i32) {
    todo!()
}

/// `pay_interest` (2089:044d)
pub fn pay_interest(g: &mut Game) {
    todo!()
}

/// `player_add_interest` (2089:052c)
pub fn player_add_interest(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `team_add_interest` (2089:0714)
pub fn team_add_interest(g: &mut Game, t: TeamId) {
    todo!()
}
