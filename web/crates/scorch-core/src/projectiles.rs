//! Shots in flight (`projectiles.cpp`, segment 2a4a).

use crate::choices::{FlySound, PlayMode, Walls};
use crate::dbgprintf::debug_printf;
use crate::dirtcolumns::{mark_dirt_columns, settle_dirt};
use crate::drawtank::{draw_all_tanks, hit_tank};
use crate::droptanks::drop_tanks;
use crate::environment::{draw_frame, set_wall_color};
use crate::exe::Exe;
use crate::exe::addresses::projectiles as at;
use crate::game::round_is_over;
use crate::guidance::{heat_find_target, homing_step, horz_guidance_step, lazy_boy_step};
use crate::initgfx::set_draw_color;
use crate::keyboard::kb_poll_scan;
use crate::laser::laser_fire;
use crate::mirvdmg::{mirv_apply_damage, mirv_hit};
use crate::platform::clock::Work;
use crate::platform::num::{signed, unsigned};
use crate::platform::printf::format;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, Target};
use crate::player::{next_living_player, player_get_mag_charge, player_set_mag_charge, player_use_magnet};
use crate::shotfall::horz_guidance_start;
use crate::sky::{black_sky_show, draw_sky_pixel};
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::table::Table;
use crate::timer::timer_ticks;
use crate::uidisc::offset_to_screen;
use crate::vgacolor::set_vga_color;
use crate::walkline::{Walk, tank_dies, walk_line};

pub const DEGREES: f64 = 0.017453293;
/// The colour that stands for the sky: a shot without a trace.
const SKY: i16 = 0x78;
/// The colour of a shot
const SHOT: i16 = 0xff;
/// Enemy shots fly through the outline of this shield.
const MAG_DEFLECTOR: i16 = 1;
// `Shield::flags`
const BOUNCES: i16 = 1;
const MAGNETIC: i16 = 6;
const TELEPORTS: i16 = 8;

/// How much one step of a flight changes (C: `g_step_gravity`, `g_step_wind`, `g_step_time`).
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct StepRates {
    pub gravity: f64,
    pub wind: f64,
    pub time: f64,
}

impl StepRates {
    /// The faster the machine, the finer the steps.
    #[must_use]
    pub fn fineness(fire_delay: i16, machine_speed: i32, shots: i16) -> f64 {
        f64::from(x87(fire_delay) * x87(machine_speed) / (x87(shots) * x87(100.0)))
    }

    #[must_use]
    pub fn new(fineness: f64, gravity: f64, wind: i16, fast_mode: bool) -> Self {
        let force = x87(50.0) * x87(gravity);
        if fineness > 0.0 && !fast_mode {
            Self {
                gravity: f64::from(force / x87(fineness)),
                wind: f64::from(x87(wind) / (x87(fineness) * x87(40.0))),
                time: f64::from(x87(1.0) / (x87(50.0) * x87(fineness))),
            }
        } else {
            Self { gravity: f64::from(force), wind: f64::from(x87(wind) / x87(40.0)), time: 0.02 }
        }
    }
}

/// Speed and exact place of a shot.
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Motion {
    pub vx: f64,
    pub vy: f64,
    pub px: f64,
    pub py: f64,
}

impl Motion {
    /// Not faster than 1000. Returns the square of the speed.
    pub fn limit_speed(&mut self) -> f64 {
        let square = f64::from(x87(self.vx) * x87(self.vx) + x87(self.vy) * x87(self.vy));
        if square <= 1_000_000.0 {
            return square;
        }
        let factor = f64::from(x87(square).sqrt() / x87(1000.0));
        self.vx = f64::from(x87(self.vx) / x87(factor));
        self.vy = f64::from(x87(self.vy) / x87(factor));
        1_000_000.0
    }

    /// One step. `in_air`: not inside of dirt, where a tunneling shot goes straight on.
    pub fn advance(&mut self, rates: &StepRates, air_drag: f64, in_air: bool) {
        self.px = f64::from(x87(self.px) + x87(self.vx) * x87(rates.time));
        self.py = f64::from(x87(self.py) - x87(self.vy) * x87(rates.time));
        if in_air {
            if air_drag != 1.0 {
                self.vx = f64::from(x87(self.vx) * x87(air_drag));
                self.vy = f64::from(x87(self.vy) * x87(air_drag));
            }
            self.vy = f64::from(x87(self.vy) - x87(rates.gravity));
            self.vx = f64::from(x87(self.vx) + x87(rates.wind));
        }
    }

    /// The place in whole pixels
    #[must_use]
    pub fn pixel(&self) -> (i16, i16) {
        (x87(self.px).trunc_to_i16(), x87(self.py).trunc_to_i16())
    }
}

/// Digging through dirt (`TUNNELLING`).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Digging {
    /// This shot explodes in dirt.
    #[default]
    Never,
    Outside,
    Inside,
}

/// Where a shot has changed its direction in this step.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Bounce {
    Wall,
    CeilingOrFloor,
    Shield,
}

