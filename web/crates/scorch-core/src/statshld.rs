//! The second line of the status bar (`statshld.c`, segment 4713).

use crate::drawicon::{draw_item_icon, draw_small_icon};
use crate::exe::addresses::game::G_STATUS_Y;
use crate::exe::addresses::statshld as at;
use crate::exe::{At, Text};
use crate::font::draw_text;
use crate::initgfx::set_draw_color;
use crate::platform::printf::{Arg, format};
use crate::player::{PlayerId, player_fuel, player_shield_percent, tank_can_move};
use crate::state::Game;

/// C: `g_status_y`, which nothing changes
#[must_use]
pub fn status_y(g: &Game) -> i16 {
    g.exe.get(&G_STATUS_Y)
}

/// The columns `from` to `to` in the background colour
fn clear(g: &mut Game, from: i16, to: i16) {
    let (y, x) = (status_y(g), &g.play.status2_x);
    g.fill_rect(x[from], y + 0xc, x[to] - 1, y + 0x17, g.gfxvars.color_panel);
}

/// `sprintf` to `g_text_buffer` and `draw_text` in a column
fn write(g: &mut Game, column: i16, fmt: &At<Text>, value: impl Into<Arg<'static>>) {
    let text = format(g.exe.text(fmt), &[value.into()]);
    g.game.text_buffer.clone_from(&text);
    draw_text(g, g.play.status2_x[column], status_y(g) + 0xc, &text);
}

fn icon(g: &mut Game, column: i16, item: i16, color: i16) {
    draw_item_icon(g, g.play.status2_x[column], status_y(g) + 0xc, item, color);
}

/// `status_draw_shield` (4713:0000)
pub fn status_draw_shield(g: &mut Game, p: PlayerId) {
    clear(g, 6, 9);
    let current = g.game.current_shield;
    let item = g.shield.shield_types[current].item;
    let (disabled, text) = (g.gfxvars.color_disabled, g.gfxvars.color_text);
    let (x, y) = (g.play.status2_x[7], status_y(g) + 0xc);
    let energy = g[p].shield_energy;
    let active = g[p].shield == current;
    if item < 0 {
        if energy > 0 {
            draw_small_icon(g, x, y, 3, g.gfxvars.color_black);
        } else {
            draw_small_icon(g, x, y, 0xa, disabled);
        }
    } else {
        set_draw_color(g, text);
        // draw_text has the format itself, so g_text_buffer stays as it was
        let count = format(g.exe.text(&at::LIT_00), &[g[p].inventory[item].into()]);
        draw_text(g, g.play.status2_x[6], y, &count);
        icon(g, 7, item, if energy > 0 && active { g[p].color + 5 } else { text });
    }
    set_draw_color(g, if energy == 0 || !active { disabled } else { text });
    let percent = player_shield_percent(g, p);
    write(g, 8, &at::LIT_01, percent);
}

/// `status_draw_guidance` (4713:0164)
pub fn status_draw_guidance(g: &mut Game, p: PlayerId) {
    clear(g, 9, 11);
    let (item, color) = (g[p].guidance, g.gfxvars.color_text);
    if item == g.game.item_no_guidance {
        draw_small_icon(g, g.play.status2_x[10], status_y(g) + 0xc, 0xa, color);
    } else {
        set_draw_color(g, color);
        write(g, 9, &at::LIT_02, g[p].inventory[item]);
        icon(g, 10, item, color);
    }
}

/// `status_draw_trigger` (4713:0229)
pub fn status_draw_trigger(g: &mut Game, p: PlayerId) {
    let color = if g[p].trigger_on { g.gfxvars.color_text } else { g.gfxvars.color_disabled };
    icon(g, 12, g.game.item_contact_trigger, color);
}

/// `status_draw_fuel` (4713:0265)
pub fn status_draw_fuel(g: &mut Game, p: PlayerId, erase: bool) {
    let can_move = player_fuel(g, p) != 0 && tank_can_move(g, p);
    let color = if can_move { g.gfxvars.color_text } else { g.gfxvars.color_disabled };
    if g.play.status2_x[13] == 0 {
        return;
    }
    if erase {
        clear(g, 13, 14);
    }
    set_draw_color(g, color);
    let fuel = player_fuel(g, p);
    write(g, 13, &at::LIT_03, fuel);
    icon(g, 14, g.game.item_fuel_tank, color);
}

/// `status_draw_parachute` (4713:032e)
pub fn status_draw_parachute(g: &mut Game, p: PlayerId) {
    let color = if g[p].parachute_ready { g.gfxvars.color_text } else { g.gfxvars.color_disabled };
    icon(g, 5, g.game.item_parachute, color);
}

/// `status_draw_battery` (4713:036b)
pub fn status_draw_battery(g: &mut Game, p: PlayerId) {
    if !g.game.cfg_status_bar {
        return;
    }
    clear(g, 2, 3);
    let count = g[p].inventory[g.game.item_battery];
    set_draw_color(g, if count > 0 { g.gfxvars.color_text } else { g.gfxvars.color_disabled });
    write(g, 2, &at::LIT_04, count);
    icon(g, 3, g.game.item_battery, g.gfxvars.draw_color);
}
