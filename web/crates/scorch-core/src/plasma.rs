//! `plasma.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub plasma_texture: Table<u8>,
    pub pd_x0: i16,
    pub pd_y0: i16,
    pub pd_x1: i16,
    pub pd_y1: i16,
    pub pd_w: i16,
    pub pd_h: i16,
    pub pd_color: i16,
    pub pd_range: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            plasma_texture: Table::default(),
            pd_x0: 0,
            pd_y0: 0,
            pd_x1: 0,
            pd_y1: 0,
            pd_w: 0,
            pd_h: 0,
            pd_color: 0,
            pd_range: 0,
        }
    }
}

/// `make_plasma_disc` (3869:0008)
pub fn make_plasma_disc(g: &mut Game, x: i16, y: i16, r: i16, range: i16) -> Table<u8> {
    todo!()
}

/// `make_plasma_texture` (3869:0081): random corners, then subdivide. Returns 0 if the texture is over 64K or there
/// is no memory.
pub fn make_plasma_texture(g: &mut Game, w: i16, h: i16, range: i16) -> Table<u8> {
    todo!()
}

/// `plasma_disc_pixel` (3869:01a0): walk_disc callback
pub fn plasma_disc_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `draw_plasma_disc` (3869:01e5)
pub fn draw_plasma_disc(g: &mut Game, x: i16, y: i16, r: i16, color: i16, texture: &Table<u8>) {
    todo!()
}

/// `plasma_subdivide` (3869:0266): edge middles, centre, then the four quarters
pub fn plasma_subdivide(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `plasma_edge_middle` (3869:03c1): average of the ends, plus or minus up to the length of the edge; points
/// already set are left alone.
pub fn plasma_edge_middle(g: &mut Game, x1: i16, y1: i16, mx: i16, my: i16, x2: i16, y2: i16) {
    todo!()
}