/// A shot in the air.
#[derive(Clone, Copy, Debug, Default)]
pub struct Projectile {
    pub x: i16,
    pub y: i16,
    pub motion: Motion,
    /// the item that waits for its moment, 0 for none
    pub guidance: i16,
    pub weapon: i16,
    pub trace_color: i16,
    pub owner: PlayerId,
    /// explodes when it touches dirt
    pub has_trigger: bool,
    pub bounces: i16,
    pub bounce_factor: f64,
    /// one of several warheads whose damage is added up (C: `flags` & 1)
    pub pooled: bool,
    pub in_use: bool,
    pub target: Option<Target>,
    pub target_x: i16,
    pub target_y: i16,
    /// visible, for `draw_shot_small`
    pub drawn: bool,
    pub in_dirt: Digging,
    /// runs before each step; `false` ends the step
    pub step: Option<fn(&mut Game) -> bool>,
    /// runs after each step: is it time to split?
    pub split: Option<fn(&mut Game, i16) -> bool>,
    /// for LeapFrog
    pub leaps: i16,
    pub leap_power: f64,
    pub leap_angle: f64,
    /// Guidance: the side from which the shot comes, -1, 0 or 1. The Roller has its direction in `side_x`.
    pub side_x: i16,
    pub side_y: i16,
    /// explode behind the target instead of flying on without guidance (C: 1, not 2)
    pub explode_on_pass: bool,
}

/// What `spawn_projectile` needs.
#[derive(Clone, Copy, Debug)]
pub struct Launch {
    pub owner: PlayerId,
    pub weapon: i16,
    pub trigger: bool,
    pub guidance: i16,
    pub pooled: bool,
    pub x: i16,
    pub y: i16,
    pub vx: f64,
    pub vy: f64,
}

/// Weapons that a flight has to tell apart. C compares `fire` in `g_weapons` with the addresses of functions; here the
/// place in that table decides.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    /// Riot Charge, Riot Blast and Plasma Blast work at the tank, without a shot.
    AtOnce,
    Laser,
    LeapFrog,
    /// MIRV and Death's Head
    Warheads,
    /// Tracers, Rollers and Dirt Charge never dig.
    Surface,
    Other,
}

impl Kind {
    #[must_use]
    pub const fn of(weapon: i16) -> Self {
        match weapon {
            4 => Self::LeapFrog,
            6 | 7 => Self::Warheads,
            10..=14 | 29 => Self::Surface,
            15 | 16 | 31 => Self::AtOnce,
            32 => Self::Laser,
            _ => Self::Other,
        }
    }
}

pub struct State {
    pub shot_has_trigger: bool,
    pub projectiles_active: i16,
    pub shot_bounced_off_shield: bool,
    pub projectile_slots: i16,
    pub shot_in_dirt: bool,
    /// Players whose magnetic shield pushes shots, the newest first. In C a list with a function, always
    /// `deflect_projectile`.
    pub step_hooks: Vec<PlayerId>,
    pub nofloat: bool,
    pub machine_speed: i32,
    pub draw_shot_fn: fn(&mut Game, i16, i16, bool),
    pub detonation_count: i16,
    pub shot_start_y: i16,
    pub shot_ended: bool,
    pub shot_bounce: Option<Bounce>,
    /// C: `g_step_gravity`, `g_step_wind`, `g_step_time`
    pub step: StepRates,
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
            draw_shot_fn: draw_shot_big,
            detonation_count: 0,
            shot_start_y: 0,
            shot_ended: false,
            shot_bounce: None,
            step: StepRates::default(),
            ground_y_left: 0,
            ground_y_right: 0,
            projectiles: Table::default(),
            mirv_warheads_left: 0,
            mips_a: 0.0,
            mips_b: 0.0,
        }
    }
}

impl Game {
    /// The shot that is being calculated (C: `g_projectiles[g_projectile_index]`)
    #[must_use]
    pub fn shot(&self) -> &Projectile {
        &self.projectiles.projectiles[self.game.projectile_index]
    }

    pub fn shot_mut(&mut self) -> &mut Projectile {
        &mut self.projectiles.projectiles[self.game.projectile_index]
    }

    /// Where it is drawn. (0, 0) stands for nowhere.
    fn shot_drawn(&self) -> (i16, i16) {
        let i = self.game.projectile_index;
        (self.game.shot_drawn_x[i], self.game.shot_drawn_y[i])
    }

    /// The sky for its colour 78h, else a plain pixel
    pub fn put_sky_or(&mut self, x: i16, y: i16, color: i16) {
        if color == SKY {
            draw_sky_pixel(self, x, y);
        } else {
            self.put_pixel(x, y, color);
        }
    }

    /// Between the left and right edge of the field, at any height
    #[must_use]
    pub fn in_columns(&self, x: i16) -> bool {
        (self.gfxvars.field_left..=self.gfxvars.field_right).contains(&x)
    }

    #[must_use]
    pub fn in_rows(&self, y: i16) -> bool {
        (self.gfxvars.field_top..=self.gfxvars.field_bottom).contains(&y)
    }
}

/// `plot_shot`: only over sky
fn plot_shot(g: &mut Game, x: i16, y: i16) {
    if g.in_columns(x) && g.in_rows(y) && g.get_pixel(x, y) >= SKY {
        g.put_pixel(x, y, SHOT);
    }
}

/// `erase_shot_center`, and with the colour of the sky `erase_shot_edge`
fn erase_shot_pixel(g: &mut Game, x: i16, y: i16, color: i16) {
    if g.in_columns(x) && g.in_rows(y) && g.get_pixel(x, y) == SHOT {
        g.put_sky_or(x, y, color);
    }
}

/// `alloc_projectiles` (2a4a:000d)
pub fn alloc_projectiles(g: &mut Game) {
    g.projectiles.projectiles = Table::new(100);
}

/// `find_edge_ground` (2a4a:002d): the height of the ground at both edges of the field
pub fn find_edge_ground(g: &mut Game) {
    g.projectiles.ground_y_left = edge_ground(g, g.gfxvars.field_left);
    g.projectiles.ground_y_right = edge_ground(g, g.gfxvars.field_right);
}

