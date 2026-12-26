//! `itemdesc.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub item_sel: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { item_sel: 0 }
    }
}

/// `item_description_draw` (2ff4:0008): two separator lines below the title.
pub fn item_description_draw(g: &mut Game, dlg: DialogId) -> i16 {
    todo!()
}

/// `item_description_done` (2ff4:0098): the Done button's action -- close the window.
pub fn item_description_done(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `show_item_description` (2ff4:00ad): open the "Description" window for an inventory item -- just its name and a
/// Done button.
pub fn show_item_description(g: &mut Game, ctx: &[u8], item: i16) {
    todo!()
}
