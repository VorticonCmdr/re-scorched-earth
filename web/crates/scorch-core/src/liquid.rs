//! `liquid.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::liquid as at;
use crate::state::Game;
use crate::table::Table;

/// A drop of napalm. `next`: 0 = last, -1 = free.
#[derive(Clone, Copy, Debug, Default)]
pub struct Drop {
    pub x: i16,
    pub y: i16,
    pub next: i16,
}

pub struct State {
    pub flicker_green: i16,
    pub flicker_blue: i16,
    pub liquid_color: i16,
    pub liquid_points: Table<(i16, i16)>,
    pub drops: Table<Drop>,
    pub liquid_free: i16,
    pub drop_next: i16,
    pub drop_wrapped: bool,
    pub liquid_point_count: i16,
    pub liquid_head: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            flicker_green: exe.get(&at::G_FLICKER_GREEN),
            flicker_blue: exe.get(&at::G_FLICKER_BLUE),
            liquid_color: 0,
            liquid_points: Table::new(20),
            drops: Table::new(101),
            liquid_free: 0,
            drop_next: 0,
            drop_wrapped: false,
            liquid_point_count: 0,
            liquid_head: 0,
        }
    }
}

/// `liquid_alloc_drop` (36e6:000b): a free drop (1..100), or -1. Before the pool wraps it just bumps a cursor;
/// after that it looks for a free one.
pub fn liquid_alloc_drop(g: &mut Game) -> i16 {
    todo!()
}

/// `liquid_add_drop` (36e6:007a): 1 if the pool is full
pub fn liquid_add_drop(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `napalm_flicker` (36e6:013e)
pub fn napalm_flicker(g: &mut Game) {
    todo!()
}

/// `napalm_hit` (36e6:01a0)
pub fn napalm_hit(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `liquid_first_drop` (36e6:0757)
pub fn liquid_first_drop(g: &mut Game) -> i16 {
    todo!()
}

/// `liquid_flow_dir` (36e6:076c): 0 down, -1 left, 1 right, 2 nowhere
pub fn liquid_flow_dir(g: &mut Game, x: i16, y: i16) -> i16 {
    todo!()
}

/// `liquid_compare_drops` (36e6:0861): lower on the screen first, then smaller x
pub fn liquid_compare_drops(g: &mut Game, a: i16, b: i16) -> i16 {
    todo!()
}
