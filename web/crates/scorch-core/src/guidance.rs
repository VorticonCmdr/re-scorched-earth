//! guidance.cpp -- guided shots and the power solver of the computer players (2e50).

use crate::dirtcolumns::mark_dirt_columns;
use crate::exe::Exe;
use crate::exe::addresses::{game::G_HEAT_RANGE, guidance as at};
use crate::intdist::int_distance;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, Target};
use crate::projectiles::{DEGREES, detonate_shot, erase_shot, free_projectile, move_shot_to};
use crate::sky::draw_sky_pixel;
use crate::speaker::beep;
use crate::state::Game;

/// The barrel of a tank, from its type.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Barrel {
    /// C: `barrel_length`
    pub length: i16,
    /// C: `turret_dx`, `turret_dy`
    pub base: (i16, i16),
}

/// The tank that wants to shoot.
#[derive(Clone, Copy, Debug)]
pub struct Shooter {
    pub x: i16,
    pub y: i16,
    pub barrel: Barrel,
    /// 1 right, -1 left
    pub facing: i16,
    /// C: the `health` of the player, a tenth of the highest power
    pub health: i32,
}

/// What decides about a flight.
#[derive(Clone, Copy, Debug)]
pub struct Physics {
    /// C: `cfg_gravity`
    pub gravity: f64,
    /// C: `g_wind`
    pub wind: i16,
    /// C: `g_pixel_aspect`
    pub pixel_aspect: f64,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum NoPower {
    /// C: -1, more power needed than the tank has
    OutOfReach,
    /// C: -2, no power is enough with this angle
    WrongAngle,
}

/// What `solve_power` may do if there is no solution.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum KeepAngle {
    Yes,
    /// raise the angle until there is a solution
    No,
}

/// `solve_power` (2e50:05e9): the power to hit a point with an angle.
///
/// # Errors
/// If there is no such power. Never with `KeepAngle::No`.
pub fn solve_power(
    p: &Shooter,
    aim_angle: &mut i16,
    physics: &Physics,
    target_x: i16,
    target_y: i16,
    keep: KeepAngle,
) -> Result<i16, NoPower> {
    let x87 = X87::from;
    let facing = match *aim_angle {
        ..90 => 1,
        90 => p.facing,
        91.. => -1,
    };
    loop {
        let mut wind = f64::from(X87::from(physics.wind) / X87::from(2000.0_f32));
        let mut gravity = physics.gravity;
        let flat = if *aim_angle <= 90 { *aim_angle } else { 180 - *aim_angle };
        let mut angle = f64::from(X87::from(flat) * x87(DEGREES));
        let length = X87::from(p.barrel.length);
        let y = f64::from(X87::from(p.y.wrapping_add(p.barrel.base.1)) - X87::sin(angle) * length);
        let turned = f64::from(X87::from(*aim_angle) * x87(DEGREES));
        let base_x = p.x.wrapping_add(p.barrel.base.0.wrapping_mul(facing));
        let x = f64::from(X87::cos(turned) * length + X87::from(base_x));
        let mut dx = f64::from(X87::from(target_x) - x87(x));
        if dx < 0.0 {
            dx = -dx;
            wind = -wind;
        }
        let mut dy = f64::from(x87(y) - X87::from(target_y));
        dx = f64::from(x87(dx) / x87(physics.pixel_aspect));
        if wind != 0.0 && dx != 0.0 {
            // turn the picture so that wind and gravity together point down
            let wind_angle = f64::from(X87::atan(f64::from(x87(wind) / x87(gravity))));
            let tilt = f64::from(X87::atan(f64::from(x87(dy) / x87(dx))) - x87(wind_angle));
            let d = f64::from(x87(f64::from(x87(dx) * x87(dx) + x87(dy) * x87(dy))).sqrt());
            let force = f64::from(x87(gravity) * x87(gravity) + x87(wind) * x87(wind));
            gravity = f64::from(x87(force).sqrt());
            angle = f64::from(x87(angle) - x87(wind_angle));
            dx = f64::from(X87::cos(tilt) * x87(d));
            dy = f64::from(X87::sin(tilt) * x87(d));
        }
        let c = f64::from(X87::cos(angle));
        let c = f64::from(x87(c) * x87(c));
        let d = f64::from((X87::tan(angle) * x87(dx) - x87(dy)) * (X87::from(2.0_f32) * x87(c)));
        if d == 0.0 {
            match keep {
                KeepAngle::Yes => return Err(NoPower::WrongAngle),
                KeepAngle::No => {
                    *aim_angle += 1;
                    continue;
                }
            }
        }
        let mut power = f64::from(x87(gravity) * x87(dx) * x87(dx) / x87(d));
        if power < 0.0 {
            power = -power;
            if keep == KeepAngle::Yes {
                return Err(NoPower::OutOfReach);
            }
        }
        power = f64::from(x87(power).sqrt() * X87::from(50.0_f32));
        if keep == KeepAngle::Yes && X87::from(p.health.wrapping_mul(10)) < x87(power) {
            return Err(NoPower::OutOfReach);
        }
        return Ok(x87(power).trunc_to_i16());
    }
}

