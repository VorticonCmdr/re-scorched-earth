//! Money and points (`award.cpp`, segment 4098; the original calls it `score.cpp`).

use crate::cash::player_add_cash;
use crate::choices::{Scoring, TeamMode};
use crate::exe::addresses::award as at;
use crate::firewall::assert_failed;
use crate::platform::x87::x87;
use crate::player::{PlayerId, is_enemy, next_living_player};
use crate::state::Game;
use crate::teams::TeamId;

/// `award_survivors` (4098:0001): the prize for Mass Kill, in equal parts
pub fn award_survivors(g: &mut Game) {
    let living = g.game.living_players;
    let total = if g.game.cfg_scoring == Scoring::Basic {
        // A fault of the original: 16-bit integers wrap, so 6 players and more can lose money here.
        f64::from(g.game.cfg_maxplayers.wrapping_mul(1000).wrapping_add(living.wrapping_mul(4000)))
    } else {
        let mut total = f64::from(living * 500 + 5000);
        let mut i = 0;
        while let Some(p) = next_living_player(g, &mut i) {
            total = (x87(total) + x87(30 * g[p].health)).into();
            total = (x87(total) + x87(g[p].shield_energy * 2)).into();
        }
        total
    };
    let mut i = 0;
    while let Some(p) = next_living_player(g, &mut i) {
        award_money(g, p, (x87(total) / x87(living)).trunc_to_i32());
    }
}

/// `award_round_win` (4098:00f3)
pub fn award_round_win(g: &mut Game) {
    if g.game.living_players == 0 {
        return;
    }
    let prize = match g.game.cfg_scoring {
        Scoring::Basic => i32::from(g.game.cfg_maxplayers * 1000),
        Scoring::Standard | Scoring::Greedy => 5000,
    };
    let mut i = 0;
    if g.game.cfg_team_mode == TeamMode::None {
        while let Some(p) = next_living_player(g, &mut i) {
            g[p].rounds_won += 1;
            award_money(g, p, prize);
        }
        return;
    }
    let Some(winner) = next_living_player(g, &mut i) else { return };
    let team = g[winner].team;
    if team >= 10 {
        assert_failed(g, &at::LIT_00, 64);
    }
    let t = TeamId::new(team);
    g[t].rounds += 1;
    team_add_score(g, t, prize / 10);
    let prize = prize / i32::from(g[t].members);
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        if g[p].team == team {
            let alive = g[p].alive;
            g[p].rounds_won += i16::from(alive);
            award_money(g, p, if alive { prize } else { prize / 2 });
        }
    }
}

/// `award_kill` (4098:0263): pay or fine, and add to the victim's grudge.
pub fn award_kill(g: &mut Game, killer: PlayerId, victim: PlayerId) {
    if killer == PlayerId::NOBODY {
        return;
    }
    let amount = if killer == victim {
        -1500
    } else if !is_enemy(g, killer, victim) {
        -2000
    } else if g.game.cfg_scoring == Scoring::Basic {
        4000
    } else {
        500
    };
    award_money(g, killer, amount);
    if killer != victim {
        let i = g[killer].index;
        g[victim].grudge_game[i] += 5;
    }
}

/// `award_damage` (4098:0308): 30 per health point, 2 per shield point; half of it is charged for hitting friends.
pub fn award_damage(g: &mut Game, shooter: PlayerId, target: PlayerId, amount: i32, hit_shield: i16) {
    if shooter == PlayerId::NOBODY || g.game.cfg_scoring == Scoring::Basic {
        return;
    }
    let price = match hit_shield {
        0 => 30,
        1 => 2,
        _ => return,
    };
    if is_enemy(g, shooter, target) {
        award_money(g, shooter, amount * price);
    } else if shooter != target {
        award_money(g, shooter, amount * -price / 2);
    }
}

/// `award_money` (4098:0459): score, cash and team.
pub fn award_money(g: &mut Game, p: PlayerId, amount: i32) {
    if g.game.cfg_team_mode != TeamMode::None {
        team_add_score(g, TeamId::new(g[p].team), amount);
    }
    g[p].score = &g[p].score + &amount.into();
    player_add_cash(g, p, amount);
}

/// `team_add_score` (4098:052d)
pub fn team_add_score(g: &mut Game, t: TeamId, amount: i32) {
    g[t].score = &g[t].score + &amount.into();
}
