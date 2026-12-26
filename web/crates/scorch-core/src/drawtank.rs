//! Tank, barrel, shield and parachute (`drawtank.cpp`, segment 4912).

use crate::disc::walk_ring;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, player_damage, player_set_angle, player_shield_percent};
use crate::shield::shield_absorb;
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::tankicon::draw_tank_body;
use crate::uidisc::offset_to_screen;
use crate::walkline::{Walk, walk_line};

/// C draws in this colour to erase.
const SKY: i16 = 0x78;
/// The shields with a ring of their own, places in `g.shield.shield_types`
const MAG_DEFLECTOR: i16 = 1;
const HEAVY_SHIELD: i16 = 4;
const SUPER_MAG: i16 = 5;

/// Where the barrel starts
fn turret(g: &Game, p: PlayerId) -> (i16, i16) {
    let p = &g[p];
    (p.facing * p.turret_dx + p.x, p.y + p.turret_dy)
}

/// `draw_tank` (4912:0007)
pub fn draw_tank(g: &mut Game, p: PlayerId, with_barrel: bool, erase: bool) {
    draw_tank_body(g, p, erase);
    let color = g[p].color;
    if with_barrel && g[p].barrel_x != 0 {
        let (x, y) = turret(g, p);
        draw_barrel_line(g, x, y, g[p].barrel_x, g[p].barrel_y, 0, color + 4);
    }
    if g[p].parachute_open {
        let (x, y) = (g[p].x, g[p].y - g[p].height);
        let (color, old_color) = if erase { (SKY, color + 6) } else { (color + 6, SKY) };
        draw_parachute(g, x, y, color, old_color);
    } else if player_shield_percent(g, p) > 0 {
        draw_shield(g, p, erase);
    }
}

/// `erase_tank` (4912:015d)
pub fn erase_tank(g: &mut Game, p: PlayerId) {
    erase_barrel(g, p);
    draw_tank(g, p, false, true);
    if player_shield_percent(g, p) > 0 {
        draw_shield(g, p, true);
    }
}

/// The barrel, if it has a place
fn erase_barrel(g: &mut Game, p: PlayerId) {
    let (tip_x, tip_y) = (g[p].barrel_x, g[p].barrel_y);
    if tip_x != 0 && tip_y != 0 {
        let (x, y) = turret(g, p);
        draw_barrel_line(g, x, y, tip_x, tip_y, g[p].color + 4, SKY);
    }
}

/// `update_barrel` (4912:021f): 1 if the end of the barrel moved
pub fn update_barrel(g: &mut Game, p: PlayerId) -> bool {
    let angle = f64::from(x87(g[p].angle) * x87(0.017453293));
    let (x, y) = turret(g, p);
    let length = x87(g[p].barrel_length);
    let cos = if g[p].facing == 1 { X87::cos(angle) } else { -X87::cos(angle) };
    let (dx, dy) = ((cos * length).trunc_to_i16(), (-X87::sin(angle) * length).trunc_to_i16());
    let tip = offset_to_screen(g, x, y, dx, dy);
    if tip == (g[p].barrel_x, g[p].barrel_y) {
        return false;
    }
    erase_barrel(g, p);
    (g[p].barrel_x, g[p].barrel_y) = tip;
    true
}

/// `draw_all_tanks` (4912:0465)
pub fn draw_all_tanks(g: &mut Game) {
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        if g[p].alive {
            draw_tank(g, p, true, false);
        }
    }
}

/// `hit_tank` (4912:04b2): the current player gets the grudge
pub fn hit_tank(g: &mut Game, p: PlayerId, damage: i16, hurt: bool) {
    if g.game.current_player != PlayerId::NOBODY {
        let shooter = g[g.game.current_player].index;
        g[p].grudge_game[shooter] += 1;
        g[p].grudge_round[shooter] += 1;
    }
    let damage = shield_absorb(g, p, damage);
    if damage > 0 && hurt {
        player_damage(g, p, damage, false);
    }
}

/// One pixel of the parachute: `old_color` 0x78 draws it, else it is erased.
fn parachute_pixel(g: &mut Game, x: i16, y: i16, color: i16, old_color: i16) {
    let behind = g.get_pixel(x, y);
    if old_color == SKY {
        if behind >= 0x69 {
            g.put_pixel(x, y, color);
        }
    } else if behind == old_color {
        draw_sky_pixel(g, x, y);
    }
}

