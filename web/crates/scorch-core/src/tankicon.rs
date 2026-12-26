//! `tankicon.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::player::{Player, PlayerId};
use crate::state::Game;
use crate::table::Table;

/// A pixel of a tank, for effects that take it apart.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Pixel {
    pub x: i16,
    pub y: i16,
    pub color: i16,
}

pub struct State {
    pub barrel_pixels: Table<i16>,
    pub barrel_pixel_count: i16,
    pub x: bool,
    pub y: bool,
    pub color: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { barrel_pixels: Table::default(), barrel_pixel_count: 0, x: false, y: false, color: false }
    }
}

/// Sizes of a kind of tank
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct TankType {
    pub barrel_length: i16,
    pub turret_dx: i16,
    pub turret_dy: i16,
    pub half_width: i16,
    pub height: i16,
}

/// C: `g_tank_types[i]`
#[must_use]
pub fn tank_type(exe: &Exe, i: i16) -> TankType {
    todo!()
}

/// C: `g_tank_type_count`
#[must_use]
pub fn tank_type_count(exe: &Exe) -> i16 {
    todo!()
}

/// `draw_tank_icon` (49d4:0007)
pub fn draw_tank_icon(g: &mut Game, tank: &Player, x: i16, y: i16, color: i16) {
    todo!()
}

/// `tank_pixels_add_barrel` (49d4:0121): walk_line callback
pub fn tank_pixels_add_barrel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `tank_pixel_list` (49d4:0177): the pixels of a tank, barrel first, relative to its position. Room for 20 barrel
/// pixels; the caller frees the list.
pub fn tank_pixel_list(g: &mut Game, p: PlayerId) -> Vec<Pixel> {
    todo!()
}

/// `draw_tank_body` (49d4:0335)
pub fn draw_tank_body(g: &mut Game, p: PlayerId, erase: bool) {
    todo!()
}

/// `put_pixel_wrap` (49d4:037b): g_put_pixel with wrap-around walls
pub fn put_pixel_wrap(g: &mut Game, x: i16, y: i16, color: i16) {
    todo!()
}

/// `get_pixel_wrap` (49d4:03f3): 255 outside
pub fn get_pixel_wrap(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `draw_sky_pixel_wrap` (49d4:0463)
pub fn draw_sky_pixel_wrap(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `draw_tank_shape` (49d4:04d9): colour 0x78 erases
pub fn draw_tank_shape(g: &mut Game, shape: i16, color: i16, p: PlayerId) {
    todo!()
}

/// `outline_barrel_pixel` (49d4:05e7): walk_line callback; the 4 neighbours
pub fn outline_barrel_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `walk_tank_outline` (49d4:0636): fn for the 4 neighbours of every tank pixel
pub fn walk_tank_outline(g: &mut Game, p: PlayerId, plot: impl FnMut(&mut Game, i16, i16, i16)) {
    todo!()
}
