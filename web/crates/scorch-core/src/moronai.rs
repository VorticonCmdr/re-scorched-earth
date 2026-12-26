//! `moronai.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `moron_buy` (362c:004e): up to 10 random purchases by g_moron_buy_weights.
pub fn moron_buy(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `moron_aim` (362c:0241): set a random power, then keep rolling a random angle until it points at a side that is
/// not walled off, and finally pick a weapon.
pub fn moron_aim(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `moron_pick_weapon` (362c:02d1): choose a random owned weapon for the Moron, but fall back to weapon 0 (Baby
/// Missile) one time in five, or when the check vetoes the pick.
pub fn moron_pick_weapon(g: &mut Game, p: PlayerId) {
    todo!()
}
