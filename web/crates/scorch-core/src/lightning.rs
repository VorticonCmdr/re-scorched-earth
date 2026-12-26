//! Thunder and lightning of the storm sky (`lightning.c`, segment 480f).

use crate::choices::Sky;
use crate::disc::wrap_x;
use crate::drawtank::hit_tank;
use crate::exe::Exe;
use crate::flame::set_scorched_dirt_palette;
use crate::palette::{palette_buffer_set, palette_write};
use crate::platform::num::unsigned;
use crate::player::PlayerId;
use crate::projectiles::settle_after_shot;
use crate::sky::draw_sky_pixel;
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::vgacolor::set_vga_color;
use crate::walkline::{Walk, walk_line};

pub struct State {
    /// where the last piece of the bolt has ended
    pub bolt_x: i16,
    pub bolt_y: i16,
    /// The bolt is at its end.
    pub bolt_flag38: bool,
    /// This piece is at its end.
    pub bolt_flag3a: bool,
    pub bolt_minx: i16,
    pub bolt_maxx: i16,
    pub bolt_maxy: i16,
    /// extra branches
    pub bolt_count: i16,
    pub bolt_tank_hit: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            bolt_x: 0,
            bolt_y: 0,
            bolt_flag38: false,
            bolt_flag3a: false,
            bolt_minx: 0,
            bolt_maxx: 0,
            bolt_maxy: 0,
            bolt_count: 0,
            bolt_tank_hit: false,
        }
    }
}

/// `lightning_step` (480f:000c): one pixel of the bolt. It ends at the sides of the field, at a tank and in the land;
/// in the sky it bends at one of 10 pixels.
pub fn lightning_step(g: &mut Game, x: i16, y: i16) -> Walk {
    let inside = (g.gfxvars.field_left..=g.gfxvars.field_right).contains(&x);
    if !inside && !g.game.walls_wrap {
        return end_of_bolt(g, x, y);
    }
    let x = wrap_x(g, x);
    let c = g.get_pixel(x, y);
    if c < 0x50 {
        if g.game.cfg_hostile_environment {
            hit_tank(g, PlayerId::new(c / 8), 10, true);
            g.lightning.bolt_tank_hit = true;
        }
        return end_of_bolt(g, x, y);
    }
    if c >= 0x69 {
        let l = &mut g.lightning;
        l.bolt_minx = l.bolt_minx.min(x);
        l.bolt_maxx = l.bolt_maxx.max(x);
        l.bolt_maxy = l.bolt_maxy.max(y);
        g.put_pixel(x, y, 0xff);
        if g.random.random_below(10) == 2 {
            (g.lightning.bolt_x, g.lightning.bolt_y) = (x, y);
            g.lightning.bolt_flag3a = true;
            return Walk::Stop;
        }
        return Walk::On;
    }
    let color = g.random.random_below(5) + 0x51;
    g.put_pixel(x, y, color);
    end_of_bolt(g, x, y)
}

fn end_of_bolt(g: &mut Game, x: i16, y: i16) -> Walk {
    (g.lightning.bolt_x, g.lightning.bolt_y) = (x, y);
    (g.lightning.bolt_flag38, g.lightning.bolt_flag3a) = (true, true);
    Walk::Stop
}

/// `thunder` (480f:0148): 2 to 5 short brightenings of the clouds with a click.
pub fn thunder(g: &mut Game) {
    if g.game.cfg_sky != Sky::Storm {
        return;
    }
    let n = g.random.random_below(4) + 2;
    for _ in 0..n {
        let pitch = g.random.random_below(100);
        beep(g, unsigned(pitch), 1);
        for light in [20, 0] {
            set_greys(g, 0, light);
            palette_write(g, 130, 20);
        }
        let ms = g.random.random_below(200);
        g.delay(unsigned(ms));
    }
}

/// The 20 greys of the clouds, from entry `first` of the palette buffer on
fn set_greys(g: &mut Game, first: i16, light: i16) {
    for i in 0..20 {
        let grey = i * 2 + light;
        palette_buffer_set(g, first + i, grey, grey, grey);
    }
}

/// `lightning_strike` (480f:0219): draw the bolt, brighten the sky, remove it.
pub fn lightning_strike(g: &mut Game) {
    if g.game.cfg_sky != Sky::Storm {
        return;
    }
    set_scorched_dirt_palette(g);
    let l = &mut g.lightning;
    l.bolt_tank_hit = false;
    (l.bolt_minx, l.bolt_maxx, l.bolt_maxy, l.bolt_count) = (1000, 0, 0, 0);
    set_vga_color(g, 255, 63, 63, 10);
    if g.gfxvars.cfg_sound {
        g.machine.sound(2000);
    }
    let x = g.random.random_below(g.gfxvars.field_right - g.gfxvars.field_left - 50) + 25;
    let top = g.gfxvars.field_top;
    lightning_bolt(g, x, top);
    for i in 0..10 {
        palette_buffer_set(g, i, i * 3, i * 3, i * 3 + 30);
    }
    set_greys(g, 10, 20);
    palette_write(g, 120, 30);
    for y in top..=g.lightning.bolt_maxy {
        for x in g.lightning.bolt_minx..=g.lightning.bolt_maxx {
            if g.get_pixel(x, y) == 255 {
                draw_sky_pixel(g, x, y);
            }
        }
    }
    for i in 0..10 {
        palette_buffer_set(g, i, i, i, i + 30);
    }
    set_greys(g, 10, 0);
    palette_write(g, 120, 30);
    if g.gfxvars.cfg_sound {
        speaker_off(g);
    }
    if g.lightning.bolt_tank_hit {
        settle_after_shot(g);
    }
}

/// `lightning_bolt` (480f:0390): a random piece towards the ground; calls itself at the end point, with up to about
/// 12 extra branches.
pub fn lightning_bolt(g: &mut Game, x: i16, y: i16) {
    let pitch = g.random.random_below(50);
    beep(g, unsigned(pitch), 0);
    let bottom = g.gfxvars.field_bottom;
    if y == bottom {
        return;
    }
    let d = bottom - y;
    let end = g.random.random_below(d + 1) + x - (d >> 1);
    (g.lightning.bolt_flag38, g.lightning.bolt_flag3a) = (false, false);
    walk_line(x, y, end, bottom, |x, y| lightning_step(g, x, y));
    if g.lightning.bolt_flag38 || !g.lightning.bolt_flag3a {
        return;
    }
    let (x, y) = (g.lightning.bolt_x, g.lightning.bolt_y);
    lightning_bolt(g, x, y);
    if g.lightning.bolt_count > 12 {
        return;
    }
    if g.random.random_below(10) > 7 {
        lightning_bolt(g, x, y);
        g.lightning.bolt_count += 1;
        if g.random.random_below(10) > 7 {
            lightning_bolt(g, x, y);
            g.lightning.bolt_count += 1;
        }
    }
}
