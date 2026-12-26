//! `digger.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::digger as at;
use crate::state::Game;
use crate::table::Table;

#[derive(Clone, Copy, Debug, Default)]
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
    todo!()
}

/// `laser_burn_pixel` (251b:0120): walk_disc callback
pub fn laser_burn_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `laser_burn_erase_pixel` (251b:014d): walk_disc callback
pub fn laser_burn_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `sandhog_explode` (251b:017f): the charge at the end of a tunnel
pub fn sandhog_explode(g: &mut Game, x: i16, y: i16, r: i16) {
    todo!()
}

/// `laser_burn` (251b:02a7): the same flash without damage
pub fn laser_burn(g: &mut Game, x: i16, y: i16, r: i16) {
    todo!()
}

/// `tunnel_widen` (251b:0307): clear dirt on both sides of a tunnel head
pub fn tunnel_widen(g: &mut Game, i: i16) {
    todo!()
}

/// `tunnel_pick_dir` (251b:03f1): next step into a random neighbour that is dirt; Sandhogs keep their direction for
/// up to 20 steps.
pub fn tunnel_pick_dir(g: &mut Game, i: i16) {
    todo!()
}

/// `tunnel_run` (251b:05f8)
pub fn tunnel_run(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `tunnel_step` (251b:0665): advance all heads; every 8th step may add one
pub fn tunnel_step(g: &mut Game) {
    todo!()
}