pub struct State {
    pub lazy_boy_steps: f64,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { lazy_boy_steps: exe.get(&at::G_LAZY_BOY_STEPS) }
    }
}

/// `heat_find_target` (2e50:0001): the first living tank within the range
pub fn heat_find_target(g: &mut Game, x: i16, y: i16) -> bool {
    let range = g.exe.get(&G_HEAT_RANGE);
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        let (tank_x, tank_y) = (g[p].x, g[p].y);
        if g.shot().owner != p && g[p].alive && int_distance(g, x, y, tank_x, tank_y) < range {
            let s = g.shot_mut();
            s.target = Some(Target::Player(p));
            (s.target_x, s.target_y) = (tank_x, tank_y);
            return true;
        }
    }
    false
}

/// Is a pixel of this colour part of the target? C compares the address `&g_players[color / 8]`. Dirt of the colours 50h
/// to 57h gives the place behind the last player, and that is the address that stands for a target on the ground.
fn is_target(g: &Game, color: i16) -> bool {
    let target = match color / 8 {
        10 => Target::Ground,
        11.. => return false,
        i => Target::Player(PlayerId::new(i)),
    };
    g.shot().target == Some(target)
}

/// Notes which tank has this colour. Returns `false` if it is the shield of the shooter.
fn hits_tank(g: &mut Game, color: i16) -> bool {
    let p = PlayerId::new(color / 8);
    g.game.hit_player = Some(p);
    if color % 8 == 5 {
        g.game.hit_was_shield = true;
    }
    g.shot().owner != p || !g.game.hit_was_shield
}

fn detonate_here(g: &mut Game, x: i16, y: i16) -> bool {
    detonate_shot(g, x, y);
    free_projectile(g, g.game.projectile_index);
    false
}

