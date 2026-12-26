//! Circles and discs for shields and blasts (`disc.c`, segment 4c70): the same as `uidisc.rs`, but with wrap-around walls.
//!
//! The function for each point is an argument here, not a variable. `disc_put_pixel` (4c70:000a) was only for
//! `draw_ring_colored` (4c70:02f3) and `draw_disc_colored` (4c70:031f), which have no caller.

use crate::choices::Walls;
use crate::environment::draw_dirt_pixel;
use crate::exe::Exe;
use crate::exe::addresses::disc as at;
use crate::platform::clock::Work;
use crate::platform::x87::{X87, x87};
use crate::state::Game;
use crate::uidisc::{scale_offset, walk_octant};

pub struct State {
    pub distance_wrapped: bool,
    pub disc_ring_low: i16,
    pub disc_ring_high: i16,
    pub disc_center_x: i16,
    pub disc_center_y: i16,
    pub disc_color: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            distance_wrapped: exe.get(&at::G_DISTANCE_WRAPPED) != 0,
            disc_ring_low: 0,
            disc_ring_high: 0,
            disc_center_x: 0,
            disc_center_y: 0,
            disc_color: 0,
        }
    }
}

/// `distance_squared` (4c70:002b). The flag that stops the recursion is never cleared here, so the shorter way round
/// the edge is only tried once.
pub fn distance_squared(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> X87 {
    // blasts can lie far outside of the field, where 16-bit integers wrap in the original
    let mut dx = x2.wrapping_sub(x1).wrapping_abs();
    let mut dy = y2.wrapping_sub(y1).wrapping_abs();
    let c = &g.gfxvars;
    let unscaled = |d: i16, scale: u16| (x87(i32::from(d) << 16) / x87(scale)).trunc_to_i16();
    if c.aspect_scale_x != 0 {
        dx = unscaled(dx, c.aspect_scale_x);
    } else if c.aspect_scale_y != 0 {
        dy = unscaled(dy, c.aspect_scale_y);
    }
    let width = c.field_right - c.field_left;
    let d = f64::from(x87(dx) * x87(dx) + x87(dy) * x87(dy));
    if g.game.wall_type == Walls::Wrap && !g.disc.distance_wrapped {
        g.disc.distance_wrapped = true;
        let d2 = f64::from(if x1 < x2 {
            distance_squared(g, width.wrapping_add(x1), y1, x2, y2)
        } else {
            distance_squared(g, x1, y1, width.wrapping_add(x2), y2)
        });
        if d2 < d {
            return x87(d2);
        }
    }
    x87(d)
}

/// `ring_point` (4c70:015c)
fn ring_point(g: &mut Game, dx: i16, dy: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    let (mut x, y) = disc_offset_to_screen(g, dx, dy);
    let c = &g.gfxvars;
    if y < c.field_top || y > c.field_bottom {
        return;
    }
    if x < c.field_left || x > c.field_right {
        if !g.game.walls_wrap {
            return;
        }
        x = wrap_x(g, x);
    }
    plot(g, x, y);
}

/// The place on the other side for a column outside of the field. The same expression is in many functions of the original.
#[must_use]
pub const fn wrap_x(g: &Game, x: i16) -> i16 {
    let c = &g.gfxvars;
    if x < c.field_left {
        c.field_right - (c.field_left - x - 1)
    } else if x > c.field_right {
        x - c.field_right + c.field_left - 1
    } else {
        x
    }
}

/// `ring_octants` (4c70:01ed)
fn ring_octants(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    for (dx, dy) in [(x, y), (-x, y), (x, -y), (-x, -y), (y, x), (-y, x), (y, -x), (-y, -x)] {
        ring_point(g, dx, dy, plot);
    }
}

/// `walk_ring` (4c70:026f): circle line
pub fn walk_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, mut plot: impl FnMut(&mut Game, i16, i16)) {
    (g.disc.disc_center_x, g.disc.disc_center_y) = (cx, cy);
    walk_octant(g, radius, |g, x, y| ring_octants(g, x, y, &mut plot));
}

/// `draw_disc_ring` (4c70:0590): a disc around an old one, whose colours are `low` to `high`. `disc_ring_rows` (4c70:054a) and
/// `disc_ring_row` (4c70:034c) do the same as the functions with a callback.
pub fn draw_disc_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, low: i16, high: i16, color: i16) {
    g.disc.disc_color = color;
    walk_disc_ring(g, cx, cy, radius, low, high, |g, x, y| {
        if color == 0x50 {
            draw_dirt_pixel(g, x, y);
        } else {
            g.put_pixel(x, y, color);
        }
    });
}

