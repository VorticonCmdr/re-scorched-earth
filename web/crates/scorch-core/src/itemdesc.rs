//! The box with the name of an item (`itemdesc.c`, segment 2ff4).

use crate::dialog::{
    DialogId, OK, Outcome, dialog_add_button, dialog_add_key, dialog_add_label, dialog_center_on_screen,
    dialog_center_widget, dialog_create, dialog_destroy, dialog_fit_size, dialog_run, draw_title_line,
};
use crate::exe::Exe;
use crate::exe::addresses::messages::{G_MSG_DESCRIPTION, G_MSG_DONE};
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
fn item_description_draw(g: &mut Game, w: DialogId) {
    draw_title_line(g, w, g.itemdesc.item_sel);
}

/// `item_description_done` (2ff4:0098): the Done button's action -- close the window.
fn item_description_done(_: &mut Game, _: DialogId, _: i16) -> Outcome {
    Outcome::Close
}

/// `show_item_description` (2ff4:00ad): open the "Description" window for an inventory item -- just its name and a
/// Done button. The original does not use `ctx`.
pub fn show_item_description(g: &mut Game, _ctx: &[u8], item: i16) {
    let w = dialog_create(g, 0, 0, 0, 0);
    g[w].on_draw = Some(item_description_draw);
    let title = dialog_add_label(g, w, 20, 5, g.exe.pointed(&G_MSG_DESCRIPTION), OK);
    g.itemdesc.item_sel = title;
    let name = dialog_add_label(g, w, 10, 23, g.items.weapons[item].name, OK);
    let done = dialog_add_button(g, w, 10, 85, -1, -1, g.exe.pointed(&G_MSG_DONE), OK, 0, item_description_done);
    dialog_add_key(g, w, 13, OK, done, item_description_done);
    dialog_fit_size(g, w, 10);
    dialog_center_on_screen(g, w);
    for i in [title, name, done] {
        dialog_center_widget(g, w, i);
    }
    dialog_run(g, w, true);
    dialog_destroy(g, w);
}
