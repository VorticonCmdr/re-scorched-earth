//! Diggers and Sandhogs (`digger.cpp`, segment 251b): tunnels through dirt.

use crate::dirtcolumns::{mark_dirt_columns, mark_dirt_radius};
use crate::disc::walk_disc;
use crate::drawtank::hit_tank;
use crate::exe::Exe;
use crate::exe::addresses::digger as at;
use crate::keyboard::kb_poll_scan;
use crate::platform::num::int;
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::sky::draw_sky_pixel;
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::table::Table;
use crate::tracer::{blast_damage, distance_to};
use crate::vgacolor::set_vga_color;

const FLASH: i16 = 200;
/// A Sandhog goes straight on for so many steps.
const STRAIGHT: i16 = 20;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Tunnel {
    /// drawn
    pub x: i16,
    pub y: i16,
    /// `next_x == 0`: the tunnel has ended
    pub next_x: i16,
    pub next_y: i16,
    /// 0 to 7
    pub dir: i16,
}

pub struct State {
    pub tunnel_idle_steps: i16,
    pub tunnels: Table<Tunnel>,
    pub tunnel_count: i16,
    pub tunnels_left: i16,
    pub tunnel_xmin: i16,
    pub tunnel_xmax: i16,
    pub tunnel_explodes: bool,
    pub tunnel_straight: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            tunnel_idle_steps: exe.get(&at::G_TUNNEL_IDLE_STEPS),
            tunnels: Table::new(20),
            tunnel_count: 0,
            tunnels_left: 0,
            tunnel_xmin: 0,
            tunnel_xmax: 0,
            tunnel_explodes: false,
            tunnel_straight: Table::new(20),
        }
    }
}

/// `digger_hit` (251b:000a): a tank takes 10 damage; dirt starts the tunnels.
pub fn digger_hit(g: &mut Game, x: i16, y: i16) {
    if let Some(p) = g.game.hit_player {
        beep(g, 200, 40);
        return hit_tank(g, p, 10, !g.game.hit_was_shield);
    }
    if !Game::is_dirt(g.get_pixel(x, y)) {
        return beep(g, 200, 40);
    }
    if !g.in_columns(x) {
        return;
    }
    // C: `tunnel_count`, negative for Diggers
    let count = g.weapon_radius();
    g.digger.tunnel_explodes = count >= 0;
    g.digger.tunnels_left = if count < 0 { count * -2 } else { count };
    if g.gfxvars.cfg_sound {
        g.machine.sound(100);
        g.delay(10);
        speaker_off(g);
    }
    g.game.dirt_settle_defer = true;
    tunnel_run(g, x, y);
    mark_dirt_columns(g, g.digger.tunnel_xmin, g.digger.tunnel_xmax);
    g.game.dirt_settle_defer = false;
}

/// `laser_burn_pixel` (251b:0120)
fn laser_burn_pixel(g: &mut Game, x: i16, y: i16) {
    if g.random.random_below(2) == 1 {
        g.put_pixel(x, y, FLASH);
    }
}

/// `laser_burn_erase_pixel` (251b:014d)
fn laser_burn_erase_pixel(g: &mut Game, x: i16, y: i16) {
    if g.get_pixel(x, y) == FLASH {
        draw_sky_pixel(g, x, y);
    }
}

/// `sandhog_explode` (251b:017f): the charge at the end of a tunnel
fn sandhog_explode(g: &mut Game, x: i16, y: i16, r: i16) {
    g.noise(100);
    set_vga_color(g, FLASH, 60, 10, 10);
    walk_disc(g, x, y, r, laser_burn_pixel);
    mark_dirt_radius(g, x, r);
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        if !g[p].alive {
            continue;
        }
        let distance = distance_to(g, x, y, p);
        if let Some(damage) = blast_damage(r, distance) {
            hit_tank(g, p, (g.game.current_weapon + 1) * damage, true);
        }
    }
    walk_disc(g, x, y, r, laser_burn_erase_pixel);
    speaker_off(g);
}

/// `laser_burn` (251b:02a7): the same flash without damage
pub fn laser_burn(g: &mut Game, x: i16, y: i16, r: i16) {
    g.noise(100);
    walk_disc(g, x, y, r, laser_burn_pixel);
    mark_dirt_radius(g, x, r);
    walk_disc(g, x, y, r, laser_burn_erase_pixel);
    speaker_off(g);
}

/// The 8 directions, clockwise from the top, and for each one the pixel beside the tunnel
fn vectors(g: &Game, sides: bool) -> Table<(i16, i16)> {
    let numbers = g.exe.ints(if sides { &at::G_TUNNEL_SIDES } else { &at::G_TUNNEL_DIRS });
    Table::from(numbers.as_chunks().0.iter().map(|[x, y]| (*x, *y)).collect::<Vec<_>>())
}