/// `lazy_boy_step` (2e50:00cf): straight to the target, up over land, or through it. Always `false`: the rest of
/// `update_projectiles` is not for this shot.
pub fn lazy_boy_step(g: &mut Game) -> bool {
    g.guidance.lazy_boy_steps = f64::from(x87(g.projectiles.step.time) * x87(500.0));
    let s = *g.shot();
    let (mut px, mut py) = (s.motion.px, s.motion.py);
    let (mut x, mut y) = s.motion.pixel();
    while g.guidance.lazy_boy_steps > 0.0 {
        let mut dx = f64::from(x87(s.target_x) - x87(px));
        let mut dy = f64::from(x87(s.target_y) - x87(py));
        let longest = dx.abs().max(dy.abs());
        if longest == 0.0 {
            return false;
        }
        dx = f64::from(x87(dx) / x87(longest));
        dy = f64::from(x87(dy) / x87(longest));
        let next_x = (x87(px) + x87(dx)).trunc_to_i16();
        let next_y = (x87(py) + x87(dy)).trunc_to_i16();
        let mut ix = next_x - x87(px).trunc_to_i16();
        let mut iy = next_y - x87(py).trunc_to_i16();
        let moved = ix != 0 || iy != 0;
        if moved {
            let mut c = g.get_pixel(next_x, next_y);
            if c < 0x69 && !is_target(g, c) {
                let mut blocked = true;
                if ix != 0 {
                    if y == g.gfxvars.field_top {
                        iy = 0;
                        dy = 0.0;
                    } else {
                        (dx, dy) = (0.0, -1.0);
                        (ix, iy) = (0, -1);
                    }
                    c = g.get_pixel(x + ix, y + iy);
                    blocked = c <= 0x69 && !is_target(g, c);
                }
                if blocked {
                    if c < 0x50 && hits_tank(g, c) {
                        erase_shot(g);
                        return detonate_here(g, x, y);
                    }
                    beep(g, 1000, 10);
                    mark_dirt_columns(g, x + ix, x + ix);
                    draw_sky_pixel(g, x + ix, y + iy);
                }
            }
        }
        px = f64::from(x87(px) + x87(dx));
        py = f64::from(x87(py) + x87(dy));
        if moved {
            (x, y) = (x + ix, y + iy);
            (g.game.shot_vx, g.game.shot_vy) = (ix.into(), iy.into());
            let m = &mut g.shot_mut().motion;
            (m.vx, m.vy) = (ix.into(), iy.into());
            let c = g.get_pixel(x, y);
            if c < 0x50 {
                if hits_tank(g, c) {
                    return detonate_here(g, x, y);
                }
                g.game.hit_player = None;
                g.game.hit_was_shield = false;
            }
            if (s.target_x, s.target_y) == (x, y) {
                return detonate_here(g, x, y);
            }
            move_shot_to(g, x, y);
        }
        g.guidance.lazy_boy_steps = f64::from(x87(g.guidance.lazy_boy_steps) - x87(1.0));
    }
    let s = g.shot_mut();
    (s.x, s.y) = (x, y);
    (s.motion.px, s.motion.py) = (px, py);
    false
}

/// `homing_step` (2e50:099c): Heat and Vert Guidance
pub fn homing_step(g: &mut Game) -> bool {
    pull_to_target(g, |time, root| x87(10000.0) * time / root)
}

/// `horz_guidance_step` (2e50:0c30)
pub fn horz_guidance_step(g: &mut Game) -> bool {
    pull_to_target(g, |time, root| time / root * x87(15000.0))
}

/// Pulls the shot to its target until it has passed it. `strength` gets the time of a step and the root of the distance.
fn pull_to_target(g: &mut Game, strength: fn(X87, X87) -> X87) -> bool {
    let s = *g.shot();
    let dx = f64::from(x87(s.target_x) - x87(s.motion.px));
    let dy = f64::from(x87(s.motion.py) - x87(s.target_y));
    let passed = (dx < 0.0 && s.side_x < 0)
        || (dx > 0.0 && s.side_x > 0)
        || (dy < 0.0 && s.side_y > 0)
        || (dy > 0.0 && s.side_y < 0);
    if passed {
        if s.explode_on_pass {
            erase_shot(g);
            let (x, y) = s.motion.pixel();
            return detonate_here(g, x, y);
        }
        g.shot_mut().step = None;
        return true;
    }
    let square = f64::from(x87(dx) * x87(dx) + x87(dy) * x87(dy));
    if square >= 0.001 {
        let distance = f64::from(x87(square).sqrt());
        let pull = f64::from(strength(x87(g.projectiles.step.time), x87(distance).sqrt()));
        let m = &mut g.shot_mut().motion;
        m.vx = f64::from(x87(m.vx) + x87(pull) * x87(dx));
        m.vy = f64::from(x87(m.vy) + x87(pull) * x87(dy));
    }
    true
}

/// `is_guidance_item` (2e50:0ec1)
pub fn is_guidance_item(g: &mut Game, item: i16) -> bool {
    g.game.item_no_guidance < item && item <= g.game.item_lazy_boy
}
