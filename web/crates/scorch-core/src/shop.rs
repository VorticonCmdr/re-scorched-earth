//! The shop between the rounds (`shop.cpp`, segment 1dbc).

use crate::bigint::BigInt;
use crate::cash::{pay_interest, player_add_cash, player_get_cash, player_get_interest};
use crate::computer::computer_buy;
use crate::dialog::{
    Dialog, DialogId, Outcome, dialog_add_button, dialog_add_click_area, dialog_add_key, dialog_add_slider,
    dialog_close_action, dialog_create, dialog_destroy, dialog_dim_others, dialog_ok, dialog_run,
    dialog_update_enabled,
};
use crate::digits::long_to_string_commas;
use crate::draw3d::draw_sunken_frame;
use crate::drawicon::{draw_item_icon_shaded, draw_small_icon, erase_item_icon};
use crate::exe::addresses::funky::G_FUNKY_COLORS;
use crate::exe::addresses::game::G_STATUS_Y;
use crate::exe::addresses::messages as msg;
use crate::exe::addresses::shop as at;
use crate::exe::{At, Exe, Text};
use crate::font::{draw_text, text_width};
use crate::initgfx::{draw_line, set_draw_color};
use crate::inventory::inventory_panel;
use crate::market::update_market;
use crate::palette::{palette_buffer_set, palette_write};
use crate::platform::num::{index, int};
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, tank_can_move};
use crate::pointer::{pointer_hide, pointer_show};
use crate::simround::draw_small_bar;
use crate::speaker::beep;
use crate::state::Game;
use crate::strutil::{print, print_dollars};
use crate::table::Table;
use crate::updatewin::show_update;

/// Most rows in one column
const MOST_ROWS: usize = 44;
/// More than that of one item nobody can carry.
const MOST: i16 = 99;

/// The keys and buttons of `shop_navigate`
const FIRST: i16 = -1;
const LAST: i16 = -2;
const PAGE_UP: i16 = -3;
const PAGE_DOWN: i16 = -4;
const UP: i16 = -5;
const DOWN: i16 = -6;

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
            shop_player: PlayerId::NOBODY,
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

fn status_y(g: &Game) -> i16 {
    g.exe.get(&G_STATUS_Y)
}

/// `shop_draw_cursor` (1dbc:0002)
pub fn shop_draw_cursor(g: &mut Game, n: i16) {
    // "Up" in an empty list puts the cursor in row -1. The original then takes the two variables before the table.
    let [x, y] = if n == -1 { [g.shop.shop_first_item, g.shop.shop_last_item] } else { g.shop.shop_row[n] };
    draw_line(g, x - 4, y + 6, x - 4, y + 6);
    draw_line(g, x - 5, y + 5, x - 5, y + 7);
    draw_line(g, x - 6, y + 4, x - 6, y + 8);
}

/// `double_power_int` (1dbc:00cd)
#[must_use]
pub fn double_power_int(base: f64, n: i16) -> X87 {
    x87((0..n).fold(1.0, |result, _| (x87(base) * x87(result)).into()))
}

/// `auto_defense_price` (1dbc:0105)
#[must_use]
pub fn auto_defense_price(g: &Game) -> i32 {
    let base = g.items.weapons[g.game.item_auto_defense].base_price;
    let rate = x87(g.game.cfg_interest_rate);
    if g.game.cfg_interest_rate == 0.0 {
        return base.into();
    }
    let power = double_power_int((x87(1.0) + rate).into(), g.game.cfg_maxrounds - g.game.round - 1);
    let factor = f64::from(x87(1.0) + rate - x87(1.0) / power);
    let factor = f64::from(x87(factor) / rate);
    (x87(base) * x87(factor)).trunc_to_i32()
}

fn clear_status(g: &mut Game) {
    let bottom = g.gfxvars.field_top - 4 - g.gfxvars.box_edge_rows;
    g.fill_rect(5, status_y(g), g.gfxvars.screen_right - 5, bottom, g.gfxvars.color_panel);
}