fn edge_ground(g: &mut Game, x: i16) -> i16 {
    let (top, bottom) = (g.gfxvars.field_top, g.gfxvars.field_bottom);
    (top + 1..=bottom).rev().find(|y| !Game::is_dirt(g.get_pixel(x, *y))).unwrap_or(top)
}

/// How often something can be done in 20 ticks of the timer. It ends early when the 16-bit counter becomes negative.
fn count_for_20_ticks(g: &mut Game, mut work: impl FnMut(&mut Game)) -> i32 {
    let start = signed(timer_ticks(g));
    let mut count = 0;
    while signed(timer_ticks(g)) >= start && signed(timer_ticks(g)).wrapping_sub(start) < 20 {
        work(g);
        count += 1;
    }
    count
}

/// `measure_mips` (2a4a:00c3): pixel loops and floating point loops in 20 timer ticks each
pub fn measure_mips(g: &mut Game) -> i32 {
    let loops = count_for_20_ticks(g, |g| {
        for _ in 0..15 {
            let c = g.get_pixel(0, 0);
            g.put_pixel(0, 0, c);
        }
    });
    let floats = if g.projectiles.nofloat {
        loops
    } else {
        count_for_20_ticks(g, |g| {
            g.spend(Work::FloatBatch);
            let (mut a, mut b) = (0.5, 6.4);
            for _ in 0..50 {
                a = f64::from(x87(a) + x87(0.02563));
                b = f64::from(x87(b) * x87(1.5));
            }
            (g.projectiles.mips_a, g.projectiles.mips_b) = (a, b);
        })
    };
    debug_printf(g, &format(g.exe.text(&at::LIT_00), &[floats.into(), loops.into()]));
    floats + loops
}

/// `compute_step_rates` (2a4a:01c4)
pub fn compute_step_rates(g: &mut Game) {
    let shots = g.projectiles.projectiles_active;
    if shots == 0 {
        return;
    }
    debug_printf(g, g.exe.text(&at::LIT_01));
    if g.projectiles.machine_speed == 0 {
        g.projectiles.machine_speed = measure_mips(g);
    }
    let delay = g.game.cfg_fire_delay;
    let fineness = StepRates::fineness(delay, g.projectiles.machine_speed, shots);
    debug_printf(g, &format(g.exe.text(&at::LIT_02), &[fineness.into(), delay.into(), shots.into()]));
    g.projectiles.step = StepRates::new(fineness, g.game.cfg_gravity, g.game.wind, g.game.fast_mode);
    debug_printf(g, g.exe.text(&at::LIT_03));
}

/// `fire_shot` (2a4a:02f2)
pub fn fire_shot(g: &mut Game, x: i16, y: i16, power: i16, angle: i16) {
    let radians = f64::from(x87(angle) * x87(DEGREES));
    let weapon = g.game.current_weapon;
    let kind = Kind::of(weapon);
    match kind {
        Kind::AtOnce => {
            fire(g, x, y);
            return settle_after_shot(g);
        }
        Kind::Laser => {
            laser_fire(g, x, y, power, radians);
            return settle_after_shot(g);
        }
        Kind::LeapFrog | Kind::Warheads | Kind::Surface | Kind::Other => {}
    }
    g.projectiles.shot_start_y = y;
    if g.game.cfg_edges_extend > 0 {
        find_edge_ground(g);
    }
    if g.gfxvars.cfg_sound {
        for i in (0..100).step_by(15) {
            g.machine.sound(i * 100 + 1000);
            g.delay(5);
        }
        speaker_off(g);
    }
    set_vga_color(g, SHOT, 63, 63, 63);
    g.projectiles.shot_bounced_off_shield = false;
    g.game.shot_deflected = false;
    g.projectiles.shot_ended = false;
    g.projectiles.shot_bounce = None;
    let owner = g.game.current_player;
    let part = |v: X87| (v * x87(power)).trunc_to_i16();
    let (vx, vy) = offset_to_screen(g, 0, 0, part(X87::cos(radians)), part(X87::sin(radians)));
    let launch = Launch {
        owner,
        weapon,
        trigger: g.projectiles.shot_has_trigger,
        guidance: g.game.guidance_in_use,
        pooled: false,
        x,
        y,
        vx: vx.into(),
        vy: vy.into(),
    };
    if let Some(shot) = spawn_projectile(g, launch) {
        let s = &mut g.projectiles.projectiles[shot];
        if kind == Kind::LeapFrog {
            s.leaps = 2;
            s.leap_power = power.into();
            s.leap_angle = radians;
        }
        s.split = g.items.weapons[weapon].split;
        if g[owner].tank_type == 6 && weapon < 2 {
            triple_turret(g, shot, launch, power, radians);
        }
    }
    if g.game.cfg_play_mode == PlayMode::Sequential {
        while g.projectiles.projectiles_active > 0 {
            update_projectiles(g);
        }
    }
}

/// Two more shots beside the first
fn triple_turret(g: &mut Game, first: i16, launch: Launch, power: i16, radians: f64) {
    let pooled = g.game.cfg_play_mode == PlayMode::Sequential;
    if pooled {
        g.projectiles.mirv_warheads_left = 1;
        g.projectiles.projectiles[first].pooled = true;
    }
    g.projectiles.shot_has_trigger = true;
    let (angle, facing) = (g[launch.owner].angle, g[launch.owner].facing);
    for (scale, side) in [(1.02, -1), (0.98, 1)] {
        let dx = if angle < 15 { 0 } else { side * facing };
        let dy = if angle > 75 { 0 } else { side };
        let speed = x87(power) * x87(scale);
        let vx = f64::from(speed * X87::cos(radians));
        let vy = f64::from(speed * X87::sin(radians));
        let shot = Launch { trigger: true, pooled, x: launch.x + dx, y: launch.y + dy, vx, vy, ..launch };
        if spawn_projectile(g, shot).is_some() && pooled {
            g.projectiles.mirv_warheads_left += 1;
        }
    }
}

