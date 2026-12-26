//! What stands around a tank and in front of its barrel (`clearpath.c`, segment 2276), for the computer players.

use crate::drawtank::current_aim_angle;
use crate::exe::Exe;
use crate::platform::x87::{X87, x87};
use crate::player::PlayerId;
use crate::state::Game;
use crate::walkline::{Walk, walk_line};

pub struct State {
    /// 1 if something is in the way, else -1
    pub path_blocked: i16,
    pub path_count: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { path_blocked: 0, path_count: 0 }
    }
}

/// `clear_path_pixel` (2276:000d): counts sky.
fn clear_path_pixel(g: &mut Game, x: i16, y: i16) -> Walk {
    let c = &g.gfxvars;
    if x < c.field_left || x > c.field_right || y < c.field_top {
        return Walk::Stop;
    }
    if g.get_pixel(x, y) < 0x69 {
        g.clearpath.path_blocked = 1;
        return Walk::Stop;
    }
    g.clearpath.path_count += 1;
    Walk::On
}

/// `clear_path_length` (2276:005e): the free pixels before an obstacle
pub fn clear_path_length(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> Option<i16> {
    (g.clearpath.path_blocked, g.clearpath.path_count) = (-1, 0);
    walk_line(x1, y1, x2, y2, |x, y| clear_path_pixel(g, x, y));
    (g.clearpath.path_blocked != -1).then_some(g.clearpath.path_count)
}

/// `barrel_clear_distance` (2276:00a5): the same for 1000 pixels from the end of the barrel. That is a fault of the original:
/// it adds the sine to y, so it looks down.
pub fn barrel_clear_distance(g: &mut Game, p: PlayerId) -> Option<i16> {
    let degrees = current_aim_angle(g);
    let angle = f64::from(x87(degrees) * x87(0.017453293));
    let (x, y) = (g[p].barrel_x, g[p].barrel_y);
    let end = |v: X87, start: i16| (v * x87(1000.0) + x87(start)).trunc_to_i16();
    clear_path_length(g, x, y, end(X87::cos(angle), x), end(X87::sin(angle), y))
}

/// How many players that `counts` stand left and right of `p`, and the direction to most of them (1 or -1). A tie is up to
/// chance.
fn count_by_side(g: &mut Game, p: PlayerId, counts: impl Fn(&Game, PlayerId) -> bool) -> (i16, i16, i16) {
    let (mut left, mut right) = (0, 0);
    for q in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        if g[q].alive && counts(g, q) {
            if g[q].x < g[p].x {
                left += 1;
            } else {
                right += 1;
            }
        }
    }
    let direction = if left > right {
        -1
    } else if right > left || g.random.random_below(2) == 1 {
        1
    } else {
        -1
    };
    (left, right, direction)
}

/// `count_tanks_by_side` (2276:014e): living tanks left and right of p, and the side with more of them
pub fn count_tanks_by_side(g: &mut Game, p: PlayerId) -> (i16, i16, i16) {
    let own = g[p].index;
    count_by_side(g, p, |_, q| q.index() != own)
}

/// `count_enemies_by_side` (2276:01e7): the same without allied tanks
pub fn count_enemies_by_side(g: &mut Game, p: PlayerId) -> (i16, i16, i16) {
    count_by_side(g, p, |g, q| g[p].not_a_target[q.index()] == 0)
}

/// `barrel_is_clear` (2276:0286): the free distance, or `None` if the angle is above 85, the power below 150 or something
/// stands within 30 pixels
pub fn barrel_is_clear(g: &mut Game, p: PlayerId) -> Option<i16> {
    if g[p].angle > 85 || g[p].power < 150 {
        return None;
    }
    let distance = barrel_clear_distance(g, p);
    if distance.is_some_and(|d| d < 30) { None } else { Some(distance.unwrap_or(100)) }
}
