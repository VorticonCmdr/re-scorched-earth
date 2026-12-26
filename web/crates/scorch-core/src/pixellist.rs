//! Effects with the pixels of a tank (`pixellist.cpp`, segment 37d2).
//!
//! `crumble_pixels` (37d2:004a) was only for `tank_crumble`, which has no caller.

use crate::platform::x87::x87;
use crate::sky::draw_sky_pixel;
use crate::speaker::beep;
use crate::state::Game;
use crate::tankicon::Pixel;
use crate::timer::timer_ticks;

/// `clear_pixel_list` (37d2:000b): sky instead of the pixels
pub fn clear_pixel_list(g: &mut Game, x0: i16, y0: i16, list: &[Pixel]) {
    for p in list {
        draw_sky_pixel(g, p.x + x0, p.y + y0);
    }
}

struct Flying {
    vx: f64,
    vy: f64,
    x: f64,
    y: f64,
    color: i16,
}

/// `scatter_pixels` (37d2:0392): the pixels fly up and fall in a curve until they hit something. (With its last argument the
/// original can also only clear them, see `meteor.rs`.)
pub fn scatter_pixels(g: &mut Game, x0: i16, y0: i16, list: &[Pixel]) {
    let mut flying: Vec<_> = list
        .iter()
        .map(|p| {
            let (vx, vy) = g.random.random_direction();
            let (vx, vy) = (f64::from(x87(vx) * x87(400.0)), f64::from(x87(vy) * x87(400.0)));
            Flying { vx, vy: vy.abs(), x: (p.x + x0).into(), y: (p.y + y0).into(), color: p.color }
        })
        .collect();
    let mut last = timer_ticks(g);
    let mut active = true;
    while active {
        // C compares the difference as a signed number
        if timer_ticks(g).wrapping_sub(last).cast_signed() < 30 {
            continue;
        }
        last = timer_ticks(g);
        active = !flying.is_empty();
        flying.retain_mut(|p| p.step(g));
    }
}

impl Flying {
    /// One step of the flight; false at its end
    fn step(&mut self, g: &mut Game) -> bool {
        self.vy = (x87(self.vy) - x87(40.0)).into();
        let mut x = f64::from(x87(self.x) + x87(self.vx) / x87(70.0));
        let y = f64::from(x87(self.y) - x87(self.vy) / x87(70.0));
        let pixel = |x: f64, y: f64| (x87(x).trunc_to_i16(), x87(y).trunc_to_i16());
        let old = pixel(self.x, self.y);
        // the original keeps the old place then, so slow pixels never move
        if pixel(x, y) == old {
            return true;
        }
        let c = &g.gfxvars;
        let (left, right) = (f64::from(c.field_left), f64::from(c.field_right));
        let (top, bottom) = (f64::from(c.field_top), f64::from(c.field_bottom));
        let mut outside = y < top || y > bottom;
        if !outside && (x < left || x > right) {
            if !g.game.walls_wrap {
                outside = true;
            } else if x < left {
                x = (x87(right) - (x87(left) - x87(x) - x87(1.0))).into();
            } else {
                x = (x87(left) + (x87(x) - x87(right) - x87(1.0))).into();
            }
        }
        let new = pixel(x, y);
        if outside || g.get_pixel(new.0, new.1) < 0x69 {
            if (left..=right).contains(&self.x) && (top..=bottom).contains(&self.y) {
                draw_sky_pixel(g, old.0, old.1);
            }
            beep(g, 50, 0);
            return false;
        }
        draw_sky_pixel(g, old.0, old.1);
        g.put_pixel(new.0, new.1, self.color);
        (self.x, self.y) = (x, y);
        true
    }
}
