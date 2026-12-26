//! Flames for Napalm and for a dying tank (`flame.cpp`, segment 2d4f).

use crate::disc::walk_disc;
use crate::exe::Exe;
use crate::keyboard::kb_poll_scan;
use crate::palette::{palette_buffer_set, palette_rotate, palette_write};
use crate::platform::num::unsigned;
use crate::sky::draw_sky_pixel;
use crate::speaker::beep;
use crate::state::Game;

pub const FLAME: i16 = 0xaa;
pub const FLAME_COLORS: i16 = 30;
/// First of the five colours for burned dirt
const SCORCHED: i16 = 0x51;

pub struct State {
    pub flame_color: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { flame_color: 0 }
    }
}

/// `flame_pixel` (2d4f:0005): over sky, and dirt gets darker
fn flame_pixel(g: &mut Game, x: i16, y: i16) {
    let c = g.get_pixel(x, y);
    if (0x69..0xc8).contains(&c) {
        g.put_pixel(x, y, g.flame.flame_color);
    } else if Game::is_dirt(c) {
        let color = g.random.random_below(5) + SCORCHED;
        g.put_pixel(x, y, color);
    }
}

/// `set_scorched_dirt_palette` (2d4f:0073): 5 dark shades of the dirt colour
pub fn set_scorched_dirt_palette(g: &mut Game) {
    let (red, green, blue) = (g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue);
    for i in 0..5 {
        palette_buffer_set(g, i, (i + 1) * red / 6, (i + 1) * green / 6, (i + 1) * blue / 6);
    }
    palette_write(g, SCORCHED, 5);
}

/// `set_flame_palette` (2d4f:00cc): 10 reds, 10 oranges, 10 yellows
pub fn set_flame_palette(g: &mut Game) {
    set_scorched_dirt_palette(g);
    for i in 0..10 {
        palette_buffer_set(g, i, i * 2 + 43, i + 10, i + 10);
        palette_buffer_set(g, i + 10, i * 2 + 43, i * 2 + 10, i + 10);
        palette_buffer_set(g, i + 20, i * 2 + 43, i * 2 + 43, i + 10);
    }
    palette_write(g, FLAME, FLAME_COLORS);
}

/// A very low tone of no length: a click
pub fn click(g: &mut Game) {
    let tone = g.random.random_below(50);
    beep(g, unsigned(tone), 0);
}

/// One flame, wandering sideways as it rises. Returns the column of its top.
fn flame(g: &mut Game, mut x: i16, y: i16, height: i16, pause: Option<u16>) -> i16 {
    for i in 0..height {
        for (thinner, color) in [(0, 0xc7), (2, 0xbd), (4, 0xb3)] {
            if height - i > thinner {
                g.flame.flame_color = color;
                walk_disc(g, x, y - i * 2, (height - i - thinner) >> 1, flame_pixel);
                click(g);
            }
        }
        x += g.random.random_below(5) - 2;
        if let Some(ms) = pause {
            g.delay(ms);
        }
    }
    x
}

/// `draw_flame` (2d4f:014e)
pub fn draw_flame(g: &mut Game, x: i16, y: i16) {
    let height = g.random.random_below(10) + 5;
    flame(g, x, y, height, None);
}

/// 50 rounds of moving colours
pub fn flicker(g: &mut Game) {
    for _ in 0..50 {
        palette_rotate(g, FLAME, FLAME_COLORS);
        g.delay(5);
        kb_poll_scan(g);
        click(g);
    }
}

/// `death_flames` (2d4f:0258): six flames, a flicker, then the sky again around the last flame
pub fn death_flames(g: &mut Game, tank_x: i16, y: i16) {
    set_flame_palette(g);
    let mut x = tank_x;
    for _ in 0..6 {
        kb_poll_scan(g);
        x = g.random.random_below(11) + tank_x - 5;
        let height = g.random.random_below(10) + 10;
        x = flame(g, x, y, height, Some(2));
    }
    flicker(g);
    for row in y - 40..=y + 20 {
        for column in x - 40..=x + 40 {
            if g.get_pixel(column, row) >= FLAME {
                draw_sky_pixel(g, column, row);
            }
        }
    }
}

// land_draw_fractal (2d4f:043e) with fractal_init (2d4f:0645) and fractal_subdivide (2d4f:071d) are not ported: nothing calls
// land_draw_fractal.
