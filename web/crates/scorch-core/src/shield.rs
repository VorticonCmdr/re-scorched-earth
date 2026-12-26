//! `shield.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::shield as at;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

/// `Shield` in `player.h`
#[derive(Clone, Copy, Debug, Default)]
pub struct Shield {
    pub kind: i16,
    /// when new
    pub energy: i16,
    pub radius: i16,
    pub red: i16,
    pub green: i16,
    pub blue: i16,
    /// 2 and 4 = magnetic
    pub flags: i16,
    /// < 0 = no inventory item
    pub item: i16,
}

impl Shield {
    fn table(exe: &'static Exe) -> Table<Self> {
        let read = |r: &[u8; 16]| {
            let [kind, energy, radius, red, green, blue, flags, item] =
                std::array::from_fn(|i| i16::from_le_bytes([r[2 * i], r[2 * i + 1]]));
            Self { kind, energy, radius, red, green, blue, flags, item }
        };
        Table::from(exe.raw(&at::G_SHIELD_TYPES).as_chunks().0.iter().map(read).collect::<Vec<_>>())
    }
}

/// Corners of a rectangle on the screen.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Rect {
    pub x1: i16,
    pub y1: i16,
    pub x2: i16,
    pub y2: i16,
}

pub struct State {
    pub shield_types: Table<Shield>,
    pub shield_skip: Option<Rect>,
    pub shield_color: i16,
    pub recolor_top: i16,
    pub recolor_from: i16,
    pub recolor_to: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            shield_types: Shield::table(exe),
            shield_skip: None,
            shield_color: 0,
            recolor_top: 0,
            recolor_from: 0,
            recolor_to: 0,
        }
    }
}

/// `has_magnetic_shield` (4191:0004)
pub fn has_magnetic_shield(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `shield_absorb` (4191:0034): returns the damage that gets through
pub fn shield_absorb(g: &mut Game, p: PlayerId, damage: i16) -> i16 {
    todo!()
}

/// `shield_recharge` (4191:0262)
pub fn shield_recharge(g: &mut Game, p: PlayerId, amount: i16) {
    todo!()
}

/// `shield_draw_pixel` (4191:0339): walk_shield_rings callback; not over dirt
pub fn shield_draw_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `shield_erase_pixel` (4191:03d4): walk_shield_rings callback
pub fn shield_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `shield_activate` (4191:0455): use one from the inventory and fade it in
pub fn shield_activate(g: &mut Game, p: PlayerId, s: i16, skip: Option<Rect>) {
    todo!()
}

/// `shield_recolor_pixel` (4191:068c): walk_shield_rings callback
pub fn shield_recolor_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `shield_prepare_dirt_fall` (4191:06ca): give the lower half of the shield its own colour, so that falling dirt
/// can tell it from the upper half
pub fn shield_prepare_dirt_fall(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `is_shield_item` (4191:079c)
pub fn is_shield_item(g: &mut Game, item: i16) -> bool {
    todo!()
}
