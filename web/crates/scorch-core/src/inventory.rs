//! `inventory.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::inventory as at;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub inventory_columns: i16,
    pub inventory_items: Table<i16>,
    pub inventory_cursor_col: i16,
    pub inventory_cursor_row: i16,
    pub inventory_count: i16,
    pub inventory_player: PlayerId,
    pub inventory_mode: bool,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            inventory_columns: exe.get(&at::G_INVENTORY_COLUMNS),
            inventory_items: Table::new(100),
            inventory_cursor_col: 0,
            inventory_cursor_row: 0,
            inventory_count: 0,
            inventory_player: PlayerId::new(0),
            inventory_mode: false,
        }
    }
}

/// `inventory_draw` (4755:0001)
pub fn inventory_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `inventory_draw_cursor` (4755:01c6)
pub fn inventory_draw_cursor(g: &mut Game, w: DialogId, col: i16, row: i16, remove: bool) {
    todo!()
}

/// `inventory_key` (4755:0283): the value of a key is minus its code
pub fn inventory_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `inventory_panel` (4755:0395)
pub fn inventory_panel(g: &mut Game, p: PlayerId, mode: bool) {
    todo!()
}

/// `inventory_click` (4755:06b5)
pub fn inventory_click(g: &mut Game, w: DialogId, x: i16, y: i16) -> Outcome {
    todo!()
}

/// `inventory_use_item` (4755:07db): 2 = the window has to close
pub fn inventory_use_item(g: &mut Game, w: DialogId, cell: i16) -> i16 {
    todo!()
}
