//! The Inventory window (`inventory.cpp`, segment 4755).

use crate::controlpanel::{toggle_contact_trigger, toggle_parachute, use_battery};
use crate::dialog::{
    DialogId, Outcome, dialog_add_click_area, dialog_add_key, dialog_add_label, dialog_center, dialog_center_widget,
    dialog_create, dialog_destroy, dialog_ok, dialog_restore_background, dialog_run,
};
use crate::draw3d::draw_sunken_frame;
use crate::drawicon::draw_item_icon;
use crate::exe::Exe;
use crate::exe::addresses::inventory as at;
use crate::exe::addresses::messages::G_MSG_INVENTORY;
use crate::font::draw_text;
use crate::guidance::is_guidance_item;
use crate::initgfx::set_draw_color;
use crate::itemdesc::show_item_description;
use crate::platform::num::int;
use crate::play::{cycle_guidance, cycle_shield, select_weapon};
use crate::player::{PlayerId, player_fuel, player_set_guidance, player_shield_percent};
use crate::pointer::pointer_get;
use crate::sell::sell_item_dialog;
use crate::shield::{Rect, is_shield_item, shield_activate};
use crate::speaker::beep;
use crate::state::Game;
use crate::strutil::print;
use crate::table::Table;
use crate::tankpanel::tank_move_panel;

const COLUMN: i16 = 30;
const ROW: i16 = 15;

pub struct State {
    pub inventory_columns: i16,
    pub inventory_items: Table<i16>,
    pub inventory_cursor_col: i16,
    pub inventory_cursor_row: i16,
    pub inventory_count: i16,
    pub inventory_player: PlayerId,
    /// it sells; otherwise it chooses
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
            inventory_player: PlayerId::NOBODY,
            inventory_mode: false,
        }
    }
}

/// C++: the inline function `draw_frame`, in `g_draw_color`
pub fn draw_frame(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let color = g.gfxvars.draw_color;
    g.hline(x1, x2, y1, color);
    g.vline(x1, y1, y2, color);
    g.hline(x1, x2, y2, color);
    g.vline(x2, y1, y2, color);
}

fn last_row(g: &Game) -> i16 {
    (g.inventory.inventory_count - 1) / g.inventory.inventory_columns
}

/// Where the number in a cell is
fn cell_place(g: &Game, w: DialogId, cell: i16) -> (i16, i16) {
    let columns = g.inventory.inventory_columns;
    ((cell % columns) * COLUMN + g[w].x1 + 6, g[w].y1 + (cell / columns) * ROW + 25)
}

/// How many the player has of the item in a cell
fn owned(g: &Game, cell: i16) -> i16 {
    g[g.inventory.inventory_player].inventory[g.inventory.inventory_items[cell]]
}

/// `inventory_draw` (4755:0001)
pub fn inventory_draw(g: &mut Game, w: DialogId) {
    let (x1, x2, y1, y2) = (g[w].x1, g[w].x2, g[w].y1, g[w].y2);
    let line = y1 + g.widget(w, 0).y2;
    g.hline(x1 + 5, x2 - 5, line + 2, g.gfxvars.color_light_edge);
    g.hline(x1 + 5, x2 - 5, line + 3, g.gfxvars.color_dark_edge);
    let color = g[g.inventory.inventory_player].color;
    for i in 1..g.inventory.inventory_columns {
        g.vline(i * COLUMN + x1 + 3, y1 + 24, y2 - 3, color);
    }
    for i in 0..last_row(g) {
        g.hline(x1 + 4, x2 - 4, y1 + i * ROW + 38, color);
    }
    set_draw_color(g, g.gfxvars.color_text);
    for i in 0..g.inventory.inventory_count {
        let (x, y) = cell_place(g, w, i);
        let text = print(g, g.exe.text(&at::LIT_00), &[owned(g, i).into()]);
        draw_text(g, x, y, &text);
        draw_item_icon(g, x + 13, y, g.inventory.inventory_items[i], g.gfxvars.color_text);
    }
    inventory_draw_cursor(g, w, g.inventory.inventory_cursor_col, g.inventory.inventory_cursor_row, false);
}

