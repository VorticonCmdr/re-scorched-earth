//! The Poolshark (`poolaim.c`, in the original shark.cpp, segment 415d).

use crate::choices::Walls;
use crate::computer::{ai_pick_weapon, full_power, living_target, target_player};
use crate::exe::addresses::poolaim as at;
use crate::firewall::assert_failed;
use crate::lineoff::shooter_aim;
use crate::platform::num::int;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, Target, next_living_player};
use crate::state::Game;

/// Rubber or Spring
fn bouncy(g: &Game) -> bool {
    matches!(g.game.wall_type, Walls::Rubber | Walls::Spring)
}

/// `poolshark_aim` (415d:000c): bounces a shot with full power off the ceiling. With other walls, a Shooter.
///
/// Original fault: `target_x` and `target_y` hold the place of the target at the last aim, to aim again only if it has
/// moved. But they are compared with the place of the player, so it aims again each time.
pub fn poolshark_aim(g: &mut Game, p: PlayerId) {
    if !bouncy(g) {
        shooter_aim(g, p);
        return;
    }
    let target = living_target(g, p).unwrap_or_else(|| random_target(g, p));
    let (me, them, top) = (&g[p], &g[target], g.gfxvars.field_top);
    if (me.target_x, me.target_y) != (me.x, me.y) {
        let (my_height, their_height) = (me.y - top, them.y - top);
        let aim_x = f64::from(X87::from(them.x - me.x) * X87::from(my_height) + X87::from(me.x));
        let aim_x = f64::from(x87(aim_x) / X87::from(their_height + my_height));
        let angle = f64::from(X87::atan2(my_height.into(), aim_x));
        let (x, y, power) = (them.x, them.y, full_power(g, p));
        let me = &mut g[p];
        me.target = Some(Target::Player(target));
        me.aim_power = power;
        me.aim_angle = (x87(angle) * x87(57.29577951)).trunc_to_i16();
        (me.target_x, me.target_y) = (x, y);
    }
    ai_pick_weapon(g, p);
}

/// The original counts the possible targets among the first players, as many as are alive, whoever they are. So some may
/// never be chosen, or the count is too high and the player itself becomes the target.
fn random_target(g: &mut Game, p: PlayerId) -> PlayerId {
    g[p].shots_at_target = 0;
    let count = int((0..g.game.living_players).filter(|&i| g[p].not_a_target[i] == 0).count());
    if count == 0 {
        assert_failed(g, &at::LIT_00, 32);
    }
    let mut left = g.random.random_below(count);
    let mut cursor = 0;
    while let Some(t) = next_living_player(g, &mut cursor) {
        if g[p].not_a_target[g[t].index] == 0 {
            if left == 0 {
                return t;
            }
            left -= 1;
        }
    }
    p
}

/// `poolshark_after_shot` (415d:0241): a correction by one degree, and another target after 5 shots.
///
/// Original fault: the distance of the impact is compared with the distance of the player from itself, which is 0. So
/// the angle only grows. (And `poolshark_aim` calculates it anew.)
pub fn poolshark_after_shot(g: &mut Game, p: PlayerId) {
    if !bouncy(g) || target_player(g, p).is_some_and(|t| !g[t].alive) {
        return;
    }
    g[p].shots_at_target += 1;
    if g[p].shots_at_target > 4 {
        g[p].shots_at_target = 0;
        g[p].target = None;
        return;
    }
    if g[p].x != g.game.impact_x {
        g[p].aim_angle += 1;
        if g[p].aim_angle == 90 {
            g[p].target = None;
        }
    } else if target_player(g, p).is_none_or(|t| g[t].y <= g.game.impact_y) {
        if g[p].aim_angle == 0 {
            g[p].target = None;
        } else {
            g[p].aim_angle -= 1;
        }
    }
}
