//! The Chooser uses the method of another type (`chooser.c`, segment 2132).

use crate::choices::Walls;
use crate::computer::{POOLSHARK, SHOOTER, SPOILER, after_shot_as_method, aim_as_method, living_target};
use crate::lineoff::shooter_aim;
use crate::player::PlayerId;
use crate::state::Game;

/// `chooser_aim` (2132:000f): the same method as before while the target lives. Otherwise Shooter with a clear line,
/// Poolshark with walls that bounce, or Spoiler.
pub fn chooser_aim(g: &mut Game, p: PlayerId) {
    if living_target(g, p).is_none() {
        shooter_aim(g, p);
        if g.lineoff.shooter_has_clear_line {
            g[p].ai_method = Some(SHOOTER);
            return;
        }
        g[p].target = None;
        let bouncy = matches!(g.game.wall_type, Walls::Rubber | Walls::Spring);
        g[p].ai_method = Some(if bouncy { POOLSHARK } else { SPOILER });
    }
    aim_as_method(g, p);
}

/// `chooser_after_shot` (2132:00f0)
pub fn chooser_after_shot(g: &mut Game, p: PlayerId) {
    after_shot_as_method(g, p);
}