/// `inventory_draw_cursor` (4755:01c6)
pub fn inventory_draw_cursor(g: &mut Game, w: DialogId, col: i16, row: i16, remove: bool) {
    let (x, y) = (col * COLUMN + g[w].x1 + 4, g[w].y1 + row * ROW + 24);
    if remove {
        set_draw_color(g, g.gfxvars.color_panel);
        draw_frame(g, x, y, x + 28, y + 13);
    } else {
        draw_sunken_frame(g, x, y, x + 28, y + 13);
    }
}

fn move_cursor(g: &mut Game, w: DialogId, col: i16, row: i16) {
    let (old_col, old_row) = (g.inventory.inventory_cursor_col, g.inventory.inventory_cursor_row);
    if (col, row) != (old_col, old_row) {
        inventory_draw_cursor(g, w, old_col, old_row, true);
        g.inventory.inventory_cursor_col = col;
        g.inventory.inventory_cursor_row = row;
        inventory_draw_cursor(g, w, col, row, false);
    }
}

/// `inventory_key` (4755:0283): the value of a key is minus its code
pub fn inventory_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    let (last_col, last_row) = (g.inventory.inventory_columns - 1, last_row(g));
    let (mut col, mut row) = (g.inventory.inventory_cursor_col, g.inventory.inventory_cursor_row);
    match -g.widget(w, i).value {
        0x14b => col -= 1,       // left
        0x14d => col += 1,       // right
        0x148 => row -= 1,       // up
        0x150 => row += 1,       // down
        0x147 => col = 0,        // Home
        0x14f => col = last_col, // End
        0x149 => row = 0,        // PgUp
        0x151 => row = last_row, // PgDn
        _ => return inventory_use_item(g, w, row * g.inventory.inventory_columns + col),
    }
    let around = |n: i16, last: i16| {
        if n < 0 {
            last
        } else if n > last {
            0
        } else {
            n
        }
    };
    move_cursor(g, w, around(col, last_col), around(row, last_row));
    Outcome::Stay
}

/// `inventory_panel` (4755:0395)
pub fn inventory_panel(g: &mut Game, p: PlayerId, mode: bool) {
    let has = |i: &i16| g[p].inventory[*i] > 0 || (*i == g.game.item_fuel_tank && player_fuel(g, p) > 0);
    let items: Vec<i16> = (0..g.items.item_count).filter(has).collect();
    let count = int(items.len());
    let columns = match count {
        37.. => 7,
        26.. => 6,
        17.. => 5,
        _ => 4,
    };
    let selected = if mode { None } else { (0..).zip(&items).find(|(_, i)| **i == g[p].weapon).map(|(n, _)| n) };
    let selected = selected.unwrap_or(0);
    let s = &mut g.inventory;
    s.inventory_player = p;
    s.inventory_mode = mode;
    s.inventory_count = count;
    s.inventory_items.as_mut_slice()[..items.len()].copy_from_slice(&items);
    s.inventory_columns = columns;
    s.inventory_cursor_col = selected % columns;
    s.inventory_cursor_row = selected / columns;

    let bottom = (last_row(g) + 1) * ROW + 25;
    let w = dialog_create(g, 0, 0, columns * COLUMN + 6, bottom);
    g[w].on_draw = Some(inventory_draw);
    g[w].f0c = true;
    dialog_add_label(g, w, 0, 5, g.exe.pointed(&G_MSG_INVENTORY), Some(dialog_ok));
    for key in [0x148, 0x150, 0x14b, 0x14d, 0x147, 0x14f, 0x149, 0x151, b' '.into(), 13] {
        dialog_add_key(g, w, key, Some(dialog_ok), -key, inventory_key);
    }
    dialog_center_widget(g, w, 0);
    let s = &g.gfxvars;
    let (x1, y1, x2, y2) = (s.field_left, s.field_top, s.field_right, s.field_bottom);
    dialog_center(g, w, x1, y1, x2, y2);
    dialog_add_click_area(g, w, 3, 23, columns * COLUMN + 3, bottom, inventory_click);
    dialog_run(g, w, true);
    dialog_destroy(g, w);
}

