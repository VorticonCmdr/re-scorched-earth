//! The Tosser, and the correction after a miss (`tosser.c`, segment 4b6b).

use crate::aisolve::solve_power;
use crate::clearpath::count_enemies_by_side;
use crate::computer::{ai_pick_weapon, living_target, target_player};
use crate::guidance::KeepAngle;
use crate::player::{PlayerId, Target, is_enemy};
use crate::state::Game;

/// `tosser_aim` (4b6b:0007): the first shot goes with a random angle to the side with more enemies, to the middle of
/// the way to the edge. Until the first correction the target is the player itself.
pub fn tosser_aim(g: &mut Game, p: PlayerId) {
    if living_target(g, p).is_some() {
        return;
    }
    let (_, _, side) = count_enemies_by_side(g, p);
    let angle = g.random.random_below(70) + 10;
    let x = g[p].x;
    let (angle, x) = if side == -1 {
        (180 - angle, g.gfxvars.field_left + (x - g.gfxvars.field_left) / 2)
    } else {
        (angle, x + (g.gfxvars.field_right - x) / 2)
    };
    g[p].aim_angle = angle;
    let middle = g.gfxvars.screen_bottom / 2;
    if let Ok(power) = solve_power(g, p, x, middle, KeepAngle::No) {
        g[p].aim_power = power;
    }
    g[p].target = Some(Target::Player(p));
    ai_pick_weapon(g, p);
}

/// `tosser_after_shot` (4b6b:00fe): the next target is the enemy that was hit. Otherwise the one nearest to the impact,
/// on the same side of it as the player, and the aim is corrected.
pub fn tosser_after_shot(g: &mut Game, p: PlayerId) {
    let (left, right, _) = count_enemies_by_side(g, p);
    if (if g[p].aim_angle > 90 { left } else { right }) == 0 {
        g[p].target = None;
        return;
    }
    let impact = g.game.impact_x;
    let mut best = None;
    let mut best_distance = 10000;
    for i in 0..g.game.cfg_maxplayers {
        let (me, enemy) = (&g[p], &g.game.players[i]);
        if me.not_a_target[i] != 0 || !enemy.alive || (me.x - impact).signum() != (enemy.x - impact).signum() {
            continue;
        }
        let d = (impact - enemy.x).abs();
        if d < best_distance {
            (best, best_distance) = (Some(Target::Player(PlayerId::new(i))), d);
        }
    }
    g[p].target = best;
    if best.is_none() {
        return;
    }
    if let Some(hit) = g.game.hit_player.filter(|&hit| g[hit].alive)
        && is_enemy(g, p, hit)
    {
        g[p].target = Some(Target::Player(hit));
        return;
    }
    ai_correct_aim(g, p);
}

/// `ai_correct_aim` (4b6b:033c): less power if the shot flew too far, else more. If it ended above the target, at a
/// hill, the barrel also goes up by 2 degrees; in a cavern only if that was in the lower half.
pub fn ai_correct_aim(g: &mut Game, p: PlayerId) {
    let Some(target) = target_player(g, p) else {
        // A Spoiler in simultaneous mode, if a shot lands after the last enemy has died. The original reads the interrupt table as a
        // tank that is far away. The aim is never used.
        g[p].aim_power += 10;
        return;
    };
    let c = &g.gfxvars;
    let (impact_x, impact_y, middle) = (g.game.impact_x, g.game.impact_y, (c.field_top + c.field_bottom) / 2);
    let (target_x, target_y, in_cavern) = (g[target].x, g[target].y, g.game.is_cavern);
    let me = &mut g[p];
    if (me.x - impact_x).abs() > (me.x - target_x).abs() {
        me.aim_power -= 10;
        return;
    }
    if target_y > impact_y && (!in_cavern || middle < impact_y) {
        if me.aim_angle < 85 {
            me.aim_angle += 2;
        } else if me.aim_angle > 95 {
            me.aim_angle -= 2;
        }
    }
    me.aim_power += 10;
}
