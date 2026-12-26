//! The Cyborg, and tanks in the line of fire (`tanksbtw.cpp`, segment 24c8).

use crate::aisolve::ai_solve_shot;
use crate::computer::{SHOOTER, SPOILER, after_shot_as_method, ai_pick_weapon};
use crate::lineoff::shooter_aim;
use crate::player::{PlayerId, Target, player_get_score};
use crate::shield::has_magnetic_shield;
use crate::state::Game;
use crate::table::Table;

/// `tanks_between` (24c8:000a): how many tanks with a magnetic shield stand between a and b, dead ones too, and which
/// one is the nearest to a.
///
/// Original fault: only for b on the right. The code for the other direction is there, but the direction is tested for
/// 0, and it is 1 or -1. So on the left there is never a tank.
pub fn tanks_between(g: &mut Game, a: PlayerId, b: PlayerId) -> (i16, Option<PlayerId>) {
    let (from, to) = (g[a].x, g[b].x);
    let (mut count, mut nearest) = (0, None);
    let mut edge = to;
    for i in (0..10).map(PlayerId::new) {
        if g[a].index == i.index() || g[b].index == i.index() || has_magnetic_shield(g, i) == 0 {
            continue;
        }
        let x = g[i].x;
        if from < x && x < edge {
            (edge, nearest) = (x, Some(i));
        }
        if from < x && x < to {
            count += 1;
        }
    }
    (count, nearest)
}

/// `choose_target` (24c8:018a): weighs grudges, the lead in score, shields, and tanks in the way.
pub fn choose_target(g: &mut Game, p: PlayerId) -> PlayerId {
    let mut scores = Table::new(10);
    for i in 0..10 {
        let t = PlayerId::new(i);
        if !g[t].alive || g[p].not_a_target[i] != 0 {
            scores[i] = -32000;
            continue;
        }
        let me = &g[p];
        let mut score = me.grudge_game[i] / (g.game.round + 1);
        score += me.grudge_round[i] * if me.shield_energy != 0 { 3 } else { 5 };
        score += (&player_get_score(g, t) - &player_get_score(g, p)).to_int() / 2000;
        if g[t].shield_energy != 0 {
            score -= g[t].shield_energy / 10 + 1;
        }
        scores[i] = score - tanks_between(g, p, t).0 * 3;
    }
    // Of equal players the one with the higher number counts. The order has only the players of this game; behind them
    // the original reads the interrupt table, and the value there is higher than any number of a player. That is only
    // possible if nobody is a target.
    let place = |i| if i < g.game.cfg_maxplayers { g[g.game.player_order[i]].index } else { i16::MAX };
    let mut best = g[p].index;
    let mut score = -32000;
    for i in 0..10 {
        if scores[i] > score || scores[i] == score && place(i) > place(best) {
            (score, best) = (scores[i], i);
        }
    }
    let best = PlayerId::new(best);
    match tanks_between(g, p, best).1 {
        Some(nearest) if g[p].not_a_target[g[nearest].index] == 0 => nearest,
        Some(_) | None => best,
    }
}

/// `cyborg_aim` (24c8:03e3): Shooter with a clear line, otherwise the exact shot at the target that it likes least.
///
/// Original fault: if the Shooter has just aimed at the same target, its aim stays, whatever wind and hills do.
pub fn cyborg_aim(g: &mut Game, p: PlayerId) {
    shooter_aim(g, p);
    if g.lineoff.shooter_has_clear_line {
        g[p].ai_method = Some(SHOOTER);
        ai_pick_weapon(g, p);
        return;
    }
    let old = g[p].target;
    let target = choose_target(g, p);
    g[p].target = Some(Target::Player(target));
    if g[p].target != old {
        let tilt = ((g.game.wind * 3 / 10).abs() + g.game.cfg_air_viscosity / 2).min(70);
        g[p].aim_angle = if g[target].x > g[p].x { 85 - tilt } else { tilt + 95 };
        ai_solve_shot(g, p, target);
    }
    g[p].ai_method = Some(SPOILER);
    ai_pick_weapon(g, p);
}

/// `cyborg_after_shot` (24c8:0501)
pub fn cyborg_after_shot(g: &mut Game, p: PlayerId) {
    after_shot_as_method(g, p);
}
