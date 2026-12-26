//! Dirt weapons (`dirt.cpp`, segment 25a0).

use crate::choices::Walls;
use crate::dirtcolumns::{mark_dirt_columns, mark_dirt_radius, settle_dirt};
use crate::disc::{draw_disc_ring, walk_disc, wrap_x};
use crate::drawtank::{draw_all_tanks, erase_tank};
use crate::environment::draw_dirt_pixel;
use crate::keyboard::kb_poll_scan;
use crate::platform::num::unsigned;
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::sky::draw_sky_pixel;
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::vgacolor::set_vga_color;

/// `dirt_ball_hit` (25a0:0009): a growing disc of dirt.
pub fn dirt_ball_hit(g: &mut Game, x: i16, y: i16) {
    let radius = g.items.weapons[g.game.current_weapon].scaled_radius;
    for r in 1..radius {
        beep(g, unsigned((r % 5 + 1) * 100), 10);
        draw_disc_ring(g, x, y, r, 0x50, 0x68, 0x50);
        kb_poll_scan(g);
    }
    mark_dirt_radius(g, x, radius);
    draw_all_tanks(g);
    settle_dirt(g);
}

/// One of the five colours of a tank becomes a mixture of its own colour and that of the dirt.
fn fade_to_dirt(g: &mut Game, tank: PlayerId, f: f64) {
    let color = g.random.random_below(5) + g[tank].color;
    let mixed = |own: i16, dirt: i16| (x87(own) * x87(f) + (x87(1.0) - x87(f)) * x87(dirt)).trunc_to_i16();
    let red = mixed(g[tank].red, g.game.dirt_red);
    let green = mixed(g[tank].green, g.game.dirt_green);
    let blue = mixed(g[tank].blue, g.game.dirt_blue);
    set_vga_color(g, color, red, green, blue);
}

fn random_fraction(g: &mut Game) -> f64 {
    (x87(g.random.random_below(100)) / x87(100.0)).into()
}

/// Where the wedge grows. Sideways its rows are columns of the screen: `place` is the row on the screen then.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Wedge {
    Upright,
    Sideways,
}

impl Wedge {
    /// Dirt at this place of a row. Only the place must be in the field, not the row.
    fn finds_dirt(self, g: &mut Game, place: i16, row: i16) -> bool {
        let c = &g.gfxvars;
        let (field, x, y) = match self {
            Self::Upright => (c.field_left..=c.field_right, place, row),
            Self::Sideways => (c.field_top..=c.field_bottom, row, place),
        };
        field.contains(&place) && Game::is_dirt(g.get_pixel(x, y))
    }
}

/// How much wider the wedge gets with each row, if its side goes from the tip to `side`.
///
/// Dirt next to the tip, where `rows` is 0, would be a division by 0, which ends the original. The shot has cleared that place.
fn slope(side: f64, tip: i16, rows: i16) -> f64 {
    ((x87(side) - x87(tip)) / x87(rows)).abs().into()
}

/// `dirt_charge_hit` (25a0:0081): a wedge of dirt, upward, or sideways off a concrete side wall; also the death in
/// which a tank turns to dirt.
pub fn dirt_charge_hit(g: &mut Game, x: i16, y: i16) {
    let (mut dir, mut wedge) = (-1, Wedge::Upright);
    let dying = g.game.dying_tank;
    let (field_left, field_right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    if let Some(tank) = dying {
        for _ in 0..50 {
            let f = random_fraction(g);
            if g.gfxvars.cfg_sound {
                let pitch = g.random.random_below(200) + 100;
                g.machine.sound(unsigned(pitch));
            }
            fade_to_dirt(g, tank, f);
            if g.gfxvars.cfg_sound {
                speaker_off(g);
            }
            g.delay(5);
            kb_poll_scan(g);
        }
    } else {
        walk_disc(g, x, y, 3, draw_sky_pixel);
        if g.game.wall_type == Walls::Concrete {
            if y < g.gfxvars.field_top {
                dir = 1;
            } else if x < field_left {
                (dir, wedge) = (1, Wedge::Sideways);
            } else if x > field_right {
                (dir, wedge) = (-1, Wedge::Sideways);
            }
        }
    }
    let aspect = g.gfxvars.pixel_aspect;
    let c = &g.gfxvars;
    let (tip, first, last, step) = match wedge {
        Wedge::Upright => (x, y, if dir == 1 { c.field_bottom } else { c.field_top }, aspect),
        Wedge::Sideways => {
            (y, x, if dir == 1 { field_right } else { field_left }, f64::from(x87(1.0) / x87(aspect)))
        }
    };
    let wrap = g.game.walls_wrap && wedge == Wedge::Upright;
    let (mut left_step, mut right_step) = (step, step);
    let (mut left, mut right) = (f64::from(tip - 1), f64::from(tip + 1));
    let mut row = first;
    let mut rows = if g.game.cfg_extra_dirt { g.gfxvars.screen_bottom } else { g.gfxvars.screen_bottom / 3 };
    while rows > 0 {
        if let Some(tank) = dying {
            let f = random_fraction(g);
            fade_to_dirt(g, tank, f);
        }
        // dirt stops this side, which grows along the line from the tip to here from now on
        let mut i = tip;
        while f64::from(i) <= right {
            let mut place = i;
            if wrap && i > field_right {
                place = wrap_x(g, i);
                mark_dirt_columns(g, field_left, field_right);
            }
            if wedge.finds_dirt(g, place, row) {
                right = f64::from(place - 1);
                if tip != place - 1 {
                    right_step = slope(right, tip, row - first);
                }
            }
            i += 1;
        }
        let mut i = tip;
        while f64::from(i) >= left {
            if wrap && i < field_left {
                mark_dirt_columns(g, field_left, field_right);
            }
            // behind the left edge the original does not look on the other side
            if wedge.finds_dirt(g, i, row) {
                left = f64::from(i + 1);
                if tip != i + 1 {
                    left_step = slope(left, tip, row - first);
                }
            }
            i -= 1;
        }
        match wedge {
            Wedge::Upright => mark_dirt_columns(g, x87(left).trunc_to_i16(), x87(right).trunc_to_i16()),
            Wedge::Sideways => mark_dirt_columns(g, row, row),
        }
        if left == right {
            break;
        }
        let width = (x87(right) - x87(left) + x87(1.0)).trunc_to_i16();
        for _ in 0..width / 3 {
            let mut place = (x87(g.random.random_below(width)) + x87(left)).trunc_to_i16();
            if g.gfxvars.cfg_sound {
                g.machine.sound(300);
            }
            if wrap {
                place = wrap_x(g, place);
            }
            let c = &g.gfxvars;
            match wedge {
                Wedge::Upright if (field_left..=field_right).contains(&place) => draw_dirt_pixel(g, place, row),
                Wedge::Sideways if (c.field_top..=c.field_bottom).contains(&place) => draw_dirt_pixel(g, row, place),
                Wedge::Upright | Wedge::Sideways => {}
            }
            if g.gfxvars.cfg_sound {
                speaker_off(g);
            }
        }
        left = (x87(left) - x87(left_step)).into();
        right = (x87(right) + x87(right_step)).into();
        row += dir;
        if row == last {
            rows = 0;
        }
        kb_poll_scan(g);
        rows -= 1;
    }
    if let Some(tank) = dying {
        mark_dirt_radius(g, g[tank].x, 16);
        erase_tank(g, tank);
    }
    settle_dirt(g);
}