/// `(*g_weapons[g_current_weapon].fire)(x, y)`
fn fire(g: &mut Game, x: i16, y: i16) {
    if let Some(fire) = g.items.weapons[g.game.current_weapon].fire {
        fire(g, x, y);
    }
}

/// `projectile_apex_y` (2a4a:06fc)
pub fn projectile_apex_y(g: &mut Game, y: i16, angle: i16, power: i16) -> i16 {
    let vy = f64::from(X87::sin(f64::from(x87(angle) * x87(DEGREES))) * x87(power));
    let height = x87(vy) * x87(vy) / (x87(5000.0) * x87(g.game.cfg_gravity));
    // with little gravity the height does not fit into an int
    y.wrapping_sub(height.trunc_to_i16())
}

/// `spawn_projectile` (2a4a:0763): `None` if there are 100 shots already
pub fn spawn_projectile(g: &mut Game, launch: Launch) -> Option<i16> {
    let p = &mut g.projectiles;
    if p.projectiles_active == 100 {
        return None;
    }
    let i = if p.projectiles_active == p.projectile_slots {
        p.projectile_slots += 1;
        p.projectile_slots - 1
    } else {
        (0..p.projectile_slots).find(|i| !p.projectiles[*i].in_use)?
    };
    p.projectiles_active += 1;
    let Launch { owner, weapon, trigger, guidance, pooled, x, y, vx, vy } = launch;
    g[owner].shots_in_flight += 1;
    g.game.shot_drawn_x[i] = 0;
    g.game.shot_drawn_y[i] = 0;
    let trace = g.game.cfg_trace || weapon == g.game.item_smoke_tracer;
    if trace {
        g.game.traces_on_screen = true;
    }
    // Warheads and the later hops of LeapFrog come here with 0, so they count as guided and never dig (bug 21).
    let guided = guidance != g.game.item_no_guidance;
    let player = &g[owner];
    let shot = Projectile {
        x,
        y,
        motion: Motion { vx, vy, px: x.into(), py: y.into() },
        guidance: if guided { guidance } else { 0 },
        weapon,
        trace_color: if trace { player.index + 110 } else { SKY },
        owner,
        has_trigger: trigger || guided,
        bounces: 0,
        bounce_factor: 0.8,
        pooled,
        in_use: true,
        target: player.target,
        target_x: player.target_x,
        target_y: player.target_y,
        drawn: false,
        in_dirt: if Kind::of(weapon) == Kind::Surface { Digging::Never } else { Digging::Outside },
        step: if guidance == g.game.item_lazy_boy { Some(lazy_boy_step) } else { None },
        split: None,
        // the rest keeps what the last shot in this place has left
        ..g.projectiles.projectiles[i]
    };
    g.projectiles.projectiles[i] = shot;
    compute_step_rates(g);
    Some(i)
}

/// Makes shot `i` the current one.
fn select_projectile(g: &mut Game, i: i16) {
    let s = g.projectiles.projectiles[i];
    g.game.projectile_index = i;
    g.game.current_weapon = s.weapon;
    g.game.shot_trace_color = s.trace_color;
    g.projectiles.shot_has_trigger = s.has_trigger;
    g.game.current_player = s.owner;
}

/// `remove_all_projectiles` (2a4a:0a90)
pub fn remove_all_projectiles(g: &mut Game) {
    for i in 0..g.projectiles.projectile_slots {
        if g.projectiles.projectiles[i].in_use {
            select_projectile(g, i);
            erase_shot(g);
            free_projectile(g, i);
        }
    }
}

/// `update_projectiles` (2a4a:0b1f): one step of every shot
pub fn update_projectiles(g: &mut Game) {
    g.spend(Work::FlightStep);
    if g.projectiles.projectiles_active == 0 {
        return;
    }
    g.game.hit_player = None;
    g.game.hit_was_shield = false;
    g.projectiles.shot_ended = false;
    kb_poll_scan(g);
    // a shot that splits adds new ones at the end, and they move in the same round
    let mut i = 0;
    while i < g.projectiles.projectile_slots {
        if g.projectiles.projectiles[i].in_use {
            update_projectile(g, i);
        }
        i += 1;
    }
    if g.projectiles.projectiles_active == 0 {
        if g.game.cfg_fly_sound != FlySound::None {
            speaker_off(g);
        }
        if g.game.cfg_elastic == Walls::Erratic {
            g.game.wall_type = Walls::from_int(g.random.random_below(6));
        }
        set_wall_color(g);
        g.game.walls_wrap = g.game.wall_type == Walls::Wrap;
        set_draw_color(g, g.gfxvars.color_black);
        let c = &g.gfxvars;
        let (x1, y1, x2, y2) = (c.field_left - 2, c.field_top - 2, c.field_right + 2, c.field_bottom + 2);
        draw_frame(g, x1, y1, x2, y2);
    }
}

