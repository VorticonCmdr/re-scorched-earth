//! `fuzzyblast.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub blast_xmin: i16,
    pub blast_ymin: i16,
    pub blast_xmax: i16,
    pub blast_ymax: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { blast_xmin: 0, blast_ymin: 0, blast_xmax: 0, blast_ymax: 0 }
    }
}

/// `fuzzy_blast_disc`: 0xeef8 (x,y)->colour
pub fn fuzzy_blast_disc(g: &mut Game, x: i16, y: i16, r: i16) {
    todo!()
}

/// `fuzzy_blast_erase` (4451:00f5): erase one fuzzy pixel at (blast origin + x, y), wrapping the x coordinate
/// across the field edges when wrap mode is on.
pub fn fuzzy_blast_erase(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `fuzzy_blast_death` (4451:016f): the big death cloud. Set the grey ramp palette, draw the core disc, then
/// scatter smaller discs around it at random polar offsets, expand and clamp the blast box, and sweep it erasing.
pub fn fuzzy_blast_death(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `fuzzy_blast_damage` (4451:0365): like fuzzy_blast_death but sized by r and it also damages every living tank
/// within r of the centre (linear falloff).
pub fn fuzzy_blast_damage(g: &mut Game, x: i16, y: i16, r: i16) {
    todo!()
}
