//! Lines that call a function for each point, and the death of a tank (`walkline.cpp`, segment 271b).
//!
//! `tank_crumble` (271b:0884) has no caller.

use crate::award::award_kill;
use crate::choices::{PlayMode, Talking};
use crate::comments::say_die_comment;
use crate::deathmelt::death_melt;
use crate::dirt::dirt_charge_hit;
use crate::dirtcolumns::{mark_dirt_radius, settle_dirt};
use crate::disc::{distance_squared, walk_disc, wrap_x};
use crate::drawtank::{draw_shield, draw_tank, erase_tank, hit_tank};
use crate::exe::Exe;
use crate::exe::addresses::game::G_STATUS_Y;
use crate::flame::death_flames;
use crate::font::draw_text;
use crate::funky::funky_explode;
use crate::fuzzyblast::fuzzy_blast_death;
use crate::initgfx::set_draw_color;
use crate::keyboard::kb_poll_scan;
use crate::palette::{palette_read, palette_rotate};
use crate::pixellist::scatter_pixels;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, next_living_player, player_damage, player_shield_percent};
use crate::playersetup::set_player_palette;
use crate::retreat::erase_player_bar;
use crate::sky::draw_sky_pixel;
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::tankicon::tank_pixel_list;
use crate::tracer::explode;
use crate::uidisc::offset_to_screen;
use crate::vgacolor::set_vga_color;

/// What the function of a walk wants next. C: 1 and 0.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Walk {
    On,
    Stop,
}

/// `walk_line` (271b:0733): Bresenham from (x0, y0) to (x1, y1), both included.
///
/// 16-bit integers wrap in the original, and shots do fly that far, so they wrap here too.
pub fn walk_line(x0: i16, y0: i16, x1: i16, y1: i16, mut step: impl FnMut(i16, i16) -> Walk) {
    let (mut x, mut y) = (x0, y0);
    let mut dx = x1.wrapping_sub(x0);
    let mut dy = y1.wrapping_sub(y0);
    let sx = if dx < 0 { -1 } else { 1 };
    let sy = if dy < 0 { -1 } else { 1 };
    dx = dx.wrapping_abs();
    dy = dy.wrapping_abs();
    // the step along the longer side
    let (ax, ay) = if dx < dy {
        std::mem::swap(&mut dx, &mut dy);
        (0, sy)
    } else {
        (sx, 0)
    };
    let straight = dy.wrapping_add(dy);
    let mut d = straight.wrapping_sub(dx);
    let diagonal = d.wrapping_sub(dx);
    let mut i: i16 = 0;
    while i <= dx {
        if step(x, y) == Walk::Stop {
            return;
        }
        if d < 0 {
            x = x.wrapping_add(ax);
            y = y.wrapping_add(ay);
            d = d.wrapping_add(straight);
        } else {
            x = x.wrapping_add(sx);
            y = y.wrapping_add(sy);
            d = d.wrapping_add(diagonal);
        }
        i = i.wrapping_add(1);
    }
}

pub struct State {
    pub ball_cx: i16,
    pub ball_cy: i16,
    pub ball_color: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { ball_cx: 0, ball_cy: 0, ball_color: 0 }
    }
}

/// `tank_dies` (271b:0005): name, comment and points, then one of eleven ways to die.
pub fn tank_dies(g: &mut Game, p: PlayerId) {
    let status_y = g.exe.get(&G_STATUS_Y);
    let mode = g.game.cfg_play_mode;
    if matches!(mode, PlayMode::Sequential | PlayMode::Synchronous) {
        let (x, end) = (g.play.status_x[4], g.play.status_x[5] - 1);
        g.fill_rect(x, status_y, end, status_y + 11, g.gfxvars.color_panel);
        set_draw_color(g, g[p].color);
        let name = g[p].name.clone();
        draw_text(g, x, status_y, &name);
    }
    award_kill(g, g.game.current_player, p);
    if g.game.cfg_talking_tanks == Talking::All || g[p].computer_type != 0 {
        say_die_comment(g, p);
    }
    let (x, y) = (g[p].x, g[p].y);
    g[p].alive = false;
    draw_tank(g, p, true, false);
    player_damage(g, p, 0, true);
    mark_dirt_radius(g, x, 16);
    let death = loop {
        let n = g.random.random_below(11);
        // a tank in a cavern does not melt
        if !(g.game.is_cavern && n == 8) {
            break n;
        }
    };
    if death < 6 {
        death_siren(g, g[p].color);
    }
    // the blasts of the first weapons, each with a break before the next; the last one makes the dirt fall
    let blasts = |g: &mut Game, count: i16| {
        for i in 1..=count {
            explode(g, x, y, g.items.weapons[i].scaled_radius, i == count);
            if i < count {
                g.delay(100);
            }
        }
    };
    match death {
        0 => {
            erase_tank(g, p);
            beep(g, 100, 10);
        }
        1..=3 => {
            blasts(g, death);
            erase_tank(g, p);
        }
        4 => {
            funky_explode(g, x, y, -1);
            erase_tank(g, p);
        }
        5 => {
            death_static_ball(g, x, y);
            erase_tank(g, p);
        }
        6 => {
            g.game.dying_tank = Some(p);
            dirt_charge_hit(g, x, y);
            g.game.dying_tank = None;
        }
        7 => {
            erase_tank(g, p);
            death_flames(g, g[p].x, g[p].y);
        }
        8 => death_melt(g, p),
        9 => {
            fuzzy_blast_death(g, x, y);
            erase_tank(g, p);
        }
        // the original has a twelfth way, death_star_burst, but the random number never gets that far
        _ => {
            if player_shield_percent(g, p) != 0 {
                draw_shield(g, p, true);
            }
            tank_fly_apart(g, p);
        }
    }
    settle_dirt(g);
    if mode == PlayMode::Simultaneous {
        clear_status(g, g[p].index, status_y);
    }
}

