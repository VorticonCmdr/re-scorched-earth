//! `flame.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::environment::Terrain;
use crate::exe::Exe;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub flame_color: i16,
    pub fractal: Table<f64>,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { flame_color: 0, fractal: Table::default() }
    }
}

/// `flame_pixel` (2d4f:0005): 0xcf60
pub fn flame_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `set_scorched_dirt_palette` (2d4f:0073): 5 dark shades of the dirt colour
pub fn set_scorched_dirt_palette(g: &mut Game) {
    todo!()
}

/// `set_flame_palette` (2d4f:00cc): 10 reds, 10 oranges, 10 yellows
pub fn set_flame_palette(g: &mut Game) {
    todo!()
}

/// `draw_flame` (2d4f:014e): one flame, wandering sideways as it rises
pub fn draw_flame(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `death_flames` (2d4f:0258): six flames, a flicker, then restore the sky
pub fn death_flames(g: &mut Game, tx: i16, ty: i16) {
    todo!()
}

/// `land_draw_fractal` (2d4f:043e): a height line of 2^n points, scaled to the width of the field
pub fn land_draw_fractal(g: &mut Game, land: Terrain, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `fractal_init` (2d4f:0645)
pub fn fractal_init(g: &mut Game, first: i16, last: i16, levels: i16, rough: f64, range: f64) {
    todo!()
}

/// `fractal_subdivide` (2d4f:071d)
pub fn fractal_subdivide(g: &mut Game, lo: i16, hi: i16, scale: f64, ratio: f64) {
    todo!()
}
