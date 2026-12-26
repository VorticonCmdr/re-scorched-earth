//! guidance.cpp -- guided shots and the power solver of the computer players (2e50).

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::guidance as at;
use crate::platform::x87::X87;
use crate::state::Game;

const DEGREES: f64 = 0.017453293;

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

// --- not ported yet ---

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
    todo!()
}

/// `lazy_boy_step` (2e50:00cf): straight to the target, up over land, or through it
pub fn lazy_boy_step(g: &mut Game) -> bool {
    todo!()
}

/// `homing_step` (2e50:099c): Heat and Vert Guidance
pub fn homing_step(g: &mut Game) -> bool {
    todo!()
}

/// `horz_guidance_step` (2e50:0c30)
pub fn horz_guidance_step(g: &mut Game) -> bool {
    todo!()
}

/// `is_guidance_item` (2e50:0ec1)
pub fn is_guidance_item(g: &mut Game, item: i16) -> bool {
    todo!()
}
