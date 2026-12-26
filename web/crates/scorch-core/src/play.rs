//! `play.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

/// A part of the status line that a mouse click changes.
#[derive(Clone, Copy, Debug, Default)]
pub struct ClickArea {
    pub x1: i16,
    pub y1: i16,
    pub x2: i16,
    pub y2: i16,
    /// scan codes
    pub left_key: i16,
    pub right_key: i16,
}

pub struct State {
    pub status_areas: Table<ClickArea>,
    pub status_x: Table<i16>,
    pub status2_x: Table<i16>,
    pub status_click_areas: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            status_areas: Table::new(11),
            status_x: Table::new(10),
            status2_x: Table::new(20),
            status_click_areas: 0,
        }
    }
}

/// `human_turn` (38b5:0000)
pub fn human_turn(g: &mut Game) {
    todo!()
}

/// `layout_status_simultaneous` (38b5:067b)
pub fn layout_status_simultaneous(g: &mut Game) {
    todo!()
}

/// `draw_status_simultaneous` (38b5:0734)
pub fn draw_status_simultaneous(g: &mut Game) {
    todo!()
}

/// `layout_status_bar` (38b5:096e)
pub fn layout_status_bar(g: &mut Game) {
    todo!()
}

/// `draw_player_status` (38b5:0c62)
pub fn draw_player_status(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `apply_guidance` (38b5:0fe1)
pub fn apply_guidance(g: &mut Game) {
    todo!()
}

/// `fire_weapon` (38b5:1102)
pub fn fire_weapon(g: &mut Game) {
    todo!()
}

/// `status_draw_weapon` (38b5:1298)
pub fn status_draw_weapon(g: &mut Game) {
    todo!()
}

/// `cycle_weapon` (38b5:13c0)
pub fn cycle_weapon(g: &mut Game, step: i16) {
    todo!()
}

/// `select_weapon` (38b5:145b)
pub fn select_weapon(g: &mut Game, item: i16) {
    todo!()
}

/// `cycle_shield` (38b5:1505)
pub fn cycle_shield(g: &mut Game) {
    todo!()
}

/// `cycle_guidance` (38b5:15a0)
pub fn cycle_guidance(g: &mut Game) {
    todo!()
}
