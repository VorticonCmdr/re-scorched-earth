//! `drawtank.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::player::PlayerId;
use crate::state::Game;

pub struct State {
    pub shield_ring_color: i16,
    pub barrel_x: i16,
    pub barrel_y: i16,
    pub barrel_old_color: i16,
    pub barrel_color: i16,
    pub mag_shield_player: Option<PlayerId>,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            shield_ring_color: 0,
            barrel_x: 0,
            barrel_y: 0,
            barrel_old_color: 0,
            barrel_color: 0,
            mag_shield_player: None,
        }
    }
}

/// `draw_tank` (4912:0007)
pub fn draw_tank(g: &mut Game, p: PlayerId, with_barrel: bool, erase: bool) {
    todo!()
}

/// `shield_ring_erase_pixel` (4912:00f1): callback
pub fn shield_ring_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `shield_ring_draw_pixel` (4912:0126): callback, only over sky
pub fn shield_ring_draw_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `erase_tank` (4912:015d)
pub fn erase_tank(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `update_barrel` (4912:021f): 1 if the end of the barrel moved
pub fn update_barrel(g: &mut Game, p: PlayerId) -> bool {
    todo!()
}

/// `barrel_pixel` (4912:03ed): line callback; the last pixel is left out
pub fn barrel_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `draw_all_tanks` (4912:0465)
pub fn draw_all_tanks(g: &mut Game) {
    todo!()
}

/// `hit_tank` (4912:04b2): the current player gets the grudge
pub fn hit_tank(g: &mut Game, p: PlayerId, damage: i16, hurt: bool) {
    todo!()
}

/// `parachute_pixel` (4912:04b2): One pixel of the parachute: old_color 0x78 draws it, else it is erased.
pub fn parachute_pixel(g: &mut Game, x: i16, y: i16, color: i16, old_color: i16) {
    todo!()
}

/// `draw_parachute` (4912:0526)
pub fn draw_parachute(g: &mut Game, x: i16, y: i16, color: i16, old_color: i16) {
    todo!()
}

/// `draw_barrel_line` (4912:08d5)
pub fn draw_barrel_line(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, old_color: i16, color: i16) {
    todo!()
}

/// `draw_shield` (4912:091b)
pub fn draw_shield(g: &mut Game, p: PlayerId, erase: bool) {
    todo!()
}

/// `mag_shield_clip` (4912:095c): callback, only the part above the tank
pub fn mag_shield_clip(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `walk_shield_rings` (4912:09a9)
pub fn walk_shield_rings(g: &mut Game, p: PlayerId, plot: impl FnMut(&mut Game, i16, i16)) {
    todo!()
}

/// `current_aim_angle` (4912:0ad4): 0 to 180
pub fn current_aim_angle(g: &mut Game) -> i16 {
    todo!()
}

/// `draw_tank_at` (4912:0b04): for the team screens
pub fn draw_tank_at(g: &mut Game, tank: PlayerId, new_x: i16, new_y: i16, new_angle: i16, new_facing: i16) {
    todo!()
}
