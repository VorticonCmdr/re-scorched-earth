//! `tankpanel.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::tankpanel as at;
use crate::savearea::SaveArea;
use crate::state::Game;

pub struct State {
    pub move_dirty: bool,
    pub panel_x: i16,
    pub saved_area: Option<SaveArea>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { move_dirty: exe.get(&at::G_MOVE_DIRTY) != 0, panel_x: 0, saved_area: None }
    }
}

/// `tank_move_panel`: 4571:0007 : (freq, dur)
pub fn tank_move_panel(g: &mut Game) {
    todo!()
}

/// `draw_move_arrow` (3667:02dc): from the tip (x,y) backwards; dir 1 = right
pub fn draw_move_arrow(g: &mut Game, x: i16, y: i16, dir: i16) {
    todo!()
}

/// `tank_move_step` (3667:0443): one pixel left or right, up to 3 up or down; returns 1 if the tank fell off a
/// ledge.
pub fn tank_move_step(g: &mut Game, dir: i16) -> bool {
    todo!()
}

/// `tank_settle_after_move` (3667:06d1): lower the tank until it rests on at least 4 pixels, with a click for each
/// step.
pub fn tank_settle_after_move(g: &mut Game) {
    todo!()
}