/// The bars and the weapon of player `i` go from the status lines of the simultaneous mode.
fn clear_status(g: &mut Game, i: i16, status_y: i16) {
    let bar = |g: &mut Game, left: i16, y: i16| {
        let x = i * 6 + left;
        erase_player_bar(g, x, status_y + y, x + 5, status_y + y + 9, i);
    };
    bar(g, g.play.status_x[1], 1);
    let icons = g.play.status_x[3];
    let color = g.gfxvars.color_panel;
    g.fill_rect(i * 11 + icons, status_y, (i + 1) * 11 + icons - 1, status_y + 11, color);
    if g.game.cfg_status_bar {
        bar(g, g.play.status2_x[1], 13);
        bar(g, g.play.status2_x[3], 13);
    }
}

/// `death_siren` (271b:03b5): the colours of the tank turn while a tone rises from 1000 to 4000 Hz again and again.
fn death_siren(g: &mut Game, color: i16) {
    let mut pitch = 1000;
    for _ in 0..40 {
        pitch += 200;
        if pitch > 4000 {
            pitch = 1000;
        }
        palette_read(g, color, 8);
        palette_rotate(g, color, 8);
        if g.gfxvars.cfg_sound {
            g.machine.sound(pitch);
        } else {
            g.delay(5);
        }
    }
    if g.gfxvars.cfg_sound {
        speaker_off(g);
    }
}

/// `static_ball_pixel` (271b:0427): one pixel in four appears.
fn static_ball_pixel(g: &mut Game, x: i16, y: i16) {
    let c = &g.gfxvars;
    let inside = (c.field_left..=c.field_right).contains(&x);
    if !(c.field_top..=c.field_bottom).contains(&y) || !inside && !g.game.walls_wrap {
        return;
    }
    let x = wrap_x(g, x);
    if g.random.random_below(4) == 2 {
        g.put_pixel(x, y, g.walkline.ball_color);
    }
}

/// `static_ball_mirror` (271b:04a3): the point in all four quarters around the centre
fn static_ball_mirror(g: &mut Game, x: i16, y: i16) {
    let (cx, cy) = (g.walkline.ball_cx, g.walkline.ball_cy);
    for (sx, sy) in [(1, 1), (1, -1), (-1, 1), (-1, -1)] {
        static_ball_pixel(g, cx + sx * x, cy + sy * y);
    }
}

/// `static_ball_erase_pixel` (271b:050e)
fn static_ball_erase_pixel(g: &mut Game, x: i16, y: i16) {
    if g.get_pixel(x, y) == g.walkline.ball_color {
        draw_sky_pixel(g, x, y);
    }
}

/// `death_static_ball` (271b:0543): a crackling ball grows out of the tank and does 20 damage to all others within it.
pub fn death_static_ball(g: &mut Game, x: i16, y: i16) {
    let max_radius = g.random.random_below(60) + 45;
    let color = 250;
    g.walkline.ball_color = color;
    set_draw_color(g, color);
    set_vga_color(g, color, 63, 45, 20);
    (g.walkline.ball_cx, g.walkline.ball_cy) = (x, y);
    let mut degrees = 0;
    for radius in (5..max_radius).step_by(2) {
        for _ in 0..4 {
            let angle = f64::from(x87(degrees) * x87(0.017453293));
            let along = |v: X87| (x87(radius) * v).trunc_to_i16();
            let (end_x, end_y) = offset_to_screen(g, 0, 0, along(X87::cos(angle)), along(X87::sin(angle)));
            degrees += g.random.random_below(30);
            if degrees > 90 {
                degrees -= 90;
            }
            if g.gfxvars.cfg_sound {
                g.machine.sound(10000);
            }
            walk_line(0, 0, end_x, end_y, |x, y| {
                static_ball_mirror(g, x, y);
                Walk::On
            });
            if g.gfxvars.cfg_sound {
                speaker_off(g);
            }
        }
        kb_poll_scan(g);
    }
    let mut cursor = 0;
    while let Some(p) = next_living_player(g, &mut cursor) {
        let (tank_x, tank_y) = (g[p].x, g[p].y);
        if (tank_x, tank_y) != (x, y) {
            let distance = distance_squared(g, x, y, tank_x, tank_y);
            if x87(f64::from(distance)).sqrt() < x87(max_radius) {
                hit_tank(g, p, 20, true);
            }
        }
    }
    walk_disc(g, x, y, max_radius, static_ball_erase_pixel);
    mark_dirt_radius(g, x, max_radius);
}

/// `tank_fly_apart` (271b:081b): the pixels of the tank fly away.
pub fn tank_fly_apart(g: &mut Game, p: PlayerId) {
    set_player_palette(g, p);
    let pixels = tank_pixel_list(g, p);
    scatter_pixels(g, g[p].x, g[p].y, &pixels);
}
