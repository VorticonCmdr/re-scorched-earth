//! Small questions about shots in flight (`shotfall.c`, segment 4bac).

use crate::state::Game;

/// `is_shot_falling` (4bac:0000): the moment for warheads to split
pub fn is_shot_falling(g: &mut Game, i: i16) -> bool {
    g.projectiles.projectiles[i].motion.vy < 0.0
}

// is_shot_near_tank (4bac:003d) is not ported: nothing calls it.

/// `is_path_clear` (4bac:010c): looks along a row for the first pixel that is not sky. Dirt blocks, a tank does not.
fn is_path_clear(g: &mut Game, x: i16, target: i16, y: i16, dir: i16) -> bool {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let behind = if dir == 1 { target < x } else { target > x };
    if behind && !g.game.walls_wrap {
        return false;
    }
    let step = if dir == 1 { 1 } else { -1 };
    let mut at = x + step;
    while at != target {
        // at the edge it goes on at the other one, even if the walls do not wrap
        if step == 1 && at > right {
            at = left;
        } else if step == -1 && at < left {
            at = right;
        }
        let c = g.get_pixel(at, y);
        if c < 0x69 {
            return c < 0x50;
        }
        at += step;
    }
    true
}

/// `choose_horz_direction` (4bac:01b7): which way is shorter from a to b, 1 or -1. With walls that wrap the sign is
/// reversed.
fn choose_horz_direction(g: &Game, a: i16, b: i16) -> i16 {
    let sign = |right: bool| if right { 1 } else { -1 };
    if !g.game.walls_wrap {
        return sign(a >= b);
    }
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let d = a - b;
    if d < 0 { sign((right - b) + (a - left) >= -d) } else { sign((right - a) + (b - left) < d) }
}

/// `horz_guidance_start` (4bac:022c): the direction from which Horz Guidance pulls the shot at (x, y), or 0 if land is in the
/// way. A falling shot starts in any case.
pub fn horz_guidance_start(g: &mut Game, i: i16, x: i16, y: i16) -> i16 {
    let target = g.projectiles.projectiles[i].target_x;
    let falling = is_shot_falling(g, i);
    if !falling && x == target {
        return 1;
    }
    let dir = if falling || g.game.walls_wrap {
        choose_horz_direction(g, x, target)
    } else if x < target {
        -1
    } else {
        1
    };
    if (falling && !g.game.walls_wrap) || is_path_clear(g, x, target, y, dir) {
        return dir;
    }
    if g.game.walls_wrap && is_path_clear(g, x, target, y, -dir) {
        return -dir;
    }
    if falling { dir } else { 0 }
}
