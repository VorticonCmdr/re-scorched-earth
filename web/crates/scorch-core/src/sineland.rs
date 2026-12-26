//! `sineland.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::sineland as at;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub wave_count: i16,
    pub wave_frequency: Table<f64>,
    pub wave_height: Table<f64>,
    pub wave_phase: Table<f64>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            wave_count: exe.get(&at::G_WAVE_COUNT),
            wave_frequency: Table::new(10),
            wave_height: Table::new(10),
            wave_phase: Table::new(10),
        }
    }
}

/// `sine_land_choose_waves` (2e50:0ee9): unused
pub fn sine_land_choose_waves(g: &mut Game, width: i16, height: i16) {
    todo!()
}

// class: CXXMethodDecl land_draw_sines 2e50:1037 [('left', 'int'), ('bottom', 'int'), ('right', 'int'), ('top', 'int')] -> void
