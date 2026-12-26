//! Cash and interest of players and teams (`cash.cpp`, segment 2089).

use crate::bigint::BigInt;
use crate::choices::TeamMode;
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::state::Game;
use crate::teams::TeamId;

/// The team, if it shares its cash.
fn sharing_team(g: &Game, p: PlayerId) -> Option<TeamId> {
    let t = TeamId::new(g[p].team);
    (g.game.cfg_team_mode != TeamMode::None && g[t].kind == TeamMode::Corporate.to_int()).then_some(t)
}

/// Never below 0
fn add(cash: &mut BigInt, amount: i32) {
    *cash = (&*cash + &amount.into()).max(BigInt::default());
}

/// `player_get_cash` (2089:0038)
pub fn player_get_cash(g: &Game, p: PlayerId) -> BigInt {
    sharing_team(g, p).map_or_else(|| g[p].cash.clone(), |t| team_get_cash(g, t))
}

/// `player_get_interest` (2089:00de)
pub fn player_get_interest(g: &Game, p: PlayerId) -> BigInt {
    g[p].interest.clone()
}

/// `player_add_cash` (2089:0166): never below 0
pub fn player_add_cash(g: &mut Game, p: PlayerId, amount: i32) {
    match sharing_team(g, p) {
        Some(t) => team_add_cash(g, t, amount),
        None => add(&mut g[p].cash, amount),
    }
}

/// `team_get_cash` (2089:028c)
pub fn team_get_cash(g: &Game, t: TeamId) -> BigInt {
    g[t].cash.clone()
}

/// `team_get_interest` (2089:02f4)
pub fn team_get_interest(g: &Game, t: TeamId) -> BigInt {
    g[t].interest.clone()
}

/// `team_add_cash` (2089:037c): never below 0
pub fn team_add_cash(g: &mut Game, t: TeamId, amount: i32) {
    add(&mut g[t].cash, amount);
}

/// `pay_interest` (2089:044d)
pub fn pay_interest(g: &mut Game) {
    if g.game.cfg_team_mode != TeamMode::None {
        for i in 0..g.game.cfg_maxplayers {
            team_add_interest(g, TeamId::new(i));
        }
    }
    for i in 0..g.game.cfg_maxplayers {
        player_add_interest(g, PlayerId::new(i));
    }
}

/// Interest in hundredths of a percent
fn interest_on(g: &Game, cash: &BigInt) -> BigInt {
    let rate = (x87(g.game.cfg_interest_rate) * x87(10000.0)).trunc_to_i32();
    &(cash * &rate.into()) / &10000.into()
}

/// `player_add_interest` (2089:052c)
pub fn player_add_interest(g: &mut Game, p: PlayerId) {
    let sum = interest_on(g, &g[p].cash);
    let q = &mut g[p];
    q.interest = &q.interest + &sum;
    q.cash = &q.cash + &sum;
}

/// `team_add_interest` (2089:0714)
pub fn team_add_interest(g: &mut Game, t: TeamId) {
    let sum = interest_on(g, &g[t].cash);
    let team = &mut g[t];
    team.interest = &team.interest + &sum;
    team.cash = &team.cash + &sum;
}
