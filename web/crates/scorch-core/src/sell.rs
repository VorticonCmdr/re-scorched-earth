//! `sell.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::sell as at;
use crate::player::PlayerId;
use crate::state::Game;

pub struct State {
    pub sell_factor: f64,
    pub sell_qty_index: i16,
    pub sell_quantity: i16,
    pub sell_done: bool,
    pub sell_qty_ctrl: i16,
    pub sell_price_ctrl: i16,
    pub sell_item: i16,
    pub sell_player: PlayerId,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            sell_factor: exe.get(&at::G_SELL_FACTOR),
            sell_qty_index: 0,
            sell_quantity: 0,
            sell_done: false,
            sell_qty_ctrl: 0,
            sell_price_ctrl: 0,
            sell_item: 0,
            sell_player: PlayerId::new(0),
        }
    }
}

/// `sell_offer` (40f5:0005): cash the player is offered for the sell panel's lot.
pub fn sell_offer(g: &mut Game) -> i32 {
    todo!()
}

/// `sell_draw_offer` (40f5:0070): format and centre the current cash offer in the sell panel.
pub fn sell_draw_offer(g: &mut Game, dlg: DialogId) {
    todo!()
}

/// `sell_dialog_draw` (40f5:0110): paint the sell panel -- two raised-edge lines under the selected item, the item-
/// name labels, then the cash offer.
pub fn sell_dialog_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `sell_quantity_changed` (40f5:023f): if the amount spinner moved, repaint the offer with the new quantity.
pub fn sell_quantity_changed(g: &mut Game, dlg: DialogId) -> bool {
    todo!()
}

/// `sell_accept` (40f5:02bc): remove the lot from inventory, pay the player, and close the panel.
pub fn sell_accept(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `sell_dialog_key` (40f5:0303): left/right arrow on the amount spinner steps the quantity.
pub fn sell_dialog_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `sell_item_dialog`
pub fn sell_item_dialog(g: &mut Game, player: PlayerId, item: i16) {
    todo!()
}
