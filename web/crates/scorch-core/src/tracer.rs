//! The simple weapons and the explosion that most weapons use (`tracer.c`, segment 4d1e).

use crate::dirtcolumns::{mark_dirt_radius, settle_dirt};
use crate::disc::{distance_squared, draw_disc_ring, walk_disc, walk_disc_ring};
use crate::drawtank::hit_tank;
use crate::exe::Exe;
use crate::keyboard::kb_poll_scan;
use crate::palette::{palette_buffer_set, palette_rotate, palette_write};
use crate::platform::num::{low_word, unsigned};
use crate::platform::x87::x87;
use crate::player::{PlayerId, player_damage};
use crate::sky::draw_sky_pixel;
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::uidisc::offset_to_screen;

/// First colour of an explosion, and how many there are
pub const FIRE: i16 = 0xc8;
pub const FIRE_COLORS: i16 = 40;
/// The scaled radius of this weapon, Baby Nuke, is the smallest one for `draw_nuke_blast`.
pub const BABY_NUKE: i16 = 2;

pub struct State {
    pub blast_lo: i16,
    pub blast_hi: i16,
    pub tex_ox: i16,
    pub tex_oy: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { blast_lo: 0, blast_hi: 0, tex_ox: 0, tex_oy: 0 }
    }
}

impl Game {
    /// The loudspeaker, unless the sound is off
    pub fn noise(&mut self, frequency: u16) {
        if self.gfxvars.cfg_sound {
            self.machine.sound(frequency);
        }
    }

    pub fn end_of_noise(&mut self) {
        if self.gfxvars.cfg_sound {
            speaker_off(self);
        }
    }

    /// Radius (or kind) of the current weapon
    #[must_use]
    pub fn weapon_radius(&self) -> i16 {
        self.items.weapons[self.game.current_weapon].scaled_radius
    }
}

/// The sound while the colours of an explosion move: a new tone every 5 rounds
pub fn crackle(g: &mut Game, i: i16) {
    match i % 10 {
        5 => g.noise(100),
        0 => g.noise(200),
        _ => {}
    }
}

/// The start of several weapons: a tank that is hit directly loses all its health, but a shield absorbs the shot. Then the
/// result is `false`, and there is no explosion.
pub fn direct_hit(g: &mut Game) -> bool {
    let Some(p) = g.game.hit_player else { return true };
    if g.game.hit_was_shield {
        beep(g, 1000, 10);
        hit_tank(g, p, 10, false);
        return false;
    }
    let health = low_word(g[p].health.into());
    player_damage(g, p, health, true);
    true
}

pub fn distance_to(g: &mut Game, x: i16, y: i16, p: PlayerId) -> f64 {
    let square = f64::from(distance_squared(g, x, y, g[p].x, g[p].y));
    f64::from(x87(square).sqrt())
}

/// 100 in the middle, 0 at the edge; `None` outside of the radius
#[must_use]
pub fn blast_damage(radius: i16, distance: f64) -> Option<i16> {
    let inside = f64::from(radius) > distance;
    inside.then(|| ((x87(radius) - x87(distance)) * x87(100.0) / x87(radius)).trunc_to_i16())
}

/// The bigger the number of the weapon, the more damage. Above 100 it is always 110.
#[must_use]
pub fn weapon_damage(g: &Game, damage: i16) -> i16 {
    let damage = (g.game.current_weapon + 1) * damage;
    if damage > 100 { 110 } else { damage }
}

/// `tracer_hit` (4d1e:0002): only a sound
pub fn tracer_hit(g: &mut Game, _x: i16, _y: i16) {
    beep(g, 200, 30);
}

/// `missile_hit` (4d1e:0021)
pub fn missile_hit(g: &mut Game, x: i16, y: i16) {
    let radius = g.weapon_radius();
    if direct_hit(g) {
        explode(g, x, y, radius, false);
    }
}

/// 20 shades up and 20 down in the first 40 places of the buffer: red, or grey
pub fn ramp_palette(g: &mut Game, grey: bool) {
    for i in 0..FIRE_COLORS {
        let shade = if i < 20 { i * 63 / 19 } else { (39 - i) * 63 / 19 };
        let other = if grey { shade } else { 0 };
        palette_buffer_set(g, i, shade, other, other);
    }
}