/// `inventory_click` (4755:06b5)
pub fn inventory_click(g: &mut Game, w: DialogId, x: i16, y: i16) -> Outcome {
    let (buttons, ..) = pointer_get(g);
    let last_col = g.inventory.inventory_columns - 1;
    let col = ((x - last_col) / COLUMN).clamp(0, last_col);
    let row = ((y - 24) / ROW).clamp(0, last_row(g));
    let cell = g.inventory.inventory_columns * row + col;
    move_cursor(g, w, col, row);
    if cell >= g.inventory.inventory_count {
        beep(g, 200, 40);
        return Outcome::Stay;
    }
    if buttons != 1 {
        // the function does not look at the player that it gets
        show_item_description(g, &[], g.inventory.inventory_items[cell]);
        return Outcome::Stay;
    }
    inventory_use_item(g, w, cell)
}

/// `inventory_use_item` (4755:07db)
pub fn inventory_use_item(g: &mut Game, w: DialogId, cell: i16) -> Outcome {
    if cell >= g.inventory.inventory_count {
        beep(g, 200, 40);
        return Outcome::Stay;
    }
    let item = g.inventory.inventory_items[cell];
    if g.inventory.inventory_mode {
        if item == 0 || owned(g, cell) == 0 {
            beep(g, 200, 40);
        } else {
            sell_from_cell(g, w, cell);
        }
        return Outcome::Stay;
    }
    if owned(g, cell) == 0 && item != g.game.item_fuel_tank {
        beep(g, 200, 40);
        return Outcome::Stay;
    }
    let p = g.game.current_player;
    if item < g.game.weapon_count {
        select_weapon(g, item);
    } else if item == g.game.item_battery && g[p].health != 100 {
        use_battery(g, 1);
    } else if item == g.game.item_battery {
        beep(g, 200, 40);
    } else if item == g.game.item_parachute {
        toggle_parachute(g, 1);
    } else if item == g.game.item_fuel_tank && player_fuel(g, g.inventory.inventory_player) > 0 {
        dialog_restore_background(g, w);
        tank_move_panel(g);
        return Outcome::CloseAsIs;
    } else if is_shield_item(g, item) {
        let shield = item - g.game.item_mag_deflector + 1;
        if player_shield_percent(g, p) == 100 && g[p].shield == shield {
            beep(g, 200, 40);
            return Outcome::Stay;
        }
        if g.game.cfg_status_bar {
            while g.game.current_shield != shield {
                cycle_shield(g);
            }
        } else {
            g.game.current_shield = shield;
        }
        let window = Rect { x1: g[w].x1, y1: g[w].y1, x2: g[w].x2, y2: g[w].y2 };
        shield_activate(g, p, shield, Some(window));
    } else if is_guidance_item(g, item) {
        if g.game.cfg_status_bar {
            while g[p].guidance != item {
                cycle_guidance(g);
            }
        } else {
            player_set_guidance(g, p, item);
        }
    } else if item == g.game.item_contact_trigger {
        toggle_contact_trigger(g);
    } else {
        beep(g, 200, 40);
    }
    Outcome::Stay
}

fn sell_from_cell(g: &mut Game, w: DialogId, cell: i16) {
    let (old, item) = (owned(g, cell), g.inventory.inventory_items[cell]);
    sell_item_dialog(g, g.inventory.inventory_player, item);
    let now = owned(g, cell);
    if now == old {
        return;
    }
    let (x, y) = cell_place(g, w, cell);
    set_draw_color(g, g.gfxvars.color_panel);
    let text = print(g, g.exe.text(&at::LIT_01), &[old.into()]);
    draw_text(g, x, y, &text);
    if now == 0 {
        draw_item_icon(g, x + 13, y, item, g.gfxvars.color_panel);
    } else {
        set_draw_color(g, g.gfxvars.color_text);
        let text = print(g, g.exe.text(&at::LIT_02), &[now.into()]);
        draw_text(g, x, y, &text);
    }
}
