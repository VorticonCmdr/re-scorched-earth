//! Lasers (`laser.c`, segment 3319): no shot flies, the light goes straight on until its energy is spent.

use crate::choices::Walls;
use crate::digger::laser_burn;
use crate::drawtank::{draw_shield, hit_tank};
use crate::exe::Exe;
use crate::exe::addresses::laser as at;
use crate::palette::palette_rotate;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, player_shield_percent};
use crate::shield::shield_recharge;
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::table::Table;
use crate::tankicon::put_pixel_wrap;
use crate::tracer::{FIRE, FIRE_COLORS, set_explosion_palette, texture_color};
use crate::vgacolor::set_vga_color;
use crate::walkline::{Walk, walk_line};

/// The colours of the three strands
const BEAM: [i16; 3] = [0xe6, 0xe7, 0xe8];
/// This shield takes the energy of a laser.
const SUPER_MAG: i16 = 5;

pub struct State {
    pub plasma_anim: i16,
    pub laser_energy: i16,
    pub laser_wave_a: Table<i16>,
    pub laser_wave_b: Table<i16>,
    pub laser_wave_pos: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            plasma_anim: exe.get(&at::G_PLASMA_ANIM),
            laser_energy: 0,
            laser_wave_a: Table::new(15),
            laser_wave_b: Table::new(15),
            laser_wave_pos: 0,
        }
    }
}

/// `laser_stub` (3319:0004): `fire_shot` knows the Laser and calls `laser_fire`.
pub fn laser_stub(_g: &mut Game, _x: i16, _y: i16) {}

/// `laser_make_side_wave` (3319:0016): how far the outer strands are away from the middle one
#[expect(clippy::approx_constant, reason = "the original has 2 pi with these digits only")]
fn laser_make_side_wave(g: &mut Game, angle: f64) {
    let angle = f64::from(x87(1.570795) + x87(angle));
    let sin = f64::from(X87::sin(angle) * x87(3.0));
    let cos = f64::from(X87::cos(angle) * x87(3.0));
    for i in 0..15 {
        let t = f64::from(x87(i) * x87(6.28318) / x87(15.0));
        let t = f64::from(X87::sin(t));
        g.laser.laser_wave_a[i] = (x87(t) * x87(cos)).trunc_to_i16();
        g.laser.laser_wave_b[i] = (x87(t) * x87(sin)).trunc_to_i16();
    }
}

/// The points of the three strands
fn strands(g: &Game, x: i16, y: i16) -> [(i16, i16); 3] {
    let i = g.laser.laser_wave_pos;
    let (dx, dy) = (g.laser.laser_wave_a[i], g.laser.laser_wave_b[i]);
    [(x, y), (dx + x, dy + y), (x - dx, y - dy)]
}

fn next_strands(g: &mut Game) {
    g.laser.laser_wave_pos += 1;
    if g.laser.laser_wave_pos >= 15 {
        g.laser.laser_wave_pos = 0;
    }
}

/// A beam goes on at the other side, but only if the walls wrap. It is not checked again: a long beam can still be outside.
fn beam_column(g: &Game, x: i16) -> Option<i16> {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let width = right - left + 1;
    match x {
        _ if g.in_columns(x) => Some(x),
        _ if g.game.wall_type != Walls::Wrap => None,
        _ if x < left => Some(x + width),
        _ => Some(x - width),
    }
}

/// `laser_erase_pixel` (3319:00d8)
fn laser_erase_pixel(g: &mut Game, x: i16, y: i16) -> Walk {
    let Some(x) = beam_column(g, x).filter(|_| g.in_rows(y)) else { return Walk::Stop };
    for ((x, y), color) in strands(g, x, y).into_iter().zip(BEAM) {
        if g.get_pixel(x, y) == color {
            draw_sky_pixel(g, x, y);
        }
    }
    next_strands(g);
    Walk::On
}