/// `disc_ring_row_fn` (4c70:061b): from both ends to the old disc
fn disc_ring_row_fn(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    let (mut right, _) = disc_offset_to_screen(g, x, y);
    let (mut left, sy) = disc_offset_to_screen(g, -x, y);
    let c = &g.gfxvars;
    let (field_left, field_right) = (c.field_left, c.field_right);
    if sy < c.field_top || sy > c.field_bottom {
        return;
    }
    // false at the old disc
    let mut outside = |g: &mut Game, x: i16| {
        let c = g.get_pixel(x, sy);
        let outside = c < g.disc.disc_ring_low || c > g.disc.disc_ring_high;
        if outside {
            plot(g, x, sy);
        }
        outside
    };
    if left < field_left {
        if g.game.walls_wrap {
            let _ = (wrap_x(g, left)..=field_right).all(|x| outside(g, x));
        }
        left = field_left;
        if left > right {
            return;
        }
    }
    if right > field_right {
        if g.game.walls_wrap {
            let _ = (field_left..=wrap_x(g, right)).rev().all(|x| outside(g, x));
        }
        right = field_right;
        if left > right {
            return;
        }
    }
    while left <= right && outside(g, left) {
        left += 1;
    }
    while right >= left && outside(g, right) {
        right -= 1;
    }
}

/// `disc_ring_rows_fn` (4c70:07b0): the 4 mirrored rows
fn disc_ring_rows_fn(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    for (dx, dy) in [(x, y), (x, -y), (y, x), (y, -x)] {
        disc_ring_row_fn(g, dx, dy, plot);
    }
}

/// `walk_disc_ring` (4c70:07f6)
pub fn walk_disc_ring(
    g: &mut Game,
    cx: i16,
    cy: i16,
    radius: i16,
    low: i16,
    high: i16,
    mut plot: impl FnMut(&mut Game, i16, i16),
) {
    (g.disc.disc_center_x, g.disc.disc_center_y) = (cx, cy);
    (g.disc.disc_ring_low, g.disc.disc_ring_high) = (low, high);
    walk_octant(g, radius, |g, x, y| disc_ring_rows_fn(g, x, y, &mut plot));
}

/// `disc_row_fn` (4c70:0886): every pixel of a row
fn disc_row_fn(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    let (right, _) = disc_offset_to_screen(g, x, y);
    let (left, sy) = disc_offset_to_screen(g, -x, y);
    let c = &g.gfxvars;
    let (field_left, field_right) = (c.field_left, c.field_right);
    if sy < c.field_top || sy > c.field_bottom {
        return;
    }
    if left < field_left {
        if g.game.walls_wrap {
            for x in wrap_x(g, left)..=field_right {
                plot(g, x, sy);
            }
        }
        if field_left > right {
            return;
        }
    }
    if right > field_right && g.game.walls_wrap {
        for x in (field_left..=wrap_x(g, right)).rev() {
            plot(g, x, sy);
        }
    }
    for x in left.max(field_left)..=right.min(field_right) {
        plot(g, x, sy);
    }
}

/// `disc_rows_fn` (4c70:0984): the 4 mirrored rows
fn disc_rows_fn(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    for (dx, dy) in [(x, y), (x, -y), (y, x), (y, -x)] {
        disc_row_fn(g, dx, dy, plot);
    }
}

/// `walk_disc` (4c70:09ca): every pixel of a disc, some more than once
pub fn walk_disc(g: &mut Game, cx: i16, cy: i16, radius: i16, mut plot: impl FnMut(&mut Game, i16, i16)) {
    (g.disc.disc_center_x, g.disc.disc_center_y) = (cx, cy);
    walk_octant(g, radius, |g, x, y| disc_rows_fn(g, x, y, &mut plot));
}

/// `disc_offset_to_screen` (4c70:0a4e)
fn disc_offset_to_screen(g: &mut Game, dx: i16, dy: i16) -> (i16, i16) {
    g.spend(Work::DiscPoint);
    let (x, y) = scale_offset(g, dx, dy);
    (x + g.disc.disc_center_x, y + g.disc.disc_center_y)
}