/// `draw_parachute` (4912:0526)
pub fn draw_parachute(g: &mut Game, x: i16, y: i16, color: i16, old_color: i16) {
    let mut pixel = |dx: i16, up: i16| parachute_pixel(g, x + dx, y - up, color, old_color);
    for i in 0..7 {
        pixel(0, i);
    }
    for i in 0..6 {
        pixel(i + 2, i);
        pixel(-2 - i, i);
    }
    for i in 5..9 {
        pixel(i, 6);
        pixel(-i, 6);
    }
    for (width, up) in [(7, 7), (5, 8), (2, 9)] {
        for i in -width..=width {
            pixel(i, up);
        }
    }
}

/// `draw_barrel_line` (4912:08d5): colour 0x78 erases what has `old_color`.
/// `barrel_pixel` (4912:03ed) is the function for each point.
pub fn draw_barrel_line(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, old_color: i16, color: i16) {
    walk_line(x1, y1, x2, y2, |x, y| {
        if x < g.gfxvars.field_left || x > g.gfxvars.field_right {
            return Walk::Stop;
        }
        let behind = g.get_pixel(x, y);
        if color == SKY {
            if behind == old_color {
                draw_sky_pixel(g, x, y);
            }
        } else if behind > 0x4f && (x, y) != (x2, y2) {
            // the last pixel is left out
            g.put_pixel(x, y, color);
        }
        Walk::On
    });
}

/// `draw_shield` (4912:091b): only over sky. The callbacks for each pixel are `shield_ring_erase_pixel` (4912:00f1) and
/// `shield_ring_draw_pixel` (4912:0126).
pub fn draw_shield(g: &mut Game, p: PlayerId, erase: bool) {
    let color = g[p].color + 5;
    walk_shield_rings(g, p, |g, x, y| {
        let behind = g.get_pixel(x, y);
        if erase {
            if behind == color {
                draw_sky_pixel(g, x, y);
            }
        } else if behind >= 0x69 {
            g.put_pixel(x, y, color);
        }
    });
}

/// `walk_shield_rings` (4912:09a9)
pub fn walk_shield_rings(g: &mut Game, p: PlayerId, mut plot: impl FnMut(&mut Game, i16, i16)) {
    if player_shield_percent(g, p) == 0 {
        return;
    }
    let wrap = g.game.walls_wrap;
    let (x, y, kind) = (g[p].x, g[p].y, g[p].shield);
    let radius = g.shield.shield_types[kind].radius;
    if kind == MAG_DEFLECTOR {
        // mag_shield_clip (4912:095c): only the part above the tank
        let mut clipped = |g: &mut Game, px: i16, py: i16| {
            if x - 5 < px && x + 5 > px && y > py {
                plot(g, px, py);
            }
        };
        walk_ring(g, x, y, 13, &mut clipped);
        walk_ring(g, x, y, 16, clipped);
    } else {
        walk_ring(g, x, y, radius, &mut plot);
        if kind == HEAVY_SHIELD || kind == SUPER_MAG {
            walk_ring(g, x, y, radius - 1, plot);
        }
    }
    g.game.walls_wrap = wrap;
}

/// `current_aim_angle` (4912:0ad4): 0 to 180
#[must_use]
pub fn current_aim_angle(g: &Game) -> i16 {
    let p = &g[g.game.current_player];
    if p.facing == -1 { 180 - p.angle } else { p.angle }
}

/// `draw_tank_at` (4912:0b04): for the team screens
pub fn draw_tank_at(g: &mut Game, p: PlayerId, x: i16, y: i16, facing: i16, angle: i16) {
    let t = &g[p];
    let place = (t.x, t.y, t.barrel_x, t.barrel_y, t.angle, t.facing, t.shield_energy, t.parachute_open);
    let in_round = std::mem::replace(&mut g.game.in_round, false);
    (g[p].x, g[p].y) = (x, y);
    player_set_angle(g, p, facing, angle);
    (g[p].shield_energy, g[p].parachute_open) = (0, false);
    draw_tank(g, p, true, false);
    let t = &mut g[p];
    (t.x, t.y, t.barrel_x, t.barrel_y, t.angle, t.facing, t.shield_energy, t.parachute_open) = place;
    g.game.in_round = in_round;
}