/// `run_shopping_phase` (1dbc:01ca)
pub fn run_shopping_phase(g: &mut Game, order: &[i16]) {
    let mut shopped = false;
    let price = auto_defense_price(g);
    g.items.weapons[g.game.item_auto_defense].price = price;
    for i in order {
        let p = PlayerId::new(*i);
        g.game.current_player = p;
        if player_get_cash(g, p) > BigInt::default() {
            if g[p].computer_type > 0 {
                computer_buy(g, p);
            } else {
                human_shopping(g, p, shopped);
                shopped = true;
            }
        }
        if g.game.leave_game != 0 {
            return;
        }
    }
    pay_interest(g);
    if shopped {
        clear_status(g);
    }
    update_market(g);
}

/// `run_first_shopping` (1dbc:0306)
pub fn run_first_shopping(g: &mut Game) {
    let order: Vec<i16> = (0..g.game.cfg_maxplayers).collect();
    run_shopping_phase(g, &order);
}

/// `buy_item` (1dbc:0364)
pub fn buy_item(g: &mut Game, p: PlayerId, item: i16) {
    let (price, bundle) = (g.items.weapons[item].price, g.items.weapons[item].bundle_size);
    if !g.items.weapons[item].available {
        return;
    }
    if g[p].inventory[item] >= MOST || player_get_cash(g, p) < price.into() {
        beep(g, 200, 40);
        return;
    }
    let human = g[p].computer_type == 0;
    if item == g.game.item_parachute && g[p].inventory[item] == 0 && human {
        g[p].parachute_ready = true;
    }
    g.items.weapons[item].sold += 1;
    player_add_cash(g, p, -price);
    g[p].inventory[item] += bundle;
    if g[p].inventory[item] > MOST {
        // the money for what is too much goes back, less a fifth of the price of the rest
        let excess = g[p].inventory[item] - MOST;
        g[p].inventory[item] = MOST;
        let part = |n: X87| f64::from(x87(price) * n / x87(bundle));
        let refund = part(x87(excess));
        player_add_cash(g, p, x87(refund).trunc_to_i32());
        let fee = part(x87(bundle) - x87(excess));
        let fee = f64::from(x87(0.2) * x87(fee));
        player_add_cash(g, p, x87(-fee).trunc_to_i32());
    }
    if human {
        shop_draw_cash(g);
        shop_draw_cash_bar(g, p);
    }
}

/// `shop_draw_cash` (1dbc:05f0)
pub fn shop_draw_cash(g: &mut Game) {
    let (x, y) = (g.shop.head_cash_x, status_y(g));
    g.fill_rect(x, y, g.shop.head_rounds_x - 1, y + 11, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    let text = print_dollars(g, &player_get_cash(g, g.shop.shop_player));
    draw_text(g, x, y, &text);
}

/// `shop_move_cursor` (1dbc:069c)
pub fn shop_move_cursor(g: &mut Game, from: i16, to: i16) {
    if from != to {
        set_draw_color(g, g.gfxvars.color_panel);
        shop_draw_cursor(g, from);
        set_draw_color(g, g.gfxvars.color_text);
        shop_draw_cursor(g, to);
    }
}

fn move_cursor(g: &mut Game, to: i16) {
    shop_move_cursor(g, g.shop.shop_cursor, to);
    g.shop.shop_cursor = to;
}

/// The rows from `shop_first_item` on, with the cursor in the first one
fn show_page(g: &mut Game) {
    set_draw_color(g, g.gfxvars.color_text);
    shop_draw_rows(g, g.shop.shop_first_item);
    g.shop.shop_cursor = 0;
    set_draw_color(g, g.gfxvars.color_text);
    shop_draw_cursor(g, 0);
}

/// `shop_build_list` (1dbc:0704)
pub fn shop_build_list(g: &mut Game, category: i16, p: PlayerId) {
    let weapons = g.game.weapon_count;
    let range = if category == 0 { 0..weapons } else { weapons..g.items.item_count };
    let cash = player_get_cash(g, p);
    let on_sale = |i: &i16| {
        let (w, i) = (&g.items.weapons[*i], *i);
        cash >= w.price.into()
            && w.available
            && (i != g.game.item_auto_defense || g[p].inventory[i] <= 0)
            && (i != g.game.item_fuel_tank || tank_can_move(g, p))
    };
    let list: Vec<i16> = range.filter(on_sale).collect();
    g.shop.shop_item_count = int(list.len());
    g.shop.shop_items.as_mut_slice()[..list.len()].copy_from_slice(&list);
    g.shop.shop_first_item = 0;
    g.shop.shop_can_scroll = g.shop.shop_item_count > g.shop.shop_rows;
    show_page(g);
    g.shop.shop_redraw_arrows = true;
}

/// `n` from 0 to 3
fn funky_color(g: &Game, n: i16) -> [i16; 3] {
    let words = g.exe.raw(&G_FUNKY_COLORS).as_chunks().0.iter().map(|w| i16::from_le_bytes(*w));
    let mut words = words.skip(3 * index(n + 1));
    std::array::from_fn(|_| words.next().unwrap_or_default())
}

/// `shop_animate_palette` (1dbc:0874)
pub fn shop_animate_palette(g: &mut Game) -> bool {
    g.shop.shop_animation += 1;
    if g.shop.shop_animation > 100 {
        g.shop.shop_animation = 0;
    }
    let step = g.shop.shop_animation;
    let level = if step < 50 { step } else { 100 - step };
    palette_buffer_set(g, 2, level * 63 / 50, level * 10 / 50, 0);
    if step & 7 == 0 {
        for i in 0..4 {
            let [red, green, blue] = funky_color(g, ((step >> 3) + i) & 3);
            palette_buffer_set(g, 8 + i, red, green, blue);
        }
    }
    for i in 0..5 {
        let grey = i * 15;
        palette_buffer_set(g, 14 + ((step >> 1) + i) % 5, grey, grey, grey);
    }
    palette_write(g, 170, 20);
    false
}

/// `shop_update_button` (1dbc:0a38)
pub fn shop_update_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    dialog_dim_others(g, w, i, true);
    show_update(g, true);
    dialog_dim_others(g, w, i, false);
    Outcome::Stay
}