/// The body of the loop in `update_projectiles`
fn update_projectile(g: &mut Game, i: i16) {
    select_projectile(g, i);
    if let Some(step) = g.projectiles.projectiles[i].step
        && !(step(g) && g.projectiles.projectiles[i].in_use)
    {
        return;
    }
    let square = g.projectiles.projectiles[i].motion.limit_speed();
    if g.game.cfg_fly_sound == FlySound::Velocity {
        let pitch = x87(square).sqrt() * x87(1.5) + x87(1000.0);
        g.machine.sound(unsigned(pitch.trunc_to_i16()));
    }
    let s = &mut g.projectiles.projectiles[i];
    (g.game.shot_vx, g.game.shot_vy) = (s.motion.vx, s.motion.vy);
    s.motion.advance(&g.projectiles.step, g.game.air_drag, s.in_dirt != Digging::Inside);
    let (x1, y1, (x2, y2)) = (s.x, s.y, s.motion.pixel());
    g.projectiles.shot_bounce = None;
    g.projectiles.shot_in_dirt = false;
    walk_line(x1, y1, x2, y2, |x, y| if flight_check_pixel(g, x, y) { Walk::On } else { Walk::Stop });

    let s = &mut g.projectiles.projectiles[i];
    if g.projectiles.shot_in_dirt {
        (s.motion.vx, s.motion.vy) = (g.game.shot_vx, g.game.shot_vy);
        s.in_dirt = Digging::Inside;
    } else if s.in_dirt == Digging::Inside && (f64::from(s.x) != s.motion.px || f64::from(s.y) != s.motion.py) {
        s.in_dirt = Digging::Outside;
    }
    if g.projectiles.shot_ended {
        free_projectile(g, i);
        g.projectiles.shot_ended = false;
        return;
    }
    if let Some(bounce) = g.projectiles.shot_bounce {
        bounce_projectile(g, i, bounce);
        g.projectiles.shot_bounce = None;
    } else {
        let (x, y) = g.projectiles.projectiles[i].motion.pixel();
        move_shot_to(g, x, y);
    }
    let s = &mut g.projectiles.projectiles[i];
    (s.x, s.y) = s.motion.pixel();
    let mut n = 0;
    while let Some(&p) = g.projectiles.step_hooks.get(n) {
        deflect_projectile(g, i, p);
        n += 1;
    }
    let s = g.projectiles.projectiles[i];
    if s.split.is_some_and(|split| split(g, i))
        && let Some(at_split) = g.items.weapons[s.weapon].at_split
    {
        at_split(g, i);
    }
}

/// The part of `update_projectiles` for a shot that has met a wall or a shield
fn bounce_projectile(g: &mut Game, i: i16, bounce: Bounce) {
    if g.game.wall_type != Walls::Wrap {
        let s = &mut g.projectiles.projectiles[i];
        s.bounces += 1;
        let mut factor = if g.projectiles.shot_bounced_off_shield {
            (s.motion.vx, s.motion.vy) = (g.game.shot_vx, g.game.shot_vy);
            g.projectiles.shot_bounced_off_shield = false;
            1.0
        } else {
            match g.game.wall_type {
                Walls::Rubber => -1.0,
                Walls::Padded => -0.5,
                Walls::None | Walls::Wrap | Walls::Spring | Walls::Concrete | Walls::Random | Walls::Erratic => -2.0,
            }
        };
        if s.bounces > 6 {
            factor = f64::from(x87(factor) * x87(s.bounce_factor));
            s.bounce_factor = f64::from(x87(s.bounce_factor) * x87(0.8));
        }
        match bounce {
            Bounce::Wall => s.motion.vx = f64::from(x87(s.motion.vx) * x87(factor)),
            Bounce::CeilingOrFloor => s.motion.vy = f64::from(x87(s.motion.vy) * x87(factor)),
            Bounce::Shield => {}
        }
        beep(g, 1000, 20);
    }
    let m = &mut g.projectiles.projectiles[i].motion;
    (m.px, m.py) = (g.game.shot_drawn_x[i].into(), g.game.shot_drawn_y[i].into());
}

/// The shot explodes here. Always `false`: its way ends.
fn explode_shot(g: &mut Game, x: i16, y: i16) -> bool {
    erase_shot(g);
    detonate_shot(g, x, y);
    g.projectiles.shot_ended = true;
    false
}

/// Always `false`: the way ends at the edge.
fn bounce_at(g: &mut Game, x: i16, y: i16, bounce: Bounce) -> bool {
    move_shot_to(g, x, y);
    g.projectiles.shot_bounce = Some(bounce);
    false
}

