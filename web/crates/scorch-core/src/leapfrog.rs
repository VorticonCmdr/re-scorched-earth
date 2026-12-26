//! LeapFrog (`leapfrog.c`, segment 3382): three explosions, each one farther away and stronger.

use crate::drawtank::draw_all_tanks;
use crate::exe::addresses::leapfrog as at;
use crate::platform::num::index;
use crate::platform::x87::{X87, x87};
use crate::projectiles::{Launch, spawn_projectile};
use crate::state::Game;
use crate::tracer::{direct_hit, explode};

/// `leapfrog_hit` (3382:0006)
pub fn leapfrog_hit(g: &mut Game, x: i16, y: i16) {
    let s = *g.shot();
    let radius = x87(g.exe.all(&at::G_LEAPFROG_RADIUS)[index(s.leaps)]) * x87(g.game.explosion_scale);
    let radius = radius.trunc_to_i16();
    let i = g.game.projectile_index;
    g.game.shot_drawn_x[i] = x;
    g.game.shot_drawn_y[i] = y;
    if direct_hit(g) {
        explode(g, x, y, radius, false);
    }
    if s.leaps == 0 {
        return;
    }
    draw_all_tanks(g);
    let power = f64::from(x87(s.leap_power) / x87(1.5));
    let next = Launch {
        owner: s.owner,
        weapon: s.weapon,
        trigger: s.has_trigger,
        guidance: s.guidance,
        pooled: false,
        x,
        y,
        vx: f64::from(X87::cos(s.leap_angle) * x87(power)),
        vy: f64::from(X87::sin(s.leap_angle) * x87(power)),
    };
    if let Some(i) = spawn_projectile(g, next) {
        let next = &mut g.projectiles.projectiles[i];
        next.leaps = s.leaps - 1;
        next.leap_power = power;
        next.leap_angle = s.leap_angle;
    }
}
