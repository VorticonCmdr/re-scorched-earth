//! `funky.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub funky_ends: Table<(i16, i16)>,
    pub funky_index: i16,
    pub funky_erasing: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { funky_ends: Table::new(10), funky_index: 0, funky_erasing: false }
    }
}

/// `funky_bomb_hit` (2dce:0000): a direct hit; if a tank was struck, either a shield-absorb effect (and stop) or a
/// tank hit, then the funky explosion. * BYTE-EXACT with -v (1 far-call-opt byte on funky_explode). The shield
/// branch copies g_hit_player to the local `p` first (enter 6, pushes the copy). Without -v BC4 puts a dead
/// leave;retf after the mid-function return.
pub fn funky_bomb_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `funky_side_blast` (2dce:008b): rings from the rim to the centre, then damage
pub fn funky_side_blast(g: &mut Game, x: i16, y: i16, color: i16, r: i16) {
    todo!()
}

/// `funky_explode` (2dce:01b4): 5-10 side blasts on the ground, spread around the impact (-1: anywhere) and joined
/// to it by trails; then a Baby Nuke blast.
pub fn funky_explode(g: &mut Game, x: i16, y: i16, spread: i16) {
    todo!()
}

/// `funky_bomb_trail` (2dce:05df): the curve of meteor_fly, in the draw colour; remembers where it hit something.
pub fn funky_bomb_trail(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, mx: i16, my: i16) {
    todo!()
}