/// `flight_check_pixel` (2a4a:1349): what the shot meets at this point. Returns `false` if the way ends here.
pub fn flight_check_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    g.spend(Work::FlightPixel);
    let c = &g.gfxvars;
    let (left, right, top, bottom) = (c.field_left, c.field_right, c.field_top, c.field_bottom);
    let walls = g.game.wall_type;
    if !g.in_columns(x) {
        match walls {
            Walls::None => {
                // the file can hold any number
                let more = g.game.cfg_edges_extend;
                if left.wrapping_sub(more) > x || right.wrapping_add(more) < x {
                    erase_shot(g);
                    shot_left_field(g);
                    g.projectiles.shot_ended = true;
                    return false;
                }
            }
            Walls::Concrete => return explode_shot(g, x, y),
            Walls::Wrap => return bounce_at(g, if x < left { right } else { left }, y, Bounce::Wall),
            Walls::Padded | Walls::Rubber | Walls::Spring | Walls::Random | Walls::Erratic => {
                return bounce_at(g, x.clamp(left, right), y, Bounce::Wall);
            }
        }
    }
    if y < top {
        match walls {
            Walls::None | Walls::Wrap => {
                if g.game.is_cavern {
                    // and it flies on: the next pixel explodes again (bug 22)
                    explode_shot(g, x, y);
                }
            }
            Walls::Concrete => return explode_shot(g, x, y),
            Walls::Padded | Walls::Rubber | Walls::Spring | Walls::Random | Walls::Erratic => {
                return bounce_at(g, x, top, Bounce::CeilingOrFloor);
            }
        }
    }
    if y >= bottom {
        let bounces = matches!(walls, Walls::Rubber | Walls::Spring);
        let slow = -50.0 < g.game.shot_vy && g.game.shot_vy < 50.0;
        if !bounces || (y == bottom && slow) {
            return explode_shot(g, x, y);
        }
        if y > bottom {
            return bounce_at(g, x, bottom, Bounce::CeilingOrFloor);
        }
    }
    if y >= top && g.in_columns(x) {
        let c = g.get_pixel(x, y);
        if c < 0x69
            && let Some(goes_on) = shot_meets(g, x, y, c)
        {
            return goes_on;
        }
    } else if (x < left && y > g.projectiles.ground_y_left) || (x > right && y > g.projectiles.ground_y_right) {
        return explode_shot(g, x, y);
    }
    if g.game.cfg_fly_sound == FlySound::Position {
        // a shot can fly so high that the pitch wraps
        let pitch = unsigned(g.projectiles.shot_start_y.wrapping_sub(y).wrapping_mul(8)).wrapping_add(1000);
        g.machine.sound(pitch.max(50));
    }
    start_guidance(g, x, y)
}

/// The part of `flight_check_pixel` for a pixel of a tank, a shield or dirt. `None`: it is the shield of the shooter.
fn shot_meets(g: &mut Game, x: i16, y: i16, color: i16) -> Option<bool> {
    let me = Some(g.game.current_player);
    if color < 0x50 {
        let p = PlayerId::new(color / 8);
        g.game.hit_player = Some(p);
        if color % 8 == 5 {
            g.game.hit_was_shield = true;
            if Some(p) != me {
                let flags = g.shield.shield_types[g[p].shield].flags;
                if g[p].shield == MAG_DEFLECTOR {
                    forget_hit(g);
                    return Some(true);
                }
                if flags & BOUNCES != 0 {
                    forget_hit(g);
                    move_shot_to(g, x, y);
                    return Some(bounce_off_shield(g, p, x, y));
                }
                if flags & TELEPORTS != 0 {
                    teleport_shot(g, p);
                    return Some(false);
                }
            }
        }
    }
    if g.game.hit_player == me && g.game.hit_was_shield {
        forget_hit(g);
        return None;
    }
    if !g.game.cfg_tunnelling
        || g.game.hit_player.is_some()
        || g.shot().in_dirt == Digging::Never
        || g.projectiles.shot_has_trigger
    {
        return Some(explode_shot(g, x, y));
    }
    g.projectiles.shot_in_dirt = true;
    let v = &mut g.game;
    v.shot_vx = f64::from(x87(v.shot_vx) * x87(0.75));
    v.shot_vy = f64::from(x87(v.shot_vy) * x87(0.75));
    if x87(v.shot_vy) * x87(v.shot_vy) + x87(v.shot_vx) * x87(v.shot_vx) < x87(2000.0) {
        return Some(explode_shot(g, x, y));
    }
    draw_sky_pixel(g, x, y);
    mark_dirt_columns(g, x, x);
    Some(true)
}

fn forget_hit(g: &mut Game) {
    g.game.hit_player = None;
    g.game.hit_was_shield = false;
}

/// The part of `flight_check_pixel` in which a guidance item notices that its moment has come. Then the way ends here.
fn start_guidance(g: &mut Game, x: i16, y: i16) -> bool {
    type Start = (fn(&mut Game) -> bool, i16, i16);
    let s = *g.shot();
    let side = |target: i16, at: i16| if target > at { -1 } else { 1 };
    let start: Option<Start> = if s.guidance == 0 {
        if s.step.is_some() && (s.target_x, s.target_y) == (x, y) {
            return explode_shot(g, x, y);
        }
        None
    } else if s.guidance == g.game.item_horz_guidance {
        let direction = if s.target_y == y { horz_guidance_start(g, g.game.projectile_index, x, y) } else { 0 };
        (direction != 0).then_some((horz_guidance_step, direction, 0))
    } else if s.guidance == g.game.item_vert_guidance {
        if s.target_x == x { Some((homing_step, 0, side(s.target_y, y))) } else { None }
    } else if s.guidance == g.game.item_heat_guidance && heat_find_target(g, x, y) {
        let s = g.shot();
        Some((homing_step, side(s.target_x, x), side(s.target_y, y)))
    } else {
        None
    };
    let Some((step, side_x, side_y)) = start else { return true };
    let explode_on_pass = s.guidance != g.game.item_heat_guidance;
    let s = g.shot_mut();
    *s = Projectile { guidance: 0, step: Some(step), side_x, side_y, explode_on_pass, ..*s };
    move_shot_to(g, x, y);
    false
}

/// `draw_shot_small` (2a4a:1a3b)
pub fn draw_shot_small(g: &mut Game, x: i16, y: i16, erase: bool) {
    let visible = !erase && y >= g.gfxvars.field_top && g.in_columns(x) && !g.game.invisible_shots;
    if visible {
        g.put_pixel(x, y, SHOT);
    }
    if g.shot().drawn {
        let (x, y) = g.shot_drawn();
        g.put_sky_or(x, y, g.game.shot_trace_color);
    }
    if !erase {
        g.shot_mut().drawn = visible;
    }
}

