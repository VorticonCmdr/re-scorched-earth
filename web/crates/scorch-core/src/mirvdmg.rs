//! MIRV and Death's Head (`mirvdmg.c`, segment 35d5). The warheads of one shot explode one after the other, and their damage
//! comes after the last one.

use crate::choices::PlayMode;
use crate::dirtcolumns::mark_dirt_radius;
use crate::disc::{draw_disc_ring, walk_disc};
use crate::drawtank::hit_tank;
use crate::exe::addresses::mirvdmg as at;
use crate::exe::{At, Exe};
use crate::palette::{palette_buffer_set, palette_rotate, palette_write};
use crate::platform::num::index;
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::projectiles::{Kind, Launch, settle_after_shot, spawn_projectile};
use crate::sky::draw_sky_pixel;
use crate::speaker::beep;
use crate::state::Game;
use crate::table::Table;
use crate::tracer::{FIRE, FIRE_COLORS, blast_damage, crackle, direct_hit, ramp_palette, weapon_damage};

pub struct State {
    pub mirv_hits: i16,
    pub mirv_landed: Table<(i16, i16)>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { mirv_hits: exe.get(&at::G_MIRV_HITS), mirv_landed: Table::new(100) }
    }
}

/// A number of the current weapon: the first is for MIRV, the second for Death's Head.
fn number(g: &Game, table: &At<i16>) -> i16 {
    g.exe.all(table)[index(g.weapon_radius())]
}

/// Also other weapons have warheads: the three shots of the triple turret.
fn warhead_radius(g: &Game) -> i16 {
    if Kind::of(g.game.current_weapon) == Kind::Warheads {
        (x87(number(g, &at::G_MIRV_RADIUS)) * x87(g.game.explosion_scale)).trunc_to_i16()
    } else {
        g.weapon_radius()
    }
}

/// `mirv_apply_damage` (35d5:0009)
pub fn mirv_apply_damage(g: &mut Game) {
    let radius = warhead_radius(g);
    if g.mirvdmg.mirv_hits == 0 {
        return;
    }
    for i in 1..if g.game.cfg_play_mode == PlayMode::Sequential { 50 } else { 5 } {
        crackle(g, i);
        palette_rotate(g, FIRE, FIRE_COLORS);
        g.delay(5);
    }
    g.end_of_noise();
    for i in 0..25 {
        palette_buffer_set(g, i, 0, 0, 0);
    }
    palette_write(g, FIRE, FIRE_COLORS);
    for i in 0..g.mirvdmg.mirv_hits {
        let (x, y) = g.mirvdmg.mirv_landed[i];
        for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
            if !g[p].alive {
                continue;
            }
            let (dx, dy) = (x87(x - g[p].x), x87(y - g[p].y));
            let distance = f64::from(x87(f64::from(dx * dx + dy * dy)).sqrt());
            if let Some(damage) = blast_damage(radius, distance) {
                hit_tank(g, p, weapon_damage(g, damage), true);
            }
        }
        walk_disc(g, x, y, radius, draw_sky_pixel);
    }
    g.mirvdmg.mirv_hits = 0;
    settle_after_shot(g);
}

/// `mirv_hit` (35d5:0239): the fire of one warhead, or nothing if the shot has not split yet
pub fn mirv_hit(g: &mut Game, x: i16, y: i16) {
    if g.shot().split.is_some() {
        beep(g, 200, 40);
        return;
    }
    let radius = warhead_radius(g);
    if !direct_hit(g) {
        return;
    }
    let hits = g.mirvdmg.mirv_hits;
    g.mirvdmg.mirv_landed[hits] = (x, y);
    g.mirvdmg.mirv_hits = hits + 1;
    if hits == 0 {
        ramp_palette(g, false);
        palette_rotate(g, FIRE, FIRE_COLORS);
    }
    g.noise(100);
    for i in 1..=radius {
        g.noise(if i % 2 != 0 { 100 } else { 200 });
        let color = 220 - i * 20 / radius;
        draw_disc_ring(g, x, y, i, color + 1, 240, color);
    }
    g.end_of_noise();
    mark_dirt_radius(g, x, radius);
    if g.game.cfg_play_mode != PlayMode::Sequential {
        mirv_apply_damage(g);
    }
}

/// `mirv_split` (35d5:041b): at the top of the flight, 5 or 9 warheads
pub fn mirv_split(g: &mut Game, i: i16) {
    let (count, spread) = (number(g, &at::G_MIRV_COUNT), number(g, &at::G_MIRV_SPREAD));
    g.projectiles.projectiles[i].split = None;
    let pooled = g.game.cfg_play_mode == PlayMode::Sequential;
    if pooled {
        g.projectiles.mirv_warheads_left = count;
        g.projectiles.projectiles[i].pooled = true;
    }
    beep(g, 100, 15);
    for n in 0..count {
        let faster = spread * (n - (count + 1) / 2);
        // this one is the shot itself
        if faster == 0 {
            continue;
        }
        let s = g.projectiles.projectiles[i];
        spawn_projectile(
            g,
            Launch {
                owner: s.owner,
                weapon: s.weapon,
                trigger: s.has_trigger,
                guidance: s.guidance,
                pooled,
                x: g.game.shot_drawn_x[i],
                y: g.game.shot_drawn_y[i],
                vx: f64::from(x87(s.motion.vx) + x87(faster)),
                vy: s.motion.vy,
            },
        );
    }
}
