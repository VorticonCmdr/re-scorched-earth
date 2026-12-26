//! `tracer.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub blast_lo: i16,
    pub blast_hi: i16,
    pub tex_ox: i16,
    pub tex_oy: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { blast_lo: 0, blast_hi: 0, tex_ox: 0, tex_oy: 0 }
    }
}

/// `tracer_hit` (4d1e:0002): the Tracer's hit effect is only a sound.
pub fn tracer_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `missile_hit` (4d1e:0021): a direct missile hit -- damage the struck tank (shield-absorb or tank hit), then the
/// explosion. Mirrors funky_bomb_hit, but ends with a bare explode() call (dead leave;retf tail under -v).
pub fn missile_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `set_explosion_palette` (4d1e:00ae): a red->black ramp in palette slots 0xc8..0xef.
pub fn set_explosion_palette(g: &mut Game) {
    todo!()
}

/// `blast_erase_pixel` (4d1e:0118): if the pixel is in the explosion palette range, paint it sky.
pub fn blast_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `explode` (4d1e:015a): the generic explosion -- expanding colour rings, a flash/shrink phase for big blasts, the
/// sky-fill erase, then linear-falloff damage to every tank in range. size >= g_weapons(2).spread with a texture
/// loaded takes the nuke path instead.
pub fn explode(g: &mut Game, x: i16, y: i16, size: i16, flag: bool) {
    todo!()
}

/// `blast_texture_pixel` (4d1e:039f): paint one pixel of the nuke texture, offset into the explosion palette band
/// (+0xc8).
pub fn blast_texture_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `draw_nuke_blast` (4d1e:03e3): the nuclear explosion -- a textured fireball that grows, pulses, then erases back
/// to sky one palette band at a time.
pub fn draw_nuke_blast(g: &mut Game, x: i16, y: i16, size: i16) {
    todo!()
}