/// `draw_shot_big` (2a4a:1b74)
pub fn draw_shot_big(g: &mut Game, x: i16, y: i16, erase: bool) {
    if !erase && g.game.invisible_shots {
        return;
    }
    // shots fly so far away that a neighbour can wrap
    const CROSS: [(i16, i16); 5] = [(0, 0), (-1, 0), (1, 0), (0, -1), (0, 1)];
    let (old_x, old_y) = g.shot_drawn();
    for (dx, dy) in CROSS {
        let color = if (dx, dy) == (0, 0) { g.game.shot_trace_color } else { SKY };
        erase_shot_pixel(g, old_x.wrapping_add(dx), old_y.wrapping_add(dy), color);
    }
    if !erase {
        for (dx, dy) in CROSS {
            plot_shot(g, x.wrapping_add(dx), y.wrapping_add(dy));
        }
    }
}

/// `move_shot_to` (2a4a:1f5a): draws the shot at another place, and marks for it on the border of the field
pub fn move_shot_to(g: &mut Game, x: i16, y: i16) {
    let c = &g.gfxvars;
    let (top, right, white, black) = (c.field_top, c.screen_right - 1, c.color_white, c.color_black);
    let (first_column, last_column) = (c.field_left - 1, c.field_right + 1);
    let drawn = g.shot_drawn();
    let mark = |(x, y): (i16, i16)| (x.clamp(first_column, last_column), y.max(top - 1));
    let ((old_x, old_y), (new_x, new_y)) = (mark(drawn), mark((x, y)));
    if !g.game.invisible_shots {
        let first = drawn == (0, 0);
        if first || old_y != new_y {
            g.put_pixel(1, new_y, white);
            g.put_pixel(right, new_y, white);
            if !first {
                g.put_pixel(1, old_y, black);
                g.put_pixel(right, old_y, black);
            }
        }
        if first || old_x != new_x {
            g.put_pixel(new_x, top - 2, white);
            if !first {
                g.put_pixel(old_x, top - 2, black);
            }
        }
    }
    if drawn != (x, y) {
        (g.projectiles.draw_shot_fn)(g, x, y, false);
        let i = g.game.projectile_index;
        g.game.shot_drawn_x[i] = x;
        g.game.shot_drawn_y[i] = y;
    }
}

/// `erase_shot` (2a4a:211c)
pub fn erase_shot(g: &mut Game) {
    let (x, y) = g.shot_drawn();
    if g.game.invisible_shots || x == 0 {
        return;
    }
    let c = &g.gfxvars;
    let (top, right, black) = (c.field_top, c.screen_right - 1, c.color_black);
    let column = x.clamp(c.field_left - 1, c.field_right + 1);
    g.put_pixel(1, y.max(top - 1), black);
    g.put_pixel(right, y.max(top - 1), black);
    g.put_pixel(column, top - 2, black);
    (g.projectiles.draw_shot_fn)(g, x, y, true);
}

/// `detonate_shot` (2a4a:2228)
pub fn detonate_shot(g: &mut Game, x: i16, y: i16) {
    // only counted, never read, so nothing stops it at 32767
    g.projectiles.detonation_count = g.projectiles.detonation_count.wrapping_add(1);
    black_sky_show(g, true);
    erase_shot(g);
    (g.game.impact_x, g.game.impact_y) = g.shot_drawn();
    if g.shot().pooled {
        g.projectiles.mirv_warheads_left -= 1;
        mirv_hit(g, x, y);
        if g.projectiles.mirv_warheads_left <= 0 {
            mirv_apply_damage(g);
        }
    } else {
        fire(g, x, y);
    }
    if g.projectiles.mirv_warheads_left <= 0 {
        settle_after_shot(g);
    }
    if g.projectiles.projectiles_active > 1 || !round_is_over(g) {
        black_sky_show(g, false);
    }
    computer_aims_again(g);
}

/// `shot_left_field` (2a4a:2337)
fn shot_left_field(g: &mut Game) {
    (g.game.impact_x, g.game.impact_y) = g.shot_drawn();
    if g.shot().pooled {
        g.projectiles.mirv_warheads_left -= 1;
        if g.projectiles.mirv_warheads_left <= 0 {
            mirv_apply_damage(g);
        }
    }
    if g.projectiles.mirv_warheads_left <= 0 {
        settle_after_shot(g);
    }
    computer_aims_again(g);
}

/// The end of `detonate_shot` and `shot_left_field`: in simultaneous mode a computer player learns from the shot at once.
fn computer_aims_again(g: &mut Game) {
    let p = g.game.current_player;
    if g.game.cfg_play_mode == PlayMode::Simultaneous && g[p].computer_type > 0 && g[p].alive {
        let method = g.computer.ai_types[g[p].computer_type - 1];
        if let Some(after_shot) = method.after_shot {
            after_shot(g, p);
        }
        (method.aim)(g, p);
    }
}

/// `settle_after_shot` (2a4a:23f8): dirt and tanks fall, and tanks die, until nothing happens any more
pub fn settle_after_shot(g: &mut Game) {
    draw_all_tanks(g);
    loop {
        settle_everything(g);
        let mut again = false;
        let mut cursor = 0;
        while let Some(p) = next_living_player(g, &mut cursor) {
            if g[p].health <= 0 {
                tank_dies(g, p);
                g.game.living_players -= 1;
                again = true;
                draw_all_tanks(g);
                settle_everything(g);
            }
        }
        if !again {
            return;
        }
    }
}