/// Buys the item at the cursor for the player in the shop, and shows what is left on sale. `owner` is whose number of
/// items the row gets.
fn buy_at_cursor(g: &mut Game, owner: fn(&Game) -> PlayerId) {
    let row = g.shop.shop_cursor;
    let item = g.shop.shop_items[row + g.shop.shop_first_item];
    buy_item(g, g.shop.shop_player, item);
    let [x, y] = g.shop.shop_row[row];
    g.fill_rect(x, y, x + 12, y + 11, g.gfxvars.color_panel);
    let count = g[owner(g)].inventory[item];
    let text = print(g, g.exe.text(&at::LIT_00), &[count.into()]);
    draw_text(g, x, y, &text);
    let to = shop_remove_unaffordable(g, row);
    if to != row {
        move_cursor(g, to);
    }
}

/// `shop_buy_key` (1dbc:0a7b)
pub fn shop_buy_key(g: &mut Game, _w: DialogId, _i: i16) -> Outcome {
    if g.shop.shop_item_count == 0 {
        beep(g, 200, 40);
    } else {
        pointer_hide(g);
        buy_at_cursor(g, |g| g.game.current_player);
        pointer_show(g);
    }
    Outcome::Stay
}

/// `shop_inventory_button` (1dbc:0bca)
pub fn shop_inventory_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    dialog_dim_others(g, w, i, true);
    let p = g.shop.shop_player;
    let old_cash = player_get_cash(g, p);
    inventory_panel(g, p, true);
    dialog_dim_others(g, w, i, false);
    if old_cash != player_get_cash(g, g.shop.shop_player) {
        shop_refresh_list(g, w);
    }
    Outcome::Stay
}

/// `shop_noop_key` (1dbc:0d15)
pub fn shop_noop_key(_g: &mut Game, _w: DialogId, _i: i16) -> Outcome {
    Outcome::Stay
}

