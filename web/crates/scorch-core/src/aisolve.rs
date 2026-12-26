//! The exact shot, and the Spoiler, which lives from it (`aisolve.c`, segment 44b2).

use crate::choices::Walls;
use crate::computer::{ai_pick_weapon, full_power, living_target, target_player};
use crate::game::round_is_over;
use crate::guidance::{self, Barrel, KeepAngle, NoPower, Physics, Shooter};
use crate::platform::num::int;
use crate::player::{PlayerId, Target, is_enemy};
use crate::projectiles::projectile_apex_y;
use crate::retreat::player_retreat;
use crate::state::Game;
use crate::table::Table;
use crate::tosser::ai_correct_aim;

/// C: `solve_power(p, x, y, keep)`, with the wanted angle of a player. Only `KeepAngle::No` changes the angle.
///
/// # Errors
/// As `guidance::solve_power`.
pub fn solve_power(g: &mut Game, p: PlayerId, x: i16, y: i16, keep: KeepAngle) -> Result<i16, NoPower> {
    let physics = Physics { gravity: g.game.cfg_gravity, wind: g.game.wind, pixel_aspect: g.gfxvars.pixel_aspect };
    let p = &mut g[p];
    let barrel = Barrel { length: p.barrel_length, base: (p.turret_dx, p.turret_dy) };
    let shooter = Shooter { x: p.x, y: p.y, barrel, facing: p.facing, health: p.health };
    guidance::solve_power(&shooter, &mut p.aim_angle, &physics, x, y, keep)
}

/// `ai_solve_shot` (44b2:000a): turns the barrel until some power hits the target. With walls that have a ceiling, the
/// shot must stay below it. If one angle needs to go down and the next one up, or the barrel leaves 0 to 180, the
/// target counts as out of reach.
pub fn ai_solve_shot(g: &mut Game, p: PlayerId, target: PlayerId) {
    let ceiling = !matches!(g.game.wall_type, Walls::None | Walls::Wrap);
    let (mut lowered, mut raised) = (false, false);
    let power = loop {
        let (x, y) = (g[target].x, g[target].y);
        let power = solve_power(g, p, x, y, KeepAngle::Yes);
        let raise = match power {
            Err(NoPower::OutOfReach) => -1,
            Err(NoPower::WrongAngle) => 1,
            Ok(power) => {
                let (y, angle) = (g[p].barrel_y, g[p].aim_angle);
                if !ceiling || projectile_apex_y(g, y, angle, power) >= g.gfxvars.field_top + 2 {
                    break power;
                }
                -2
            }
        };
        lowered |= raise < 0;
        raised |= raise > 0;
        let angle = &mut g[p].aim_angle;
        *angle += if *angle < 90 { raise } else { -raise };
        if lowered && raised || !(0..=180).contains(angle) {
            let slot = g[target].index;
            g[p].not_a_target[slot] = 1;
            break power.unwrap_or(0);
        }
    };
    g[p].aim_power = if power <= 0 { full_power(g, p) } else { power };
}

/// `spoiler_aim` (44b2:0163): a random enemy that is not out of reach. If there is none left, the Spoiler gives up.
pub fn spoiler_aim(g: &mut Game, p: PlayerId) {
    if living_target(g, p).is_none_or(|t| g[p].not_a_target[g[t].index] == 1) {
        let possible = |i: &i16| g.game.players[*i].alive && g[p].not_a_target[*i] == 0;
        let candidates = Table::from((0..g.game.cfg_maxplayers).filter(possible).collect::<Vec<_>>());
        if candidates.is_empty() {
            return;
        }
        let target = PlayerId::new(candidates[g.random.random_below(int(candidates.len()))]);
        g[p].target = Some(Target::Player(target));
        g[p].aim_angle = if g[target].x > g[p].x { 65 } else { 115 };
        ai_solve_shot(g, p, target);
        if g[p].not_a_target[g[target].index] != 0 {
            let another = |i| g[p].index != i && g.game.players[i].alive && g[p].not_a_target[i] == 0;
            if (0..10).any(another) {
                spoiler_aim(g, p);
            } else if !round_is_over(g) {
                player_retreat(g, p);
            }
            return;
        }
    }
    ai_pick_weapon(g, p);
}

/// `spoiler_after_shot` (44b2:02f3): the next target is the enemy that was hit, or the one that deflected the shot.
/// Otherwise the aim is corrected.
pub fn spoiler_after_shot(g: &mut Game, p: PlayerId) {
    if target_player(g, p).is_some_and(|t| !g[t].alive) {
        g[p].target = None;
        return;
    }
    let hit = g.game.hit_player.filter(|&hit| g[hit].alive);
    let deflected_by = g.game.deflecting_player.filter(|_| g.game.shot_deflected);
    for t in [hit, deflected_by].into_iter().flatten() {
        if is_enemy(g, p, t) {
            g[p].target = Some(Target::Player(t));
            return;
        }
    }
    ai_correct_aim(g, p);
}
