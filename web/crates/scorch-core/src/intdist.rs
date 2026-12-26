//! `intdist.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::exe::Exe;
use crate::exe::addresses::intdist as at;
use crate::player::PlayerId;
use crate::state::Game;

pub struct State {
    pub id_win_x: i16,
    pub identified_player: Option<PlayerId>,
    pub id_win_y: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { id_win_x: exe.get(&at::G_ID_WIN_X), identified_player: None, id_win_y: 0 }
    }
}

/// `int_distance` (2fa0:000f): rounded down; 0 when the points coincide.
pub fn int_distance(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> i16 {
    todo!()
}

/// `nearest_tank` (2fa0:0091): the living player nearest to (x,y) but closer than maxdist, or null.
pub fn nearest_tank(g: &mut Game, x: i16, y: i16, maxdist: i16) -> Option<PlayerId> {
    todo!()
}

/// `identify_tank_draw` (2fa0:0123): name bar, tank, energy, score, type, team
pub fn identify_tank_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `identify_tank` (2fa0:041d): the Identify Tank panel for the tank nearest (x,y); remembers where the player
/// dragged it.
pub fn identify_tank(g: &mut Game, x: i16, y: i16) {
    todo!()
}