/// `shop_navigate` (1dbc:0d29)
pub fn shop_navigate(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    let key = g.widget(w, i).value;
    let (row, last) = (g.shop.shop_cursor, g.shop.shop_last_item - g.shop.shop_first_item);
    match key {
        UP | DOWN | FIRST | LAST => {
            let to = match key {
                UP if row > 0 => row - 1,
                DOWN if row < last => row + 1,
                UP | LAST => last,
                _ => 0,
            };
            if matches!(key, UP | DOWN) || to != row {
                pointer_hide(g);
                shop_move_cursor(g, row, to);
                pointer_show(g);
                g.shop.shop_cursor = to;
            }
        }
        PAGE_UP | PAGE_DOWN if g.shop.shop_can_scroll => {
            pointer_hide(g);
            shop_erase_rows(g, row);
            let s = &mut g.shop;
            if key == PAGE_DOWN {
                s.shop_first_item += s.shop_rows;
                if s.shop_first_item >= s.shop_item_count {
                    s.shop_first_item = 0;
                }
            } else {
                s.shop_first_item -= s.shop_rows;
                if s.shop_first_item < 0 {
                    s.shop_first_item = 0;
                    while s.shop_first_item + s.shop_rows < s.shop_item_count {
                        s.shop_first_item += s.shop_rows;
                    }
                }
            }
            show_page(g);
            pointer_show(g);
            g.shop.shop_redraw_arrows = true;
        }
        PAGE_UP | PAGE_DOWN => beep(g, 200, 40),
        _ => {}
    }
    Outcome::Stay
}

/// `shop_draw_scroll_buttons` (1dbc:0f12)
pub fn shop_draw_scroll_buttons(g: &mut Game, w: DialogId) {
    let on = g.shop.shop_can_scroll;
    let (up, down) = (g.shop.shop_up_button, g.shop.shop_down_button);
    g.widget_mut(w, up).enabled = on;
    g.widget_mut(w, down).enabled = on;
    let color = |g: &Game, color: i16| if on { color } else { g.gfxvars.color_disabled };
    let corner = |g: &Game, i: i16| (g.widget(w, i).x1 + g[w].x1 + 4, g[w].y1 + g.widget(w, i).y1);
    let (white, dark) = (color(g, g.gfxvars.color_white), color(g, g.gfxvars.color_dark_edge));

    let (x, y) = corner(g, up);
    g.hline(x, x + 6, y + 8, color(g, g.gfxvars.color_shadow_edge));
    for (i, line) in (0..).zip([7, 6, 5, 4, 5, 6, 7]) {
        g.put_pixel(x + i, y + line, if i < 4 { white } else { dark });
    }
    let (x, y) = corner(g, down);
    g.hline(x, x + 6, y + 5, color(g, g.gfxvars.color_light_edge));
    for (i, line) in (0..).zip([6, 7, 8, 9, 8, 7, 6]) {
        g.put_pixel(x + i, y + line, if i < 3 { white } else { dark });
    }
}

/// `shop_draw_dialog` (1dbc:124d)
pub fn shop_draw_dialog(g: &mut Game, w: DialogId) {
    shop_draw_scroll_buttons(g, w);
    for (i, icon) in [(0, 5), (1, 7)] {
        let slider = g.widget(w, g.shop.shop_slider);
        let (x, y) = (slider.positions[i] + g[w].x1 - 4, g[w].y1 + slider.y2 - 18);
        draw_small_icon(g, x, y, icon, g.gfxvars.color_text);
    }
}

/// `shop_click_item` (1dbc:132c)
pub fn shop_click_item(g: &mut Game, _w: DialogId, x: i16, y: i16) -> Outcome {
    let hit = (0..g.shop.shop_item_count).find(|i| {
        let [left, top] = g.shop.shop_row[*i];
        (left..=left + 166).contains(&x) && (top..=top + 11).contains(&y)
    });
    if let Some(hit) = hit {
        move_cursor(g, hit);
        let item = g.shop.shop_items[hit + g.shop.shop_first_item];
        if player_get_cash(g, g.shop.shop_player) < g.items.weapons[item].price.into() {
            beep(g, 200, 40);
        }
        buy_at_cursor(g, |g| g.shop.shop_player);
    }
    Outcome::Stay
}

/// `shop_can_scroll` (1dbc:1521)
pub fn shop_can_scroll(g: &mut Game) -> bool {
    g.shop.shop_can_scroll
}

