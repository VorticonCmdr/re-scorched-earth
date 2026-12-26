//! `market.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::state::Game;

/// `reset_market` (34e0:000a): clear every item's market state to its defaults. Used when scorch.mkt is missing or
/// invalid, or when FREE_MARKET is off.
pub fn reset_market(g: &mut Game) {
    todo!()
}

/// `load_market` (34e0:0073): read scorch.mkt into the market state. Falls back to reset_market when FREE_MARKET is
/// off, the file is missing, or it is invalid.
pub fn load_market(g: &mut Game) {
    todo!()
}

/// `save_market` (34e0:0252): write the market state to scorch.mkt (append after removing the old file). Returns 1
/// unless the file cannot be opened.
pub fn save_market(g: &mut Game) {
    todo!()
}

/// `update_market` (34e0:035e): after a shopping round, recompute each on-sale item's price, price term and demand
/// from how much was bought.
pub fn update_market(g: &mut Game) {
    todo!()
}
