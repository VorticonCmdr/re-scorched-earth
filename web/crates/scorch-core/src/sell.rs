//! The window that sells an item (`sell.c`, segment 40f5).

use crate::cash::player_add_cash;
use crate::dialog::{
    DialogId, Enabled, Outcome, dialog_add_button, dialog_add_key, dialog_add_label, dialog_add_spinner, dialog_center,
    dialog_center_widget, dialog_close_action, dialog_create, dialog_destroy, dialog_fit_size, dialog_ok, dialog_run,
    dialog_spread_widgets, spinner_step,
};
use crate::digits::long_to_string_commas;
use crate::drawicon::draw_item_icon_shaded;
use crate::exe::Exe;
use crate::exe::addresses::messages as msg;
use crate::exe::addresses::sell as at;
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::shop::{shop_animate_palette, shop_draw_cash, shop_update_cash_bars};
use crate::state::Game;
use crate::strutil::print;

/// The values of the keys "up" and "down"
const MORE: i16 = -0x48;
const LESS: i16 = -0x50;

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
            sell_player: PlayerId::NOBODY,
        }
    }
}

/// `sell_offer` (40f5:0005): cash the player is offered for the sell panel's lot. Once the market was free, the lower
/// factor stays.
pub fn sell_offer(g: &mut Game) -> i32 {
    if g.game.cfg_free_market {
        g.sell.sell_factor = g.exe.get(&at::G_SELL_FACTOR_FREE);
    }
    let w = &g.items.weapons[g.sell.sell_item];
    let price = i32::from(g.sell.sell_quantity) * w.price;
    (x87(price) * x87(g.sell.sell_factor) / x87(w.bundle_size)).trunc_to_i32()
}

/// `sell_draw_offer` (40f5:0070): format and centre the current cash offer in the sell panel.
pub fn sell_draw_offer(g: &mut Game, dlg: DialogId) {
    let offer = long_to_string_commas(sell_offer(g));
    let dollars = format(g.exe.pointed(&msg::G_MSG_DOLLARS), &[(&offer).into()]);
    g.game.text_buffer2.clone_from(&dollars);
    let text = print(g, g.exe.text(&at::LIT_00), &[g.exe.pointed(&msg::G_MSG_OFFER).into(), (&dollars).into()]);
    let (x1, x2, y) = (g[dlg].x1, g[dlg].x2, g[dlg].y1);
    let x = (x2 - x1 - text_width(g, &text)) >> 1;
    draw_text(g, x1 + x, y + 0x44, &text);
}

/// `sell_dialog_draw` (40f5:0110): paint the sell panel -- two raised-edge lines under the selected item, the item-
/// name labels, then the cash offer.
pub fn sell_dialog_draw(g: &mut Game, w: DialogId) {
    let (x1, x2, y) = (g[w].x1, g[w].x2, g[w].y1);
    let line = y + g.widget(w, g.sell.sell_qty_ctrl).y2;
    g.hline(x1 + 5, x2 - 5, line + 2, g.gfxvars.color_light_edge);
    g.hline(x1 + 5, x2 - 5, line + 3, g.gfxvars.color_dark_edge);
    let name = g.widget(w, g.sell.sell_price_ctrl);
    let (left, right, top) = (name.x1 + x1 - 13, name.x2 + x1 + 2, y + name.y1);
    draw_item_icon_shaded(g, left, top, g.sell.sell_item);
    draw_item_icon_shaded(g, right, top, g.sell.sell_item);
    set_draw_color(g, g.gfxvars.color_text);
    sell_draw_offer(g, w);
}

/// `sell_quantity_changed` (40f5:023f): if the amount spinner moved, repaint the offer with the new quantity.
pub fn sell_quantity_changed(g: &mut Game, dlg: DialogId) -> Outcome {
    let quantity = x87(g.widget(dlg, g.sell.sell_qty_index).number).trunc_to_i16();
    if quantity != g.sell.sell_quantity {
        set_draw_color(g, g.gfxvars.color_panel);
        sell_draw_offer(g, dlg);
        g.sell.sell_quantity = quantity;
        set_draw_color(g, g.gfxvars.color_text);
        sell_draw_offer(g, dlg);
    }
    Outcome::Stay
}

