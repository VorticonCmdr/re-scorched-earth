//! Circles and discs that look round in each mode (`uidisc.c`, segment 4dcc).
//!
//! The functions for rings around a disc (4dcc:038d to 4dcc:06fb) and `ui_distance_squared` (4dcc:0157) have no caller.

use crate::platform::num::{low_word, unsigned};
use crate::platform::x87::x87;
use crate::state::Game;

#[derive(Default)]
pub struct State {
    pub ui_center_x: i16,
    pub ui_center_y: i16,
}

/// `set_pixel_aspect` (4dcc:0019)
pub fn set_pixel_aspect(g: &mut Game, aspect: f64) {
    let c = &mut g.gfxvars;
    c.pixel_aspect = aspect;
    (c.aspect_scale_x, c.aspect_scale_y) = (0, 0);
    let aspect = aspect.abs();
    let word = |v| unsigned(low_word(v));
    if aspect > 1.0 {
        c.aspect_scale_y = word((x87(65536.0) / x87(aspect)).trunc());
    } else if aspect < 1.0 {
        c.aspect_scale_x = word((x87(65536.0) * x87(aspect)).trunc());
    }
}

/// `offset_to_screen` (4dcc:00a1): point plus offset
pub fn offset_to_screen(g: &mut Game, cx: i16, cy: i16, dx: i16, dy: i16) -> (i16, i16) {
    (g.uidisc.ui_center_x, g.uidisc.ui_center_y) = (cx, cy);
    ui_offset_to_screen(g, dx, dy)
}

/// An offset in pixels of this mode: `ui_offset_to_screen` (4dcc:00ce) and `disc_offset_to_screen` add different centres.
pub fn scale_offset(g: &Game, dx: i16, dy: i16) -> (i16, i16) {
    let scaled = |d: i16, scale: u16| if scale == 0 { d } else { low_word((i64::from(d) * i64::from(scale)) >> 16) };
    let c = &g.gfxvars;
    let scale_y = if c.aspect_scale_x == 0 { c.aspect_scale_y } else { 0 };
    (scaled(dx, c.aspect_scale_x), scaled(dy, scale_y))
}

/// `ui_offset_to_screen` (4dcc:00ce)
fn ui_offset_to_screen(g: &Game, dx: i16, dy: i16) -> (i16, i16) {
    let (x, y) = scale_offset(g, dx, dy);
    (x + g.uidisc.ui_center_x, y + g.uidisc.ui_center_y)
}

/// `ui_ring_point` (4dcc:0206)
fn ui_ring_point(g: &mut Game, dx: i16, dy: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    let (x, y) = ui_offset_to_screen(g, dx, dy);
    let c = &g.gfxvars;
    if (c.field_top..=c.field_bottom).contains(&y) && (c.field_left..=c.field_right).contains(&x) {
        plot(g, x, y);
    }
}

/// `ui_ring_octants` (4dcc:025a)
fn ui_ring_octants(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    for (dx, dy) in [(x, y), (-x, y), (x, -y), (-x, -y), (y, x), (-y, x), (y, -x), (-y, -x)] {
        ui_ring_point(g, dx, dy, plot);
    }
}

/// The steps along an eighth of a circle that all rings and discs share.
pub fn walk_octant(g: &mut Game, radius: i16, mut part: impl FnMut(&mut Game, i16, i16)) {
    let (mut x, mut y, mut d) = (0, radius * 2, 0);
    while x <= y {
        if x & 1 == 0 {
            part(g, x >> 1, (y + 1) >> 1);
        }
        d += x * 2 + 1;
        x += 1;
        if d > 0 {
            d -= y * 2 - 1;
            y -= 1;
        }
    }
    part(g, x >> 1, (y + 1) >> 1);
}

/// `ui_walk_ring` (4dcc:02d1): circle line
pub fn ui_walk_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, mut plot: impl FnMut(&mut Game, i16, i16)) {
    (g.uidisc.ui_center_x, g.uidisc.ui_center_y) = (cx, cy);
    walk_octant(g, radius, |g, x, y| ui_ring_octants(g, x, y, &mut plot));
}

/// `ui_draw_ring` (4dcc:034a)
pub fn ui_draw_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, color: i16) {
    ui_walk_ring(g, cx, cy, radius, |g, x, y| g.put_pixel(x, y, color));
}

/// `ui_draw_disc` (4dcc:036b)
pub fn ui_draw_disc(g: &mut Game, cx: i16, cy: i16, radius: i16, color: i16) {
    ui_walk_disc(g, cx, cy, radius, |g, x, y| g.put_pixel(x, y, color));
}

/// `ui_disc_row_fn` (4dcc:06fc): every pixel of a row
fn ui_disc_row_fn(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    let (right, sy) = ui_offset_to_screen(g, x, y);
    let (left, _) = ui_offset_to_screen(g, -x, y);
    let c = &g.gfxvars;
    if (c.field_top..=c.field_bottom).contains(&sy) {
        for x in left.max(c.field_left)..=right.min(c.field_right) {
            plot(g, x, sy);
        }
    }
}

/// `ui_disc_rows_fn` (4dcc:0798): the 4 mirrored rows
fn ui_disc_rows_fn(g: &mut Game, x: i16, y: i16, plot: &mut impl FnMut(&mut Game, i16, i16)) {
    for (dx, dy) in [(x, y), (x, -y), (y, x), (y, -x)] {
        ui_disc_row_fn(g, dx, dy, plot);
    }
}

/// `ui_walk_disc` (4dcc:07d3): every pixel of a disc, some more than once
pub fn ui_walk_disc(g: &mut Game, cx: i16, cy: i16, radius: i16, mut plot: impl FnMut(&mut Game, i16, i16)) {
    (g.uidisc.ui_center_x, g.uidisc.ui_center_y) = (cx, cy);
    walk_octant(g, radius, |g, x, y| ui_disc_rows_fn(g, x, y, &mut plot));
}
