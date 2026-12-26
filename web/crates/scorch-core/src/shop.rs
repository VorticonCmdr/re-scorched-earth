//! `shop.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::bigint::BigInt;
use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::shop as at;
use crate::platform::x87::X87;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub shop_redraw_arrows: bool,
    pub shop_animation: i16,
    pub shop_header_new: bool,
    pub shop_bars_new: bool,
    pub shop_up_button: i16,
    pub shop_down_button: i16,
    pub shop_slider: i16,
    pub shop_category: i16,
    pub shop_cursor: i16,
    pub shop_player: PlayerId,
    pub shop_can_scroll: bool,
    pub shop_rows: i16,
    pub shop_item_count: i16,
    pub shop_first_item: i16,
    pub shop_last_item: i16,
    pub shop_row: Table<[i16; 2]>,
    pub shop_slider_stops: Table<i16>,
    pub shop_items: Table<i16>,
    pub max_cash: BigInt,
    pub max_interest: BigInt,
    pub bar_cash_text_x: i16,
    pub bar_cash_x: i16,
    pub bar_interest_text_x: i16,
    pub bar_interest_x: i16,
    pub head_name_x: i16,
    pub head_cash_text_x: i16,
    pub head_cash_x: i16,
    pub head_rounds_x: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            shop_redraw_arrows: exe.get(&at::G_SHOP_REDRAW_ARROWS) != 0,
            shop_animation: exe.get(&at::G_SHOP_ANIMATION),
            shop_header_new: exe.get(&at::G_SHOP_HEADER_NEW) != 0,
            shop_bars_new: exe.get(&at::G_SHOP_BARS_NEW) != 0,
            shop_up_button: 0,
            shop_down_button: 0,
            shop_slider: 0,
            shop_category: 0,
            shop_cursor: 0,
            shop_player: PlayerId::new(0),
            shop_can_scroll: false,
            shop_rows: 0,
            shop_item_count: 0,
            shop_first_item: 0,
            shop_last_item: 0,
            shop_row: Table::new(55),
            shop_slider_stops: Table::new(4),
            shop_items: Table::new(100),
            max_cash: BigInt::default(),
            max_interest: BigInt::default(),
            bar_cash_text_x: 0,
            bar_cash_x: 0,
            bar_interest_text_x: 0,
            bar_interest_x: 0,
            head_name_x: 0,
            head_cash_text_x: 0,
            head_cash_x: 0,
            head_rounds_x: 0,
        }
    }
}

/// `shop_draw_cursor` (1dbc:0002)
pub fn shop_draw_cursor(g: &mut Game, n: i16) {
    todo!()
}

/// `double_power_int` (1dbc:00cd)
pub fn double_power_int(g: &mut Game, base: f64, n: i16) -> X87 {
    todo!()
}

/// `auto_defense_price` (1dbc:0105)
pub fn auto_defense_price(g: &mut Game) -> i32 {
    todo!()
}

/// `run_shopping_phase` (1dbc:01ca)
pub fn run_shopping_phase(g: &mut Game, order: &[i16]) {
    todo!()
}

/// `run_first_shopping` (1dbc:0306)
pub fn run_first_shopping(g: &mut Game) {
    todo!()
}

/// `buy_item` (1dbc:0364)
pub fn buy_item(g: &mut Game, p: PlayerId, item: i16) {
    todo!()
}

/// `shop_draw_cash` (1dbc:05f0)
pub fn shop_draw_cash(g: &mut Game) {
    todo!()
}

/// `shop_move_cursor` (1dbc:069c)
pub fn shop_move_cursor(g: &mut Game, from: i16, to: i16) {
    todo!()
}

/// `shop_build_list` (1dbc:0704)
pub fn shop_build_list(g: &mut Game, category: i16, p: PlayerId) {
    todo!()
}

/// `shop_animate_palette` (1dbc:0874)
pub fn shop_animate_palette(g: &mut Game) -> bool {
    todo!()
}

/// `shop_update_button` (1dbc:0a38)
pub fn shop_update_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `shop_buy_key` (1dbc:0a7b)
pub fn shop_buy_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `shop_inventory_button` (1dbc:0bca)
pub fn shop_inventory_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `shop_noop_key` (1dbc:0d15)
pub fn shop_noop_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `shop_navigate` (1dbc:0d29)
pub fn shop_navigate(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `shop_draw_scroll_buttons` (1dbc:0f12)
pub fn shop_draw_scroll_buttons(g: &mut Game, w: DialogId) {
    todo!()
}

/// `shop_draw_dialog` (1dbc:124d)
pub fn shop_draw_dialog(g: &mut Game, w: DialogId) {
    todo!()
}

/// `shop_click_item` (1dbc:132c)
pub fn shop_click_item(g: &mut Game, w: DialogId, x: i16, y: i16) -> Outcome {
    todo!()
}

/// `shop_can_scroll` (1dbc:1521)
pub fn shop_can_scroll(g: &mut Game) -> bool {
    todo!()
}

/// `shop_create_dialog` (1dbc:1536)
pub fn shop_create_dialog(g: &mut Game) -> DialogId {
    todo!()
}

/// `shop_category_changed` (1dbc:18f2)
pub fn shop_category_changed(g: &mut Game, w: DialogId) -> Outcome {
    todo!()
}

/// `shop_init_header_columns` (1dbc:19e1)
pub fn shop_init_header_columns(g: &mut Game) {
    todo!()
}

/// `human_shopping` (1dbc:1aa8)
pub fn human_shopping(g: &mut Game, p: PlayerId, again: bool) {
    todo!()
}

/// `shop_refresh_list` (1dbc:1f3d)
pub fn shop_refresh_list(g: &mut Game, w: DialogId) {
    todo!()
}

/// `shop_count_unaffordable` (1dbc:1f9e)
pub fn shop_count_unaffordable(g: &mut Game, row: i16) -> (i16, i16, i16) {
    todo!()
}

/// `shop_remove_unaffordable` (1dbc:20d0)
pub fn shop_remove_unaffordable(g: &mut Game, row: i16) -> i16 {
    todo!()
}

/// `shop_draw_rows` (1dbc:2266)
pub fn shop_draw_rows(g: &mut Game, from: i16) {
    todo!()
}

/// `shop_erase_rows` (1dbc:23f0)
pub fn shop_erase_rows(g: &mut Game, row: i16) {
    todo!()
}

/// `shop_draw_status_bar` (1dbc:24ba)
pub fn shop_draw_status_bar(g: &mut Game) {
    todo!()
}

/// `shop_draw_cash_bar` (1dbc:277a)
pub fn shop_draw_cash_bar(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `shop_draw_interest_bar` (1dbc:2938)
pub fn shop_draw_interest_bar(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `shop_update_cash_bars` (1dbc:2aee)
pub fn shop_update_cash_bars(g: &mut Game, p: PlayerId) {
    todo!()
}
