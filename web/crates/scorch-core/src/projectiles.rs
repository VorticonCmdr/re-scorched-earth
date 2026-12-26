//! projectiles.cpp -- shots in flight (2a4a).

use crate::platform::x87::X87;

/// How much one step of a flight changes, from `compute_step_rates`.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct StepRates {
    /// C: `g_step_gravity`
    pub gravity: f64,
    /// C: `g_step_wind`
    pub wind: f64,
    /// C: `g_step_time`
    pub time: f64,
}

/// `compute_step_rates` (2a4a:01c4): the faster the machine, the smaller the steps.
#[must_use]
pub fn compute_step_rates(
    fire_delay: i16,
    machine_speed: i32,
    shots: i16,
    gravity: f64,
    wind: i16,
    fast_mode: bool,
) -> StepRates {
    let x = X87::from;
    let speed = X87::from(fire_delay) * X87::from(machine_speed);
    let divisor = f64::from(speed / (X87::from(shots) * x(100.0)));
    let force = x(50.0) * x(gravity);
    if divisor > 0.0 && !fast_mode {
        StepRates {
            gravity: f64::from(force / x(divisor)),
            wind: f64::from(X87::from(wind) / (x(divisor) * x(40.0))),
            time: f64::from(x(1.0) / (x(50.0) * x(divisor))),
        }
    } else {
        StepRates { gravity: f64::from(force), wind: f64::from(X87::from(wind) / x(40.0)), time: 0.02 }
    }
}

/// Place and speed of a shot: the first fields of C's `Projectile`.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Motion {
    pub vx: f64,
    pub vy: f64,
    pub px: f64,
    pub py: f64,
}

impl Motion {
    /// The part of `update_projectiles` (2a4a:0b1f) before the shot looks what is in its way.
    /// `in_air`: not inside of dirt, where a tunneling shot goes straight on.
    pub fn advance(&mut self, rates: &StepRates, air_drag: f64, in_air: bool) {
        let x = X87::from;
        let speed = f64::from(x(self.vx) * x(self.vx) + x(self.vy) * x(self.vy));
        if speed > 1_000_000.0 {
            let factor = f64::from(x(speed).sqrt() / x(1000.0));
            self.vx = f64::from(x(self.vx) / x(factor));
            self.vy = f64::from(x(self.vy) / x(factor));
        }
        self.px = f64::from(x(self.px) + x(self.vx) * x(rates.time));
        self.py = f64::from(x(self.py) - x(self.vy) * x(rates.time));
        if in_air {
            if air_drag != 1.0 {
                self.vx = f64::from(x(self.vx) * x(air_drag));
                self.vy = f64::from(x(self.vy) * x(air_drag));
            }
            self.vy = f64::from(x(self.vy) - x(rates.gravity));
            self.vx = f64::from(x(self.vx) + x(rates.wind));
        }
    }
}