/// `tunnel_widen` (251b:0307): clear dirt on both sides of a tunnel head
fn tunnel_widen(g: &mut Game, i: i16) {
    let t = g.digger.tunnels[i];
    let (dx, dy) = vectors(g, true)[t.dir];
    for (x, y) in [(t.x - dx, t.y - dy), (t.x + dx, t.y + dy)] {
        if Game::is_dirt(g.get_pixel(x, y)) {
            draw_sky_pixel(g, x, y);
        }
    }
}

/// `tunnel_pick_dir` (251b:03f1): the next step goes into a random neighbour that is dirt.
fn tunnel_pick_dir(g: &mut Game, i: i16) {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let t = g.digger.tunnels[i];
    let dirs = vectors(g, false);
    let mut open = Vec::new();
    for (dir, (dx, dy)) in dirs.iter().enumerate() {
        let x = match t.x + dx {
            x if !g.game.walls_wrap => x,
            x if x < left => right,
            x if x > right => left,
            x => x,
        };
        if Game::is_dirt(g.get_pixel(x, t.y + dy)) {
            open.push(int(dir));
        }
    }
    if open.is_empty() {
        let t = &mut g.digger.tunnels[i];
        (t.next_x, t.next_y) = (0, 0);
        return;
    }
    let mut dir = Table::from(open.clone())[g.random.random_below(int(open.len()))];
    if g.digger.tunnel_explodes && open.contains(&t.dir) {
        let straight = &mut g.digger.tunnel_straight[i];
        *straight -= 1;
        if *straight < 1 {
            *straight = STRAIGHT;
        } else {
            dir = t.dir;
        }
    }
    let next_x = match t.x + dirs[dir].0 {
        x if x < left => right,
        x if x > right => left,
        x => x,
    };
    g.digger.tunnels[i] = Tunnel { next_x, next_y: t.y + dirs[dir].1, dir, ..t };
    g.digger.tunnel_xmin = g.digger.tunnel_xmin.min(next_x - 1);
    g.digger.tunnel_xmax = g.digger.tunnel_xmax.max(next_x + 1);
}

/// `tunnel_run` (251b:05f8)
fn tunnel_run(g: &mut Game, x: i16, y: i16) {
    g.digger.tunnel_xmin = x;
    g.digger.tunnel_xmax = x;
    let first = &mut g.digger.tunnels[0];
    (first.x, first.y) = (x, y);
    g.digger.tunnel_straight[0] = STRAIGHT;
    tunnel_pick_dir(g, 0);
    g.digger.tunnel_count = 1;
    g.digger.tunnels_left -= 1;
    while g.digger.tunnel_count > 0 {
        tunnel_step(g);
        kb_poll_scan(g);
    }
}

/// `tunnel_step` (251b:0665): advance all heads; every 8th step may add one
fn tunnel_step(g: &mut Game) {
    for i in 0..g.digger.tunnel_count {
        if g.random.random_below(3) == 1 {
            tunnel_widen(g, i);
        }
    }
    let mut i = 0;
    while i < g.digger.tunnel_count {
        let t = &mut g.digger.tunnels[i];
        (t.x, t.y) = (t.next_x, t.next_y);
        tunnel_pick_dir(g, i);
        let t = g.digger.tunnels[i];
        draw_sky_pixel(g, t.x, t.y);
        if t.next_x != 0 {
            i += 1;
            continue;
        }
        if g.digger.tunnel_explodes {
            let radius = (x87(g.game.explosion_scale) * x87(10.0)).trunc_to_i16();
            sandhog_explode(g, t.x, t.y, radius);
        }
        // the last one takes its place, but not its number of straight steps
        g.digger.tunnel_count -= 1;
        g.digger.tunnels[i] = g.digger.tunnels[g.digger.tunnel_count];
    }
    let count = g.digger.tunnel_count;
    if g.digger.tunnels_left <= 0 || count >= 20 {
        return;
    }
    g.digger.tunnel_idle_steps += 1;
    if g.digger.tunnel_idle_steps % 8 != 0 || count == 0 {
        return;
    }
    let from = g.digger.tunnels[g.random.random_below(count)];
    let t = &mut g.digger.tunnels[count];
    (t.x, t.y) = (from.x, from.y);
    t.dir = if from.dir >= 7 { 0 } else { from.dir + 1 };
    g.digger.tunnel_straight[count] = STRAIGHT;
    tunnel_pick_dir(g, count);
    if g.digger.tunnels[count].next_x != 0 {
        g.digger.tunnel_count += 1;
        g.digger.tunnels_left -= 1;
        g.digger.tunnel_idle_steps = 0;
    }
}