/// `shop_create_dialog` (1dbc:1536)
pub fn shop_create_dialog(g: &mut Game) -> DialogId {
    let w = dialog_create(g, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    let d: &mut Dialog = &mut g[w];
    d.f0e = false;
    d.f0c = true;
    d.on_draw = Some(shop_draw_dialog);
    d.on_idle = Some(shop_animate_palette);
    d.after_action = Some(shop_category_changed);
    let ([left, top], [last_left, last_top]) = (g.shop.shop_row[0], g.shop.shop_row[g.shop.shop_rows - 1]);
    dialog_add_key(g, w, b' '.into(), Some(dialog_ok), -1, shop_buy_key);
    let stops = g.shop.shop_slider_stops.clone();
    let slider = dialog_add_slider(
        g,
        w,
        2,
        &stops,
        ((last_top + top) >> 1).min(240),
        Some(dialog_ok),
        0,
        g.exe.text(&at::LIT_02),
    );
    g.shop.shop_slider = slider;
    g.widget_mut(w, slider).y1 -= 17;
    dialog_add_key(g, w, 9, Some(dialog_ok), slider, shop_noop_key);
    let arrow = |g: &mut Game, y, text: &At<Text>, value, hotkey| {
        let text = g.exe.text(text);
        let i = dialog_add_button(g, w, 200, y, 15, 14, text, Some(shop_can_scroll), value, shop_navigate);
        (i, hotkey)
    };
    let (up, up_key) = arrow(g, top, &at::LIT_03, PAGE_UP, 0x149);
    let (down, down_key) = arrow(g, last_top, &at::LIT_04, PAGE_DOWN, 0x151);
    (g.shop.shop_up_button, g.shop.shop_down_button) = (up, down);
    g.widget_mut(w, up).hotkey = up_key;
    g.widget_mut(w, down).hotkey = down_key;
    for (key, value) in [(0x14f, LAST), (0x147, FIRST), (0x148, UP), (0x150, DOWN)] {
        dialog_add_key(g, w, key, Some(dialog_ok), value, shop_navigate);
    }
    let gap = if g.gfxvars.screen_bottom < 400 { 0 } else { 5 };
    let button = |g: &mut Game, y, text, action| {
        dialog_add_button(g, w, 250, y, -1, -1, g.exe.pointed(text), Some(dialog_ok), 0, action)
    };
    let buttons = [
        button(g, gap + 50, &msg::G_MSG_UPDATE, shop_update_button),
        button(g, gap * 2 + 70, &msg::G_MSG_INVENTORY_BUTTON, shop_inventory_button),
        button(g, gap * 3 + 90, &msg::G_MSG_DONE, dialog_close_action),
    ];
    let right = buttons.iter().map(|i| g.widget(w, *i).x2).max().unwrap_or_default();
    for i in buttons {
        g.widget_mut(w, i).x2 = right;
    }
    dialog_add_click_area(g, w, left - 2, top - 2, last_left + 168, last_top + 13, shop_click_item);
    w
}

/// The name of the shown category, over the list
fn draw_title(g: &mut Game) {
    let name = if g.shop.shop_category == 0 { &msg::G_MSG_WEAPONS } else { &msg::G_MSG_MISCELLANEOUS };
    let text = g.exe.pointed(name);
    draw_text(g, g.gfxvars.field_left + 20, g.gfxvars.field_top + 2, text);
}

/// `shop_category_changed` (1dbc:18f2)
pub fn shop_category_changed(g: &mut Game, w: DialogId) -> Outcome {
    let category = g.widget(w, g.shop.shop_slider).value;
    if category != g.shop.shop_category {
        pointer_hide(g);
        set_draw_color(g, g.gfxvars.color_panel);
        draw_title(g);
        set_draw_color(g, g.gfxvars.color_text);
        g.shop.shop_category = category;
        draw_title(g);
        shop_erase_rows(g, g.shop.shop_cursor);
        shop_build_list(g, category, g.shop.shop_player);
        pointer_show(g);
    }
    if g.shop.shop_redraw_arrows {
        pointer_hide(g);
        shop_draw_scroll_buttons(g, w);
        pointer_show(g);
        g.shop.shop_redraw_arrows = false;
    }
    Outcome::Stay
}

/// C: `sprintf(g_text_buffer, g_msg_rounds_remain, long_to_string_commas(n))`
fn print_rounds(g: &mut Game, n: i16) -> Vec<u8> {
    print(g, g.exe.pointed(&msg::G_MSG_ROUNDS_REMAIN), &[(&long_to_string_commas(n.into())).into()])
}

/// How many rounds are left, in `g_text_buffer`; also for the rankings
pub fn print_rounds_left(g: &mut Game) -> Vec<u8> {
    let left = g.game.cfg_maxrounds - g.game.round;
    if left == 1 {
        g.game.text_buffer = g.exe.pointed(&msg::G_MSG_1_ROUND_REMAINS).to_vec();
        return g.game.text_buffer.clone();
    }
    print_rounds(g, left)
}

/// `shop_init_header_columns` (1dbc:19e1)
pub fn shop_init_header_columns(g: &mut Game) {
    if !g.shop.shop_header_new {
        return;
    }
    let name = text_width(g, g.exe.text(&at::LIT_05));
    let cash = text_width(g, g.exe.pointed(&msg::G_MSG_CASH)) + text_width(g, g.exe.text(&at::LIT_06));
    let rounds = print_rounds(g, g.game.cfg_maxrounds);
    let s = &mut g.shop;
    s.head_name_x = 10;
    s.head_cash_text_x = s.head_name_x + name + 10;
    s.head_cash_x = s.head_cash_text_x + cash + 3;
    s.shop_header_new = false;
    g.shop.head_rounds_x = g.gfxvars.screen_right - text_width(g, &rounds) - 10;
}

/// The colours and the empty rows, for the first human player
fn prepare_shop(g: &mut Game) {
    const COLORS: [[i16; 3]; 21] = [
        [0, 0, 0],
        [63, 63, 0],
        [63, 10, 10],
        [63, 63, 63],
        [63, 23, 63],
        [40, 15, 15],
        [38, 25, 17],
        [63, 0, 0],
        [63, 32, 10],
        [63, 0, 63],
        [63, 12, 12],
        [63, 0, 30],
        [10, 10, 30],
        [15, 15, 15],
        [0, 0, 0],
        [15, 15, 15],
        [30, 30, 30],
        [45, 45, 45],
        [60, 60, 60],
        [45, 45, 45],
        [20, 20, 60],
    ];
    for (i, [red, green, blue]) in (0..).zip(COLORS) {
        palette_buffer_set(g, i, red, green, blue);
    }
    palette_write(g, 170, 21);
    let (left, top) = (g.gfxvars.field_left, g.gfxvars.field_top);
    let rows: Vec<i16> = (top + 17..g.gfxvars.screen_bottom - 20).step_by(20).take(MOST_ROWS).collect();
    g.shop.shop_rows = int(rows.len());
    for (row, y) in g.shop.shop_row.iter_mut().zip(&rows) {
        *row = [left + 9, *y];
    }
    g.shop.shop_slider_stops = Table::from(vec![left + 200, left + 218, 1, 1]);
    for y in rows {
        draw_sunken_frame(g, left + 7, y - 2, left + 177, y + 13);
    }
}

/// `human_shopping` (1dbc:1aa8)
pub fn human_shopping(g: &mut Game, p: PlayerId, again: bool) {
    g.shop.shop_player = p;
    clear_status(g);
    shop_init_header_columns(g);
    shop_draw_status_bar(g);
    if !again {
        prepare_shop(g);
    }
    let y = status_y(g);
    set_draw_color(g, g[p].color);
    let name = g[p].name.clone();
    draw_text(g, g.shop.head_name_x, y, &name);
    set_draw_color(g, g.gfxvars.color_text);
    let text = print(g, g.exe.text(&at::LIT_07), &[g.exe.pointed(&msg::G_MSG_CASH).into()]);
    draw_text(g, g.shop.head_cash_text_x, y, &text);
    let text = print_dollars(g, &player_get_cash(g, p));
    draw_text(g, g.shop.head_cash_x, y, &text);
    let text = print_rounds_left(g);
    draw_text(g, g.shop.head_rounds_x, y, &text);
    set_draw_color(g, g.gfxvars.color_text);
    g.shop.shop_category = 0;
    draw_title(g);
    shop_build_list(g, 0, p);
    let w = shop_create_dialog(g);
    g.shop.shop_category = 0;
    dialog_run(g, w, false);
    let (slider, left, top) = (g.widget(w, g.shop.shop_slider), g[w].x1, g[w].y1);
    let (x1, y1, x2, y2) = (slider.x1 + left - 1, top + slider.y1, slider.x2 + left + 1, top + slider.y2 + 2);
    g.fill_rect(x1, y1, x2, y2, g.gfxvars.color_panel);
    dialog_destroy(g, w);
    shop_erase_rows(g, g.shop.shop_cursor);
    set_draw_color(g, g.gfxvars.color_panel);
    draw_title(g);
}

/// `shop_refresh_list` (1dbc:1f3d)
pub fn shop_refresh_list(g: &mut Game, w: DialogId) {
    shop_erase_rows(g, g.shop.shop_cursor);
    shop_build_list(g, g.shop.shop_category, g.game.current_player);
    dialog_update_enabled(g, w);
}

/// The player has not enough money for it any more, or has the one Auto Defense that can be used.
fn is_unaffordable(g: &Game, cash: &BigInt, item: i16) -> bool {
    *cash < g.items.weapons[item].price.into()
        || (item == g.game.item_auto_defense && g[g.game.current_player].inventory[item] != 0)
}

/// `shop_count_unaffordable` (1dbc:1f9e): how many, the first one, and the row that `row` will be without them. The row
/// is that of the last item up to `row` that stays, or 0.
#[must_use]
pub fn shop_count_unaffordable(g: &Game, row: i16) -> (i16, i16, i16) {
    let cash = player_get_cash(g, g.game.current_player);
    let (mut count, mut first, mut new_row, mut kept) = (0, 0, 0, 0);
    for i in 0..g.shop.shop_item_count {
        if is_unaffordable(g, &cash, g.shop.shop_items[i]) {
            if count == 0 {
                first = i;
            }
            count += 1;
        } else if i <= row {
            new_row = kept;
            kept += 1;
        }
    }
    (count, first, new_row)
}

/// `shop_remove_unaffordable` (1dbc:20d0)
pub fn shop_remove_unaffordable(g: &mut Game, row: i16) -> i16 {
    let (count, first, mut new_row) = shop_count_unaffordable(g, row + g.shop.shop_first_item);
    if count == 0 {
        return row;
    }
    set_draw_color(g, g.gfxvars.color_panel);
    shop_draw_rows(g, first.max(g.shop.shop_first_item));
    let cash = player_get_cash(g, g.game.current_player);
    let mut i = first;
    while i < g.shop.shop_item_count {
        if is_unaffordable(g, &cash, g.shop.shop_items[i]) {
            g.shop.shop_item_count -= 1;
            for j in i..g.shop.shop_item_count {
                g.shop.shop_items[j] = g.shop.shop_items[j + 1];
            }
        } else {
            i += 1;
        }
    }
    let s = &mut g.shop;
    if s.shop_item_count < s.shop_rows {
        s.shop_first_item = 0;
        s.shop_redraw_arrows |= s.shop_can_scroll;
        s.shop_can_scroll = false;
    }
    new_row -= s.shop_first_item;
    while new_row < 0 {
        new_row += s.shop_rows;
        s.shop_first_item -= s.shop_rows;
    }
    set_draw_color(g, g.gfxvars.color_text);
    shop_draw_rows(g, g.shop.shop_first_item);
    new_row
}

/// `shop_draw_rows` (1dbc:2266)
pub fn shop_draw_rows(g: &mut Game, from: i16) {
    let s = &mut g.shop;
    s.shop_last_item = s.shop_item_count.min(s.shop_first_item + s.shop_rows) - 1;
    for i in from..=g.shop.shop_last_item {
        let item = g.shop.shop_items[i];
        let [x, y] = g.shop.shop_row[i - g.shop.shop_first_item];
        let count = g[g.game.current_player].inventory[item];
        let text = print(g, g.exe.text(&at::LIT_08), &[count.into()]);
        draw_text(g, x, y, &text);
        if g.gfxvars.draw_color == g.gfxvars.color_panel {
            erase_item_icon(g, x + 13, y, item);
        } else {
            draw_item_icon_shaded(g, x + 13, y, item);
        }
        let (name, price, bundle) = {
            let w = &g.items.weapons[item];
            (w.name, w.price, w.bundle_size)
        };
        draw_text(g, x + 27, y, name);
        let text = print(g, g.exe.text(&at::LIT_09), &[price.into(), bundle.into()]);
        draw_text(g, x + 115, y, &text);
    }
}

/// `shop_erase_rows` (1dbc:23f0)
pub fn shop_erase_rows(g: &mut Game, row: i16) {
    set_draw_color(g, g.gfxvars.color_panel);
    shop_draw_cursor(g, row);
    for i in 0..g.shop.shop_rows {
        let [x, y] = g.shop.shop_row[i];
        g.fill_rect(x - 1, y - 1, x + 167, y + 12, g.gfxvars.color_panel);
    }
}

fn all_players(g: &Game) -> impl Iterator<Item = PlayerId> + use<> {
    (0..g.game.cfg_maxplayers).map(PlayerId::new)
}

/// The largest amount, but not below 0
fn most(g: &Game, amount: fn(&Game, PlayerId) -> BigInt) -> BigInt {
    all_players(g).map(|p| amount(g, p)).fold(BigInt::default(), |most, n| if n > most { n } else { most })
}

/// `shop_draw_status_bar` (1dbc:24ba)
pub fn shop_draw_status_bar(g: &mut Game) {
    if !g.game.cfg_status_bar {
        return;
    }
    let (cash, interest) = (g.exe.pointed(&msg::G_MSG_CASH_LEFT), g.exe.pointed(&msg::G_MSG_INTEREST));
    if g.shop.shop_bars_new {
        g.shop.bar_cash_text_x = 5;
        g.shop.bar_cash_x = text_width(g, cash) + 15;
        g.shop.bar_interest_text_x = g.shop.bar_cash_x + 72;
        g.shop.bar_interest_x = text_width(g, interest) + g.shop.bar_interest_text_x + 10;
        g.shop.shop_bars_new = false;
    }
    let y = status_y(g) + 12;
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, g.shop.bar_cash_text_x, y, cash);
    draw_text(g, g.shop.bar_interest_text_x, y, interest);
    for x in [g.shop.bar_cash_x, g.shop.bar_interest_x] {
        draw_sunken_frame(g, x - 1, y, g.game.cfg_maxplayers * 6 + x, y + 11);
    }
    g.shop.max_cash = most(g, player_get_cash);
    g.shop.max_interest = most(g, player_get_interest);
    for p in all_players(g) {
        shop_draw_cash_bar(g, p);
        shop_draw_interest_bar(g, p);
    }
}

