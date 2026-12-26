//! A tank sinks into the glowing ground (`deathmelt.c`, segment 352c).

use crate::dirtcolumns::mark_dirt_columns;
use crate::drawtank::{draw_barrel_line, draw_tank, erase_tank};
use crate::palette::{palette_buffer_set, palette_read, palette_rotate, palette_write};
use crate::platform::num::unsigned;
use crate::player::PlayerId;
use crate::sky::draw_sky_pixel;
use crate::speaker::{speaker_off, speaker_tone_on};
use crate::state::Game;

/// 5 colours of the glowing ground, then 10 of the beam, then 6 of the sparks
const EMBER: i16 = 0xaa;
const BEAM: i16 = 0xaf;
const SPARK: i16 = 0xb9;
const SPARK_COLORS: [(i16, i16, i16); 6] =
    [(63, 63, 10), (63, 43, 10), (53, 53, 10), (63, 63, 30), (63, 63, 10), (63, 63, 10)];
const HIGH_TONE: i16 = 5000;

/// `melt_pixel` (352c:0003): dirt and tanks begin to glow
fn melt_pixel(g: &mut Game, x: i16, y: i16) {
    if g.get_pixel(x, y) <= 0x69 {
        let color = g.random.random_below(5) + EMBER;
        g.put_pixel(x, y, color);
    }
}

/// `melt_remove_dirt` (352c:0047): it was meant to remove up to 4 pixels to the left or right, but the loop to the left never
/// runs (bug 37).
fn melt_remove_dirt(g: &mut Game, x: i16, y: i16) {
    let n = g.random.random_below(9) - 4;
    for x in x..=x + n {
        if g.get_pixel(x, y) < 0x69 {
            draw_sky_pixel(g, x, y);
        }
    }
}

fn melt_palette(g: &mut Game) {
    let dirt = (g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue);
    for i in 0..5 {
        let mix = |glow: i16, dirt: i16| ((i + 1) * glow + (4 - i) * dirt) / 5;
        palette_buffer_set(g, i, mix(63, dirt.0), mix(20, dirt.1), mix(20, dirt.2));
    }
    for i in 0..10 {
        palette_buffer_set(g, i + 5, 63 - i * 5, 63 - i * 5, 63);
    }
    for (i, (r, green, b)) in (15..).zip(SPARK_COLORS) {
        palette_buffer_set(g, i, r, green, b);
    }
    palette_write(g, EMBER, 21);
}

/// `death_melt` (352c:00c9)
pub fn death_melt(g: &mut Game, p: PlayerId) {
    melt_palette(g);
    let (top, bottom) = (g.gfxvars.field_top, g.gfxvars.field_bottom);
    let x = g[p].x;
    let mut range = bottom - g[p].y;
    if range > 10 {
        range -= 5;
    }
    let mut lowest = g.random.random_below(range) + g[p].y + 5;
    if lowest > bottom || g[p].y > lowest {
        lowest = bottom - 5;
    }
    let tank = &g[p];
    let (barrel_x, barrel_y) = (tank.facing * tank.turret_dx + x, tank.y + tank.turret_dy);
    let (tip_x, tip_y, color) = (tank.barrel_x, tank.barrel_y, tank.color + 4);
    draw_barrel_line(g, barrel_x, barrel_y, tip_x, tip_y, color, 0x78);
    sink(g, p, lowest);

    let sound = g.gfxvars.cfg_sound;
    if sound {
        speaker_tone_on(g, unsigned(HIGH_TONE));
    }
    for i in 0..6 {
        for y in (top + 1..=lowest).rev() {
            for x in [x + i, x - i].into_iter().take(if i == 0 { 1 } else { 2 }) {
                if g.get_pixel(x, y) > 0x69 {
                    g.put_pixel(x, y, i + BEAM);
                }
            }
        }
    }
    erase_tank(g, p);
    palette_read(g, BEAM, 10);
    for i in 1..=200 {
        if sound {
            speaker_tone_on(g, unsigned((HIGH_TONE + i * 10).min(15000)));
        }
        palette_rotate(g, BEAM, 10);
        let spark_x = g.random.random_below(21) + x - 10;
        let spark_y = g.random.random_below(lowest - top - 5) + top + 5;
        let color = g.random.random_below(6) + SPARK;
        g.put_pixel(spark_x, spark_y, color);
    }
    if sound {
        speaker_off(g);
    }
    for y in (top..=bottom).rev() {
        for x in x - 15..=x + 15 {
            if g.get_pixel(x, y) >= EMBER {
                draw_sky_pixel(g, x, y);
            }
        }
    }
    mark_dirt_columns(g, x - 15, x + 15);
}

/// The tank goes down row by row, with a wail, and the ground around it glows.
fn sink(g: &mut Game, p: PlayerId, lowest: i16) {
    let x = g[p].x;
    let mut wail = 0;
    let mut ready = false;
    while g[p].y <= lowest {
        if g.gfxvars.cfg_sound {
            match wail {
                0 => speaker_tone_on(g, unsigned(HIGH_TONE)),
                60 => speaker_tone_on(g, 300),
                _ => {}
            }
            wail = if wail >= 120 { 0 } else { wail + 1 };
        }
        let y = g[p].y;
        let n = g.random.random_below(19);
        if n != 0 {
            if n == 1 {
                let dx = g.random.random_below(25) - 12;
                melt_pixel(g, x + dx, y);
            }
            melt_pixel(g, x + n - 9, y + (n & 1));
            continue;
        }
        ready = !ready;
        if ready {
            continue;
        }
        draw_tank(g, p, false, true);
        let y = y + 1;
        g[p].y = y;
        draw_tank(g, p, false, false);
        melt_remove_dirt(g, x, y);
        for dx in -6..6 {
            melt_pixel(g, x + dx, y + 2);
        }
        for dx in -4..4 {
            melt_pixel(g, x + dx, y + 3);
        }
    }
}
