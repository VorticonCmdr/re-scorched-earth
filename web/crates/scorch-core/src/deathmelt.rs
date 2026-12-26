//! `deathmelt.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::player::PlayerId;
use crate::state::Game;

/// `melt_pixel` (352c:0003): if (x,y) holds a dirt or tank pixel (anything not sky, i.e. colour <= 0x69), recolour
/// it to one of the five glowing colours 0xaa..0xae.
pub fn melt_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `melt_remove_dirt` (352c:0047): clear a short horizontal run of dirt pixels on row y starting from column x. n =
/// random_below(9) - 4 is the run length; bug: when n is negative the loop runs zero times, so dirt only ever melts
/// to the right.
pub fn melt_remove_dirt(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `death_melt` (352c:00c9): the "sink into glowing ground" death effect. Builds a glowing-ember palette ramp from
/// the dirt colour, drops a light beam, sinks the tank one row at a time while scattering ember pixels, then
/// showers falling sparks with a rising tone, and finally restores the sky.
pub fn death_melt(g: &mut Game, p: PlayerId) {
    todo!()
}
