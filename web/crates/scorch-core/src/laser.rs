//! `laser.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::laser as at;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub plasma_anim: i16,
    pub laser_energy: i16,
    pub laser_wave_a: Table<i16>,
    pub laser_wave_b: Table<i16>,
    pub laser_wave_pos: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            plasma_anim: exe.get(&at::G_PLASMA_ANIM),
            laser_energy: 0,
            laser_wave_a: Table::new(15),
            laser_wave_b: Table::new(15),
            laser_wave_pos: 0,
        }
    }
}

/// `laser_stub` (3319:0004): an empty fire routine -- fire_shot recognises the laser by this function's address
/// rather than by launching a projectile.
pub fn laser_stub(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `laser_make_side_wave` (3319:0016): precompute the 15-point sideways ripple offsets for the laser beam, rotated
/// to the beam's angle.
pub fn laser_make_side_wave(g: &mut Game, angle: f64) {
    todo!()
}

/// `laser_erase_pixel` (3319:00d8): erase one column of the laser beam (its three colour strands at the centre and
/// +/- the ripple offset), advancing the wave index each call. Honours field bounds and wrap-around walls.
pub fn laser_erase_pixel(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `laser_step` (3319:01fe): advance the laser beam by one pixel column -- test what it hits (tank body, a tank's
/// reflector, dirt), apply the effect, draw the three beam strands, and spend beam energy. Returns 0 once spent.
pub fn laser_step(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `plasma_laser_step` (3319:041e): advance the plasma laser -- a short vertical column of texture-mapped pixels
/// around (x, y). Cycles the plasma palette every few steps and spends beam energy.
pub fn plasma_laser_step(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `laser_fire` (3319:0516): fire the laser/plasma beam from (x, y) at the given angle. Beam energy is power*10 (no
/// batteries). Depending on the weapon kind, walks the beam with laser_step (+ an erase pass) or plasma_laser_step.
pub fn laser_fire(g: &mut Game, x: i16, y: i16, power: i16, angle: f64) {
    todo!()
}