/// `laser_step` (3319:01fe): what the light meets, and the light itself
fn laser_step(g: &mut Game, x: i16, y: i16) -> Walk {
    let Some(x) = beam_column(g, x).filter(|_| g.in_rows(y)) else { return Walk::Stop };
    let c = g.get_pixel(x, y);
    if c < 0x50 {
        laser_hits_tank(g, x, y, c);
        g.laser.laser_energy = 0;
    } else if Game::is_dirt(c) {
        set_vga_color(g, FIRE, 60, 10, 10);
        laser_burn(g, x, y, 3);
        g.laser.laser_energy -= 40;
    }
    let [(x, y), a, b] = strands(g, x, y);
    g.put_pixel(x, y, BEAM[0]);
    put_pixel_wrap(g, a.0, a.1, BEAM[1]);
    put_pixel_wrap(g, b.0, b.1, BEAM[2]);
    next_strands(g);
    g.laser.laser_energy -= 40;
    if g.laser.laser_energy <= 0 { Walk::Stop } else { Walk::On }
}

fn laser_hits_tank(g: &mut Game, x: i16, y: i16, color: i16) {
    let p = PlayerId::new(color / 8);
    g.game.hit_player = Some(p);
    let mut t = g.laser.laser_energy / 5;
    if color % 8 == 5 && player_shield_percent(g, p) != 0 && g[p].shield == SUPER_MAG {
        return shield_recharge(g, p, t / 20);
    }
    let me = &g[g.game.current_player];
    let (red, green, blue) = (me.red, me.green, me.blue);
    set_vga_color(g, FIRE, red, green, blue);
    while t > 0 {
        laser_burn(g, x, y, 4);
        hit_tank(g, p, t.min(10), true);
        t -= 50;
    }
}

/// `plasma_laser_step` (3319:041e): three pixels of the plasma texture
fn plasma_laser_step(g: &mut Game, x: i16, y: i16) -> Walk {
    let Some(x) = beam_column(g, x) else { return Walk::Stop };
    let mut visible = false;
    for y in y - 1..=y + 1 {
        if g.in_rows(y) {
            visible = true;
            let color = texture_color(g, x % g.game.blast_texture_width, y % g.game.blast_texture_height);
            g.put_pixel(x, y, color);
        }
    }
    g.laser.plasma_anim += 1;
    if g.laser.plasma_anim > 3 {
        g.laser.plasma_anim = 0;
        palette_rotate(g, FIRE, FIRE_COLORS);
    }
    g.laser.laser_energy -= 25;
    if g.laser.laser_energy > 0 && visible { Walk::On } else { Walk::Stop }
}

/// `laser_fire` (3319:0516): `angle` in radians
pub fn laser_fire(g: &mut Game, x: i16, y: i16, power: i16, angle: f64) {
    g.laser.laser_energy = power * 10;
    let to_x = (X87::cos(angle) * x87(1000.0) + x87(x)).trunc_to_i16();
    let to_y = (x87(y) - X87::sin(angle) * x87(1000.0)).trunc_to_i16();
    let p = g.game.current_player;
    if player_shield_percent(g, p) != 0 {
        draw_shield(g, p, true);
    }
    // C: `kind`. No weapon has kind 1.
    match g.weapon_radius() {
        0 => {
            laser_make_side_wave(g, angle);
            set_vga_color(g, BEAM[0], 20, 60, 60);
            set_vga_color(g, BEAM[1], 20, 60, 20);
            set_vga_color(g, BEAM[2], 20, 20, 60);
            g.laser.laser_wave_pos = 0;
            walk_line(x, y, to_x, to_y, |x, y| laser_step(g, x, y));
            g.delay(100);
            g.laser.laser_wave_pos = 0;
            walk_line(x, y, to_x, to_y, |x, y| laser_erase_pixel(g, x, y));
        }
        1 => {
            set_explosion_palette(g);
            walk_line(x, y, to_x, to_y, |x, y| plasma_laser_step(g, x, y));
        }
        _ => {}
    }
    if player_shield_percent(g, p) != 0 {
        draw_shield(g, p, false);
    }
}