fn settle_everything(g: &mut Game) {
    settle_dirt(g);
    drop_tanks(g);
    settle_dirt(g);
}

/// `bounce_off_shield` (2a4a:2487): mirrors the speed at the normal of the shield. Returns `true` if the shot is already
/// on its way out.
pub fn bounce_off_shield(g: &mut Game, p: PlayerId, x: i16, y: i16) -> bool {
    let sign = |v: f64| if v < 0.0 { -1 } else { i16::from(v > 0.0) };
    g.projectiles.shot_bounce = Some(Bounce::Shield);
    let (dx, dy) = (f64::from(x - g[p].x), f64::from(g[p].y - y));
    draw_sky_pixel(g, x, y);
    let (vx, vy) = (g.game.shot_vx, g.game.shot_vy);
    if (sign(dx), sign(dy)) == (sign(vx), sign(vy)) {
        return true;
    }
    g.projectiles.shot_bounced_off_shield = true;
    let normal = f64::from(X87::atan2(dy, dx));
    let angle = f64::from(X87::atan2(vy, vx));
    let turn = f64::from((x87(angle) - x87(normal)) * x87(2.0));
    let c = f64::from(X87::cos(turn));
    let s = f64::from(X87::sin(turn));
    let (vx, vy) = (-vx, -vy);
    let new_vx = f64::from(x87(c) * x87(vx) + x87(s) * x87(vy));
    let new_vy = f64::from(x87(c) * x87(vy) - x87(s) * x87(vx));
    let square = f64::from(x87(new_vx) * x87(new_vx) + x87(new_vy) * x87(new_vy));
    let damage = f64::from(x87(square).sqrt() / x87(100.0));
    hit_tank(g, p, x87(damage).trunc_to_i16(), false);
    g.game.shot_vx = f64::from(x87(new_vx) * x87(0.7));
    g.game.shot_vy = f64::from(x87(new_vy) * x87(0.7));
    false
}

/// `teleport_shot` (2a4a:273e): for a kind of shield that no item has
pub fn teleport_shot(g: &mut Game, p: PlayerId) {
    let c = &g.gfxvars;
    let x = g.random.random_below(c.field_right - c.field_left + 1) + c.field_left;
    let y = g.random.random_below(c.field_bottom - c.field_top + 1) + c.field_top;
    let (vx, vy) = (g.game.shot_vx, g.game.shot_vy);
    let mut speed = f64::from(x87(vx) * x87(vx) + x87(vy) * x87(vy));
    if speed > 0.001 {
        speed = f64::from(x87(speed).sqrt());
    }
    let (dx, dy) = g.random.random_direction();
    g.game.shot_vx = f64::from(x87(dx) * x87(speed));
    g.game.shot_vy = f64::from(x87(dy) * x87(speed));
    hit_tank(g, p, 10, false);
    move_shot_to(g, x, y);
    g.projectiles.shot_bounce = Some(Bounce::Shield);
}

/// `free_projectile` (2a4a:2827)
pub fn free_projectile(g: &mut Game, i: i16) {
    let owner = g.projectiles.projectiles[i].owner;
    g[owner].shots_in_flight -= 1;
    g.projectiles.projectiles[i].in_use = false;
    g.projectiles.projectiles_active -= 1;
    compute_step_rates(g);
    forget_hit(g);
    if g.game.cfg_play_mode == PlayMode::Simultaneous && g[owner].shots_in_flight == 0 {
        refresh_magnet(g, owner);
    }
}

/// `deflect_projectile` (2a4a:28b4): a magnetic shield pushes the shots above it
pub fn deflect_projectile(g: &mut Game, i: i16, p: PlayerId) {
    if !g[p].alive || player_get_mag_charge(g, p) == 0 {
        return;
    }
    let s = g.projectiles.projectiles[i];
    if s.owner == p {
        return;
    }
    let dx = (x87(s.motion.px) - x87(g[p].x)).trunc_to_i16();
    if !(-15..=15).contains(&dx) {
        return;
    }
    let dy = (x87(g[p].y) - x87(s.motion.py)).trunc_to_i16();
    if dy <= 0 || g.gfxvars.screen_bottom >> 2 < dy {
        return;
    }
    player_use_magnet(g, p);
    if s.motion.vx != 0.0 {
        let push = match g.game.cfg_fire_delay {
            0 => x87(50.0),
            delay => x87(50.0) / x87(delay),
        };
        g.projectiles.projectiles[i].motion.vy = f64::from(x87(s.motion.vy) + push);
    }
}

/// `refresh_all_magnets` (2a4a:2a0e)
pub fn refresh_all_magnets(g: &mut Game) {
    for i in 0..g.game.cfg_maxplayers {
        refresh_magnet(g, PlayerId::new(i));
    }
}

/// `refresh_magnet` (2a4a:2a40)
pub fn refresh_magnet(g: &mut Game, p: PlayerId) {
    let magnetic = g.shield.shield_types[g[p].shield].flags & MAGNETIC != 0;
    let charge = if g[p].shield_energy > 0 && magnetic && g[p].alive { 1000 } else { 0 };
    player_set_mag_charge(g, p, charge);
    let works = player_get_mag_charge(g, p) != 0 && g[p].alive;
    let hooks = &mut g.projectiles.step_hooks;
    match hooks.iter().position(|h| *h == p) {
        Some(n) if !works => {
            hooks.remove(n);
        }
        None if works => hooks.insert(0, p),
        Some(_) | None => {}
    }
}