/// `sell_accept` (40f5:02bc): remove the lot from inventory, pay the player, and close the panel.
pub fn sell_accept(g: &mut Game, _w: DialogId, _i: i16) -> Outcome {
    let (p, item) = (g.sell.sell_player, g.sell.sell_item);
    g[p].inventory[item] -= g.sell.sell_quantity;
    let offer = sell_offer(g);
    player_add_cash(g, p, offer);
    g.sell.sell_done = true;
    Outcome::Close
}

/// `sell_dialog_key` (40f5:0303): up/down arrow on the amount spinner steps the quantity.
pub fn sell_dialog_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    match g.widget(w, i).value {
        MORE => spinner_step(g, w, g.sell.sell_qty_index, 1),
        LESS => spinner_step(g, w, g.sell.sell_qty_index, -1),
        _ => {}
    }
    Outcome::Stay
}

/// `sell_item_dialog` (40f5:0350): build and run the modal Sell panel for one inventory item.
pub fn sell_item_dialog(g: &mut Game, player: PlayerId, item: i16) {
    g.sell.sell_item = item;
    g.sell.sell_player = player;
    g.sell.sell_done = false;
    g.sell.sell_quantity = 1;

    let w = dialog_create(g, 0, 0, 0, 0);
    g[w].on_idle = Some(shop_animate_palette);
    g[w].after_action = Some(sell_quantity_changed);
    g[w].on_draw = Some(sell_dialog_draw);
    let ok: Option<Enabled> = Some(dialog_ok);
    let title = dialog_add_label(g, w, 0x14, 5, g.exe.pointed(&msg::G_MSG_SELL_EQUIPMENT), ok);
    g.sell.sell_qty_ctrl = title;
    let name = dialog_add_label(g, w, 0xa, 0x17, g.items.weapons[item].name, ok);
    g.sell.sell_price_ctrl = name;
    let owned = g[player].inventory[item];
    let in_stock = g.exe.pointed(&msg::G_MSG_AMOUNT_IN_STOCK);
    let text = print(g, g.exe.text(&at::LIT_01), &[in_stock.into(), owned.into()]);
    let stock = dialog_add_label(g, w, 0xa, 0x26, &text, ok);
    let to_sell = g.exe.pointed(&msg::G_MSG_QUANTITY_TO_SELL);
    let quantity = dialog_add_spinner(g, w, 0xa, 0x35, to_sell, ok, 1.0, 1.0, owned.into(), 1.0, 0);
    g.sell.sell_qty_index = quantity;
    let accept = dialog_add_button(g, w, 0xa, 0x55, -1, -1, g.exe.pointed(&msg::G_MSG_ACCEPT), ok, 0, sell_accept);
    let (x, reject) = (g.widget(w, accept).x1 + 0xa, g.exe.pointed(&msg::G_MSG_REJECT));
    let reject = dialog_add_button(g, w, x, 0x55, -1, -1, reject, ok, 0, dialog_close_action);
    dialog_add_key(g, w, 0x48, ok, MORE, sell_dialog_key);
    dialog_add_key(g, w, 0x50, ok, LESS, sell_dialog_key);
    dialog_fit_size(g, w, 0xa);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    for i in [title, stock, name, quantity] {
        dialog_center_widget(g, w, i);
    }
    dialog_spread_widgets(g, w, &[accept, reject]);
    dialog_run(g, w, true);
    dialog_destroy(g, w);

    if g.sell.sell_done {
        shop_draw_cash(g);
        shop_update_cash_bars(g, player);
        if g[player].inventory[g.game.item_parachute] <= 0 {
            g[player].parachute_ready = false;
        }
    }
}
