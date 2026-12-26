//! Plasma Blast (`plasmafx.c`, segment 3770): batteries make it bigger, and it spares the tank that has it.

use crate::disc::{walk_disc, walk_disc_ring};
use crate::draw3d::draw_raised_box;
use crate::drawtank::hit_tank;
use crate::exe::Exe;
use crate::exe::addresses::messages::{G_MSG_BATTERIES_TO_DISCHARGE, G_MSG_ENGAGE};
use crate::font::draw_text;
use crate::initgfx::set_draw_color;
use crate::keyboard::kb_poll_scan;
use crate::palette::palette_rotate;
use crate::player::{PlayerId, next_living_player};
use crate::pointer::{pointer_get, pointer_hide, pointer_show, pointer_update};
use crate::savearea::{restore_screen_area, save_screen_area};
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::tracer::{FIRE, FIRE_COLORS, blast_damage, crackle, distance_to, set_explosion_palette, texture_color};
use crate::uidisc::offset_to_screen;
use crate::vgacolor::set_vga_color;

/// `kb_poll_scan` without a key
const NO_KEY: i16 = 0x80;
const SCAN_ENTER: i16 = 0x1c;
const SCAN_SPACE: i16 = 0x39;
/// The smallest and the biggest plasma ball have the radius of these weapons, Missile and Nuke.
const SMALLEST: i16 = 1;
const BIGGEST: i16 = 3;

pub struct State {
    pub plasma_box_x0: i16,
    pub plasma_box_y0: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { plasma_box_x0: 0, plasma_box_y0: 0 }
    }
}

/// `plasma_fire` (3770:0009): asks how many batteries to use. The keys 1 to 0 stand for 1 to 10.
pub fn plasma_fire(g: &mut Game, x: i16, y: i16) {
    let me = g.game.current_player;
    let battery = g.game.item_battery;
    let smallest = g.items.weapons[SMALLEST].scaled_radius;
    if g[me].inventory[battery] == 0 {
        return plasma_explode(g, x, y, smallest);
    }
    let area = save_screen_area(g, 100, 100, 240, 165);
    let count = g[me].inventory[battery].min(10);
    draw_battery_dialog(g, count);
    while kb_poll_scan(g) != NO_KEY {}
    while pointer_get(g).0 != 0 {}
    pointer_show(g);
    let mut used = 0;
    loop {
        pointer_update(g);
        let mut key = kb_poll_scan(g);
        if key == NO_KEY {
            let (buttons, x, y) = pointer_get(g);
            if buttons != 0 {
                if x > 105 && count * 10 + 105 > x && y > 118 && y < 128 {
                    key = (x - 105) / 10 + 2;
                }
                if x > 125 && x < 175 && y > 135 && y < 155 {
                    key = SCAN_ENTER;
                }
            }
        }
        match key {
            SCAN_ENTER | SCAN_SPACE => break,
            2..=11 if used != (key - 1).min(count) => {
                used = (key - 1).min(count);
                pointer_hide(g);
                for i in 0..count {
                    let color = if i < used { g.gfxvars.color_disabled } else { g.gfxvars.color_panel };
                    g.fill_rect(i * 10 + 106, 119, i * 10 + 114, 127, color);
                }
                pointer_show(g);
            }
            _ => {}
        }
    }
    g[me].inventory[battery] -= used;
    pointer_hide(g);
    restore_screen_area(g, area);
    let biggest = g.items.weapons[BIGGEST].scaled_radius;
    let (x, y) = (g[me].x, g[me].y);
    plasma_explode(g, x, y, (biggest - smallest) * used / 10 + smallest);
}

/// A box for each battery, and the button
fn draw_battery_dialog(g: &mut Game, count: i16) {
    draw_raised_box(g, 100, 100, 140, 65, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    let text = g.exe.pointed(&G_MSG_BATTERIES_TO_DISCHARGE);
    draw_text(g, 106, 105, text);
    let color = g.gfxvars.draw_color;
    for i in 0..count {
        let (x1, x2) = (i * 10 + 105, i * 10 + 115);
        g.hline(x1, x2, 118, color);
        g.vline(x1, 118, 128, color);
        g.hline(x1, x2, 128, color);
        g.vline(x2, 118, 128, color);
    }
    draw_raised_box(g, 125, 135, 50, 20, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    let text = g.exe.pointed(&G_MSG_ENGAGE);
    draw_text(g, 131, 140, text);
}

/// `plasma_draw_pixel` (3770:02fd), and without a texture `plasma_flat_pixel` (3770:0385): not over dirt or the own tank
fn plasma_draw_pixel(g: &mut Game, x: i16, y: i16) {
    let c = g.get_pixel(x, y);
    if Game::is_dirt(c) || PlayerId::new(c / 8) == g.game.current_player {
        return;
    }
    let color = if g.game.blast_texture.is_empty() {
        FIRE
    } else {
        texture_color(g, x - g.plasmafx.plasma_box_x0, y - g.plasmafx.plasma_box_y0)
    };
    g.put_pixel(x, y, color);
}

/// `plasma_erase_pixel` (3770:03eb)
fn plasma_erase_pixel(g: &mut Game, x: i16, y: i16) {
    if g.get_pixel(x, y) >= FIRE {
        draw_sky_pixel(g, x, y);
    }
}

/// `plasma_explode` (3770:041d)
fn plasma_explode(g: &mut Game, x: i16, y: i16, radius: i16) {
    let radius = radius.min(g.items.weapons[BIGGEST].scaled_radius);
    set_explosion_palette(g);
    let corner = offset_to_screen(g, x, y, -radius, -radius);
    (g.plasmafx.plasma_box_x0, g.plasmafx.plasma_box_y0) = corner;
    for i in 1..=radius {
        g.noise(if i % 2 != 0 { 100 } else { 200 });
        walk_disc_ring(g, x, y, i, FIRE, FIRE + FIRE_COLORS - 1, plasma_draw_pixel);
        palette_rotate(g, FIRE, FIRE_COLORS);
        kb_poll_scan(g);
    }
    for i in 1..130 {
        crackle(g, i);
        palette_rotate(g, FIRE, FIRE_COLORS);
        g.delay(5);
        kb_poll_scan(g);
    }
    g.end_of_noise();
    for i in FIRE..242 {
        set_vga_color(g, i, 9, 9, 31);
        g.delay(10);
    }
    walk_disc(g, x, y, radius, plasma_erase_pixel);
    let mut cursor = 0;
    while let Some(p) = next_living_player(g, &mut cursor) {
        if p == g.game.current_player {
            continue;
        }
        let distance = distance_to(g, x, y, p);
        if let Some(damage) = blast_damage(radius, distance) {
            let damage = damage + 80;
            hit_tank(g, p, if damage > 100 { 110 } else { damage }, true);
        }
    }
}
