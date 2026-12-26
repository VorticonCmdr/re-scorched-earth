//! projectiles.cpp -- shots in flight (2a4a).

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::projectiles as at;
use crate::platform::x87::X87;
use crate::player::PlayerId;
use crate::player::Target;
use crate::state::Game;
use crate::table::Table;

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

// --- not ported yet ---

/// A shot in the air.
#[derive(Clone, Copy, Debug, Default)]
pub struct Projectile {
    pub x: i16,
    pub y: i16,
    pub vx: f64,
    pub vy: f64,
    pub px: f64,
    pub py: f64,
    pub guidance: i16,
    pub weapon: i16,
    pub trace_color: i16,
    pub owner: PlayerId,
    pub has_trigger: bool,
    pub bounces: i16,
    pub bounce_factor: f64,
    /// 1 = a warhead whose damage is added up
    pub flags: i16,
    pub in_use: bool,
    pub target: Option<Target>,
    pub target_x: i16,
    pub target_y: i16,
    pub drawn: bool,
    /// 0 = cannot tunnel, -1 = outside, 1 = inside
    pub in_dirt: i16,
    /// runs before each step
    pub step: Option<fn(&mut Game) -> bool>,
    /// runs after each step
    pub split: Option<fn(&mut Game, i16) -> bool>,
    pub leaps: i16,
    pub leap_power: f64,
    pub leap_angle: f64,
    pub side_x: i16,
    pub side_y: i16,
    pub explode_on_pass: bool,
}

pub struct State {
    pub shot_has_trigger: bool,
    pub projectiles_active: i16,
    pub shot_bounced_off_shield: bool,
    pub projectile_slots: i16,
    pub shot_in_dirt: bool,
    pub step_hooks: Vec<PlayerId>,
    pub nofloat: bool,
    pub machine_speed: i32,
    pub draw_shot_fn: fn(&mut Game, i16, i16, bool),
    pub detonation_count: i16,
    pub shot_start_y: i16,
    pub shot_ended: bool,
    pub shot_bounce: i16,
    pub step_gravity: f64,
    pub step_wind: f64,
    pub step_time: f64,
    pub ground_y_left: i16,
    pub ground_y_right: i16,
    pub projectiles: Table<Projectile>,
    pub mirv_warheads_left: i16,
    pub mips_a: f64,
    pub mips_b: f64,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            shot_has_trigger: exe.get(&at::G_SHOT_HAS_TRIGGER) != 0,
            projectiles_active: exe.get(&at::G_PROJECTILES_ACTIVE),
            shot_bounced_off_shield: exe.get(&at::G_SHOT_BOUNCED_OFF_SHIELD) != 0,
            projectile_slots: exe.get(&at::G_PROJECTILE_SLOTS),
            shot_in_dirt: exe.get(&at::G_SHOT_IN_DIRT) != 0,
            step_hooks: Vec::new(),
            nofloat: exe.get(&at::G_NOFLOAT) != 0,
            machine_speed: exe.get(&at::G_MACHINE_SPEED),
            draw_shot_fn: draw_shot_small,
            detonation_count: 0,
            shot_start_y: 0,
            shot_ended: false,
            shot_bounce: 0,
            step_gravity: 0.0,
            step_wind: 0.0,
            step_time: 0.0,
            ground_y_left: 0,
            ground_y_right: 0,
            projectiles: Table::default(),
            mirv_warheads_left: 0,
            mips_a: 0.0,
            mips_b: 0.0,
        }
    }
}

/// `damage_shield`
pub fn damage_shield(g: &mut Game, p: PlayerId, damage: i16) {
    todo!()
}

/// `plot_shot`
pub fn plot_shot(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `erase_shot_center`
pub fn erase_shot_center(g: &mut Game, x: i16, y: i16, color: i16) {
    todo!()
}

/// `erase_shot_edge`
pub fn erase_shot_edge(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `alloc_projectiles` (2a4a:000d)
pub fn alloc_projectiles(g: &mut Game) {
    todo!()
}

/// `find_edge_ground` (2a4a:002d)
pub fn find_edge_ground(g: &mut Game) {
    todo!()
}

/// `measure_mips` (2a4a:00c3): pixel loops and floating point loops in 20 timer ticks each
pub fn measure_mips(g: &mut Game) -> i32 {
    todo!()
}

/// `fire_shot` (2a4a:02f2)
pub fn fire_shot(g: &mut Game, x: i16, y: i16, power: i16, angle: i16) {
    todo!()
}

/// `projectile_apex_y` (2a4a:06fc)
pub fn projectile_apex_y(g: &mut Game, y: i16, angle: i16, power: i16) -> i16 {
    todo!()
}

/// `spawn_projectile` (2a4a:0763)
pub fn spawn_projectile(
    g: &mut Game,
    owner: PlayerId,
    weapon: i16,
    trigger: bool,
    guidance: i16,
    flags: i16,
    x: i16,
    y: i16,
    vx: f64,
    vy: f64,
) -> i16 {
    todo!()
}

/// `remove_all_projectiles` (2a4a:0a90)
pub fn remove_all_projectiles(g: &mut Game) {
    todo!()
}

/// `update_projectiles` (2a4a:0b1f): one step of every shot
pub fn update_projectiles(g: &mut Game) {
    todo!()
}

/// `flight_check_pixel` (2a4a:1349): what the shot meets at this point. Returns 0 if the way ends here.
pub fn flight_check_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `draw_shot_small` (2a4a:1a3b)
pub fn draw_shot_small(g: &mut Game, x: i16, y: i16, erase: bool) {
    todo!()
}

/// `draw_shot_big` (2a4a:1b74)
pub fn draw_shot_big(g: &mut Game, x: i16, y: i16, erase: bool) {
    todo!()
}

/// `move_shot_to` (2a4a:1f5a)
pub fn move_shot_to(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `erase_shot` (2a4a:211c)
pub fn erase_shot(g: &mut Game) {
    todo!()
}

/// `detonate_shot` (2a4a:2228)
pub fn detonate_shot(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `shot_left_field` (2a4a:2337)
pub fn shot_left_field(g: &mut Game) {
    todo!()
}

/// `settle_after_shot` (2a4a:23f8)
pub fn settle_after_shot(g: &mut Game) {
    todo!()
}

/// `bounce_off_shield` (2a4a:2487): mirrors the speed at the normal of the shield. Returns 1 if the shot is already
/// on its way out.
pub fn bounce_off_shield(g: &mut Game, p: PlayerId, x: i16, y: i16) -> bool {
    todo!()
}

/// `teleport_shot` (2a4a:273e)
pub fn teleport_shot(g: &mut Game, p: PlayerId, i: i16) {
    todo!()
}

/// `free_projectile` (2a4a:2827)
pub fn free_projectile(g: &mut Game, i: i16) {
    todo!()
}

/// `deflect_projectile` (2a4a:28b4): a magnetic shield pushes the shots above it
pub fn deflect_projectile(g: &mut Game, i: i16, player: PlayerId) {
    todo!()
}

/// `refresh_all_magnets` (2a4a:2a0e)
pub fn refresh_all_magnets(g: &mut Game) {
    todo!()
}

/// `refresh_magnet` (2a4a:2a40)
pub fn refresh_magnet(g: &mut Game, p: PlayerId) {
    todo!()
}
