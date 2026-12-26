//! `disc.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::disc as at;
use crate::platform::x87::X87;
use crate::state::Game;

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

/// `disc_put_pixel` (4c70:000a): callback
pub fn disc_put_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `distance_squared` (4c70:002b): The flag that stops the recursion is never cleared here, so the shorter way
/// round the edge is only tried once
pub fn distance_squared(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> X87 {
    todo!()
}

/// `ring_point` (4c70:015c)
pub fn ring_point(g: &mut Game, dx: i16, dy: i16) {
    todo!()
}

/// `ring_octants` (4c70:01ed)
pub fn ring_octants(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `walk_ring` (4c70:026f): circle line
pub fn walk_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, plot: impl FnMut(&mut Game, i16, i16)) {
    todo!()
}

/// `draw_ring_colored` (4c70:02f3)
pub fn draw_ring_colored(g: &mut Game, cx: i16, cy: i16, radius: i16, color: i16) {
    todo!()
}

/// `draw_disc_colored` (4c70:031f)
pub fn draw_disc_colored(g: &mut Game, cx: i16, cy: i16, radius: i16, color: i16) {
    todo!()
}

/// `disc_ring_row` (4c70:034c): from both ends to the old disc
pub fn disc_ring_row(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `disc_ring_rows` (4c70:054a): the 4 mirrored rows
pub fn disc_ring_rows(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `draw_disc_ring` (4c70:0590)
pub fn draw_disc_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, low: i16, high: i16, color: i16) {
    todo!()
}

/// `disc_ring_row_fn` (4c70:061b): the same with a callback
pub fn disc_ring_row_fn(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `disc_ring_rows_fn` (4c70:07b0): the 4 mirrored rows
pub fn disc_ring_rows_fn(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `walk_disc_ring` (4c70:07f6)
pub fn walk_disc_ring(
    g: &mut Game,
    cx: i16,
    cy: i16,
    radius: i16,
    low: i16,
    high: i16,
    plot: impl FnMut(&mut Game, i16, i16),
) {
    todo!()
}

/// `disc_row_fn` (4c70:0886): every pixel of a row
pub fn disc_row_fn(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `disc_rows_fn` (4c70:0984): the 4 mirrored rows
pub fn disc_rows_fn(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `walk_disc` (4c70:09ca): every pixel of a disc, some more than once
pub fn walk_disc(g: &mut Game, cx: i16, cy: i16, radius: i16, plot: impl FnMut(&mut Game, i16, i16)) {
    todo!()
}

/// `disc_offset_to_screen` (4c70:0a4e)
pub fn disc_offset_to_screen(g: &mut Game, dx: i16, dy: i16) -> (i16, i16) {
    todo!()
}