/// A bar of 0 to 10 lines
fn draw_bar(g: &mut Game, p: PlayerId, x: i16, amount: &BigInt, most: &BigInt) {
    let zero = BigInt::default();
    let height = if *most == zero { 0 } else { (&(amount * &10.into()) / most).to_int() };
    draw_small_bar(g, g[p].index * 6 + x, status_y(g) + 13, height, g[p].color);
}

/// `shop_draw_cash_bar` (1dbc:277a)
pub fn shop_draw_cash_bar(g: &mut Game, p: PlayerId) {
    if g.game.cfg_status_bar {
        draw_bar(g, p, g.shop.bar_cash_x, &player_get_cash(g, p), &g.shop.max_cash.clone());
    }
}

/// `shop_draw_interest_bar` (1dbc:2938)
pub fn shop_draw_interest_bar(g: &mut Game, p: PlayerId) {
    if g.game.cfg_status_bar {
        draw_bar(g, p, g.shop.bar_interest_x, &player_get_interest(g, p), &g.shop.max_interest.clone());
    }
}

/// `shop_update_cash_bars` (1dbc:2aee)
pub fn shop_update_cash_bars(g: &mut Game, p: PlayerId) {
    if !g.game.cfg_status_bar {
        return;
    }
    let most = most(g, player_get_cash);
    if most > g.shop.max_cash {
        g.shop.max_cash = most;
        for p in all_players(g) {
            shop_draw_cash_bar(g, p);
        }
    } else {
        shop_draw_cash_bar(g, p);
    }
}
