//! A tank dies in a grey cloud (`fuzzyblast.c`, segment 4451).

use crate::dirtcolumns::mark_dirt_radius;
use crate::disc::draw_disc_ring;
use crate::dissolve::dissolve_all;
use crate::exe::Exe;
use crate::palette::palette_write;
use crate::platform::num::unsigned;
use crate::platform::x87::{X87, x87};
use crate::projectiles::DEGREES;
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::tracer::{FIRE, FIRE_COLORS, ramp_palette};
use crate::uidisc::offset_to_screen;

pub struct State {
    pub blast_xmin: i16,
    pub blast_ymin: i16,
    pub blast_xmax: i16,
    pub blast_ymax: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { blast_xmin: 0, blast_ymin: 0, blast_xmax: 0, blast_ymax: 0 }
    }
}

/// `fuzzy_blast_disc` (4451:000f)
fn fuzzy_blast_disc(g: &mut Game, x: i16, y: i16, r: i16) {
    if g.gfxvars.cfg_sound {
        let tone = g.random.random_below(50);
        g.machine.sound(unsigned(tone));
    }
    for i in 1..=r {
        let color = 220 - i * 20 / r;
        draw_disc_ring(g, x, y, i, color + 1, 240, color);
    }
    let (right, bottom) = offset_to_screen(g, x, y, r, r);
    let (left, top) = offset_to_screen(g, x, y, -r, -r);
    let b = &mut g.fuzzyblast;
    b.blast_xmax = b.blast_xmax.max(right);
    b.blast_ymax = b.blast_ymax.max(bottom);
    b.blast_xmin = b.blast_xmin.min(left);
    b.blast_ymin = b.blast_ymin.min(top);
    mark_dirt_radius(g, x, r);
}

/// `fuzzy_blast_erase` (4451:00f5): (x, y) counts from the corner of the cloud
fn fuzzy_blast_erase(g: &mut Game, x: i16, y: i16) {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let y = g.fuzzyblast.blast_ymin + y;
    let x = match g.fuzzyblast.blast_xmin + x {
        x if g.in_columns(x) => x,
        _ if !g.game.walls_wrap => return,
        x if x < left => right - (left - x - 1),
        x => x - right + left - 1,
    };
    if g.get_pixel(x, y) >= 0xaa {
        draw_sky_pixel(g, x, y);
    }
}

/// `fuzzy_blast_death` (4451:016f): 61 discs, smaller and smaller, and farther and farther away
pub fn fuzzy_blast_death(g: &mut Game, x: i16, y: i16) {
    let b = &mut g.fuzzyblast;
    (b.blast_xmin, b.blast_xmax, b.blast_ymin, b.blast_ymax) = (x, x, y, y);
    ramp_palette(g, true);
    palette_write(g, FIRE, FIRE_COLORS);
    fuzzy_blast_disc(g, x, y, 30);
    for size in (6..=20).rev() {
        for _ in 0..4 {
            let distance = x87(g.random.random_below(40 - size));
            let angle = f64::from(x87(g.random.random_below(360)) * x87(DEGREES));
            let dx = (X87::cos(angle) * distance).trunc_to_i16();
            let dy = (X87::sin(angle) * distance).trunc_to_i16();
            let (disc_x, disc_y) = offset_to_screen(g, x, y, dx, dy);
            fuzzy_blast_disc(g, disc_x, disc_y, size);
        }
    }
    if g.gfxvars.cfg_sound {
        g.machine.nosound();
    }
    let (top, bottom) = (g.gfxvars.field_top, g.gfxvars.field_bottom);
    let b = &mut g.fuzzyblast;
    b.blast_xmin -= 1;
    b.blast_xmax += 1;
    b.blast_ymin = (b.blast_ymin - 1).max(top).min(bottom);
    b.blast_ymax = (b.blast_ymax + 1).min(bottom).max(top);
    let (width, height) = (b.blast_xmax - b.blast_xmin + 1, b.blast_ymax - b.blast_ymin + 1);
    dissolve_all(g, width, height, fuzzy_blast_erase);
}

// fuzzy_blast_damage (4451:0365) is not ported: only popcorn_hit calls it, and nothing calls that.
