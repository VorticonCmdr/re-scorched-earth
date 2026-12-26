//! A tank dies in a shower of little stars (`deathstar.c`, segment 4be7).

use crate::dirtcolumns::mark_dirt_columns;
use crate::initgfx::set_draw_color;
use crate::platform::x87::{X87, x87};
use crate::projectiles::DEGREES;
use crate::state::Game;
use crate::tankicon::{draw_sky_pixel_wrap, put_pixel_wrap};
use crate::uidisc::offset_to_screen;
use crate::vgacolor::set_vga_color;

const STAR: i16 = 0xfa;

/// A cross that grows
#[derive(Clone, Copy, Default)]
struct Star {
    x: i16,
    y: i16,
    size: i16,
    /// 1 to 6
    max_size: i16,
}

impl Star {
    const fn points(&self) -> [(i16, i16); 4] {
        let Self { x, y, size, .. } = *self;
        [(x + size, y), (x - size, y), (x, y - size), (x, y + size)]
    }
}

/// `death_star_burst` (4be7:000f): 60 stars, 10 at the same time
pub fn death_star_burst(g: &mut Game, x: i16, y: i16) {
    set_vga_color(g, STAR, 63, 45, 20);
    set_draw_color(g, STAR);
    let (mut min_x, mut max_x) = (x, x);
    let mut stars: [Option<Star>; 10] = [None; 10];
    // the first round starts at the second place
    stars.rotate_left(1);
    let mut count = 0;
    'all: loop {
        for place in &mut stars {
            if count >= 60 {
                break 'all;
            }
            let Some(star) = place else {
                let angle = f64::from(x87(g.random.random_below(360)) * x87(DEGREES));
                let distance = x87(g.random.random_below(10));
                let dx = (X87::cos(angle) * distance).trunc_to_i16();
                let dy = (X87::sin(angle) * distance).trunc_to_i16();
                let (x, y) = offset_to_screen(g, x, y, dx, dy);
                *place = Some(Star { x, y, size: 0, max_size: g.random.random_below(6) + 1 });
                count += 1;
                continue;
            };
            for (x, y) in star.points() {
                draw_sky_pixel_wrap(g, x, y);
            }
            star.size += 1;
            if star.size > star.max_size {
                *place = None;
                continue;
            }
            for (x, y) in star.points() {
                put_pixel_wrap(g, x, y, STAR);
            }
            min_x = min_x.min(star.x - star.size);
            max_x = max_x.max(star.x + star.size);
        }
    }
    stars.rotate_right(1);
    for star in stars.iter().flatten().filter(|s| s.size > 0) {
        for (x, y) in star.points() {
            draw_sky_pixel_wrap(g, x, y);
        }
    }
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    if g.game.walls_wrap && (min_x < left || max_x > right) {
        mark_dirt_columns(g, left, right);
    }
    mark_dirt_columns(g, min_x, max_x);
}
