//! Riot Charge and Riot Blast, Riot Bomb and Heavy Riot Bomb (`riotfire.c`, segment 3f76): they remove dirt only.

use crate::dirtcolumns::{mark_dirt_columns, mark_dirt_radius};
use crate::drawtank::current_aim_angle;
use crate::exe::Exe;
use crate::exe::addresses::riotfire as at;
use crate::platform::num::{index, unsigned};
use crate::platform::x87::{X87, x87};
use crate::projectiles::DEGREES;
use crate::speaker::beep;
use crate::state::Game;
use crate::uidisc::offset_to_screen;
use crate::vgacolor::set_vga_color;
use crate::walkline::{Walk, walk_line};

const WAVE: i16 = 0xfe;
const SKY: i16 = 0x78;

pub struct State {
    /// draw only over this colour, -1: over all
    pub riot_match: i16,
    pub riot_color: i16,
    pub riot_min_col: i16,
    pub riot_max_col: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { riot_match: 0, riot_color: 0, riot_min_col: 0, riot_max_col: 0 }
    }
}

/// `riot_charge_fire` (3f76:000d): a wave in the direction of the barrel
pub fn riot_charge_fire(g: &mut Game, x: i16, y: i16) {
    let kind = index(g.weapon_radius());
    let radius = (x87(g.exe.all(&at::G_RIOT_RADIUS)[kind]) * x87(g.game.explosion_scale)).trunc_to_i16();
    let half = g.exe.all(&at::G_RIOT_HALF_ANGLE)[kind];
    let middle = current_aim_angle(g);
    riot_wave(g, x, y, middle - half, middle + half, radius);
    let x = g[g.game.current_player].x;
    mark_dirt_radius(g, x, 16);
    mark_dirt_columns(g, g.riotfire.riot_min_col, g.riotfire.riot_max_col);
}

/// The wave goes out, and then the sky follows it.
fn riot_wave(g: &mut Game, x: i16, y: i16, angle1: i16, angle2: i16, radius: i16) {
    g.riotfire.riot_min_col = 1000;
    g.riotfire.riot_max_col = 0;
    set_vga_color(g, WAVE, 40, 15, 15);
    for draw in [true, false] {
        for i in 1..radius {
            riot_arc(g, x, y, angle1, angle2, i, draw);
            // beyond 32 the number is too big for an int, and below 0 it becomes a high tone
            beep(g, unsigned((if draw { i } else { 10 - i }).wrapping_mul(1000)), 10);
        }
    }
}

/// `riot_arc_pixel` (3f76:0111): draws or clears one pixel of an arc and notes the range of changed columns
fn riot_arc_pixel(g: &mut Game, x: i16, y: i16) {
    if !g.in_rows(y) {
        return;
    }
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let x = match x {
        _ if g.in_columns(x) => x,
        _ if !g.game.walls_wrap => return,
        _ if x < left => right - (left - x - 1),
        _ => x - right + left - 1,
    };
    if g.riotfire.riot_match == -1 || g.get_pixel(x, y) == g.riotfire.riot_match {
        g.put_sky_or(x, y, g.riotfire.riot_color);
        g.riotfire.riot_min_col = g.riotfire.riot_min_col.min(x);
        g.riotfire.riot_max_col = g.riotfire.riot_max_col.max(x);
    }
}

/// `riot_arc` (3f76:01c1): one arc, as straight pieces
fn riot_arc(g: &mut Game, x: i16, y: i16, angle1: i16, angle2: i16, radius: i16, draw: bool) {
    let mut angle = f64::from(x87(angle1) * x87(DEGREES));
    let end = f64::from(x87(angle2) * x87(DEGREES));
    let point = |g: &mut Game, angle: f64| {
        let dx = (X87::cos(angle) * x87(radius)).trunc_to_i16();
        let dy = (X87::sin(angle) * x87(-radius)).trunc_to_i16();
        offset_to_screen(g, x, y, dx, dy)
    };
    let mut from = point(g, angle);
    (g.riotfire.riot_match, g.riotfire.riot_color) = if draw { (-1, WAVE) } else { (WAVE, SKY) };
    loop {
        let last = angle >= end;
        let to = point(g, if last { end } else { angle });
        walk_line(from.0, from.1, to.0, to.1, |x, y| {
            riot_arc_pixel(g, x, y);
            Walk::On
        });
        if last {
            return;
        }
        from = to;
        angle = f64::from(x87(angle) + x87(0.3));
    }
}

/// `riot_bomb_hit` (3f76:03bd): a full circle where the shot lands
pub fn riot_bomb_hit(g: &mut Game, x: i16, y: i16) {
    let radius = g.weapon_radius();
    riot_wave(g, x, y, 0, 360, radius);
    mark_dirt_columns(g, g.riotfire.riot_min_col, g.riotfire.riot_max_col);
}