/// `set_explosion_palette` (4d1e:00ae)
pub fn set_explosion_palette(g: &mut Game) {
    ramp_palette(g, false);
    palette_write(g, FIRE, FIRE_COLORS);
}

/// `blast_erase_pixel` (4d1e:0118): sky instead of the colours of this round
fn blast_erase_pixel(g: &mut Game, x: i16, y: i16) {
    let c = g.get_pixel(x, y);
    if (g.tracer.blast_lo..=g.tracer.blast_hi).contains(&c) {
        draw_sky_pixel(g, x, y);
    }
}

/// `explode` (4d1e:015a): rings of fire, then damage for every tank in range
pub fn explode(g: &mut Game, x: i16, y: i16, size: i16, settle: bool) {
    kb_poll_scan(g);
    g.noise(100);
    set_explosion_palette(g);
    if size >= g.items.weapons[BABY_NUKE].scaled_radius && !g.game.blast_texture.is_empty() {
        draw_nuke_blast(g, x, y, size);
    } else {
        let step = if size < 40 { 1 } else { 2 };
        let mut i = 1;
        while i <= size {
            g.noise(if step & i != 0 { 100 } else { 200 });
            let color = 220 - i * 20 / size;
            draw_disc_ring(g, x, y, i, color + 1, 240, color);
            i += step;
        }
        if size > 30 {
            for i in 1..50 {
                crackle(g, i);
                palette_rotate(g, FIRE, FIRE_COLORS);
                g.delay(5);
                kb_poll_scan(g);
            }
        }
        g.end_of_noise();
        if size > 30 {
            for i in 0..25 {
                palette_buffer_set(g, i, 0, 0, 0);
            }
            palette_write(g, FIRE, FIRE_COLORS);
            g.delay(20);
        }
        walk_disc(g, x, y, size, draw_sky_pixel);
    }
    mark_dirt_radius(g, x, size);
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        if !g[p].alive {
            continue;
        }
        let distance = distance_to(g, x, y, p);
        if let Some(damage) = blast_damage(size, distance) {
            hit_tank(g, p, weapon_damage(g, damage), true);
        }
    }
    kb_poll_scan(g);
    if settle {
        settle_dirt(g);
    }
}

/// The colour of a pixel of the plasma texture, seen from its corner. With wrapping walls the original can read behind the
/// end of the texture; here that is the first colour.
#[must_use]
pub fn texture_color(g: &Game, dx: i16, dy: i16) -> i16 {
    // C counts with 16 bits, and the texture can have almost 64 KB
    let place = dx.wrapping_add(dy.wrapping_mul(g.game.blast_texture_width));
    FIRE + g.game.blast_texture.get(usize::from(unsigned(place))).map_or(0, |c| i16::from(*c))
}

/// `blast_texture_pixel` (4d1e:039f)
fn blast_texture_pixel(g: &mut Game, x: i16, y: i16) {
    let color = texture_color(g, x - g.tracer.tex_ox, y - g.tracer.tex_oy);
    g.put_pixel(x, y, color);
}

/// `draw_nuke_blast` (4d1e:03e3): a ball of plasma that grows, moves its colours and then disappears colour by colour
fn draw_nuke_blast(g: &mut Game, x: i16, y: i16, size: i16) {
    (g.tracer.tex_ox, g.tracer.tex_oy) = offset_to_screen(g, x, y, -size, -size);
    for i in 1..=size {
        g.noise(if i % 2 != 0 { 100 } else { 200 });
        walk_disc_ring(g, x, y, i, FIRE, FIRE + FIRE_COLORS - 1, blast_texture_pixel);
        palette_rotate(g, FIRE, FIRE_COLORS);
    }
    for i in 1..100 {
        crackle(g, i);
        palette_rotate(g, FIRE, FIRE_COLORS);
        g.delay(5);
        kb_poll_scan(g);
    }
    g.end_of_noise();
    for color in (FIRE..FIRE + FIRE_COLORS).step_by(4) {
        g.tracer.blast_lo = color;
        g.tracer.blast_hi = color + 4;
        walk_disc(g, x, y, size, blast_erase_pixel);
        palette_rotate(g, FIRE, FIRE_COLORS);
        kb_poll_scan(g);
    }
}
