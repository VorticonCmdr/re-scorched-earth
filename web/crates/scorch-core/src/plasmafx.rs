//! `plasmafx.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub plasma_box_x0: i16,
    pub plasma_box_y0: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { plasma_box_x0: 0, plasma_box_y0: 0 }
    }
}

/// `plasma_fire` (3770:0009): ask how many batteries (0..10) to spend, then detonate. With no batteries it just
/// fires a minimum-radius blast. The dialog is a toolkit event loop; the selected count scales the radius from min
/// to max.
pub fn plasma_fire(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `plasma_draw_pixel` (3770:02fd): draw-disc callback -- a textured blast pixel (texture byte + colour base 200),
/// skipping the shooter's own tank and any dirt-coloured pixel (0x50..0x68).
pub fn plasma_draw_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `plasma_flat_pixel` (3770:0385): the same, in plain colour 200, without texture.
pub fn plasma_flat_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `plasma_erase_pixel` (3770:03eb): erase-disc callback -- turn a plasma pixel (colour 200 and up) back into sky.
pub fn plasma_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `plasma_explode` (3770:041d): grow a plasma ball out to `radius`, play the sound and palette-fade animation,
/// erase it, then damage every living tank in range (80 + up to 100 scaled by distance, capped at 110), sparing the
/// shooter.
pub fn plasma_explode(g: &mut Game, x: i16, y: i16, radius: i16) {
    todo!()
}
