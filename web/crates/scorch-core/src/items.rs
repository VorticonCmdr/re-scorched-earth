//! `items.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::digger::digger_hit;
use crate::dirt::dirt_ball_hit;
use crate::dirt::dirt_charge_hit;
use crate::dirtcolumns::earth_disrupter_hit;
use crate::exe::Exe;
use crate::exe::addresses::items as at;
use crate::funky::funky_bomb_hit;
use crate::laser::laser_stub;
use crate::leapfrog::leapfrog_hit;
use crate::liquid::napalm_hit;
use crate::mirvdmg::mirv_hit;
use crate::plasmafx::plasma_fire;
use crate::riotfire::riot_bomb_hit;
use crate::riotfire::riot_charge_fire;
use crate::roller::roller_hit;
use crate::state::Game;
use crate::table::Table;
use crate::tracer::missile_hit;
use crate::tracer::tracer_hit;

/// A weapon or an accessory of the shop (`g_weapons`).
#[derive(Clone, Debug, Default)]
pub struct Weapon {
    pub name: &'static [u8],
    pub base_price: u16,
    pub bundle_size: i16,
    pub arms_level: i16,
    /// what a weapon does where it lands; `None` for an accessory
    pub fire: Option<fn(&mut Game, i16, i16)>,
    pub blast_radius: i16,
    /// for warheads: is it time to split, and how
    pub split: Option<fn(&mut Game, i16) -> bool>,
    pub at_split: Option<fn(&mut Game, i16)>,
    pub scaled_radius: i16,
    pub price: i32,
    pub sold: i16,
    pub available: bool,
    pub field_22: i16,
    pub price_term: f64,
    pub market_price: f64,
}

impl Weapon {
    /// The table in the EXE has pointers to the functions, so the order here is that of the table.
    fn table(exe: &'static Exe) -> Table<Self> {
        const FIRE: [fn(&mut Game, i16, i16); 33] = [
            missile_hit,
            missile_hit,
            missile_hit,
            missile_hit,
            leapfrog_hit,
            funky_bomb_hit,
            mirv_hit,
            mirv_hit,
            napalm_hit,
            napalm_hit,
            tracer_hit,
            tracer_hit,
            roller_hit,
            roller_hit,
            roller_hit,
            riot_charge_fire,
            riot_charge_fire,
            riot_bomb_hit,
            riot_bomb_hit,
            digger_hit,
            digger_hit,
            digger_hit,
            digger_hit,
            digger_hit,
            digger_hit,
            dirt_ball_hit,
            dirt_ball_hit,
            dirt_ball_hit,
            napalm_hit,
            dirt_charge_hit,
            earth_disrupter_hit,
            plasma_fire,
            laser_stub,
        ];
        let int = |r: &[u8], i: usize| i16::from_le_bytes([r[i], r[i + 1]]);
        let mut fire = FIRE.into_iter();
        let weapon = |r: &[u8; 0x34]| Self {
            base_price: crate::platform::num::unsigned(int(r, 4)),
            bundle_size: int(r, 6),
            arms_level: int(r, 8),
            fire: fire.next(),
            blast_radius: int(r, 0xe),
            ..Self::default()
        };
        Table::from(exe.raw(&at::G_WEAPONS).as_chunks().0.iter().map(weapon).collect::<Vec<_>>())
    }
}

pub struct State {
    pub weapons: Table<Weapon>,
    pub item_count: i16,
    pub items_dirty: bool,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            weapons: Weapon::table(exe),
            item_count: exe.get(&at::G_ITEM_COUNT),
            items_dirty: exe.get(&at::G_ITEMS_DIRTY) != 0,
        }
    }
}

/// `disable_item` (26b3:0002): find the item whose name matches and clear its available flag.
pub fn disable_item(g: &mut Game, name: &[u8]) {
    todo!()
}

/// `find_item` (26b3:004b): return the index of the item with this name, or report a fatal error and return -1 if
/// there is none.
pub fn find_item(g: &mut Game, name: &[u8]) -> i16 {
    todo!()
}

/// `setup_items` (26b3:00a4): once after the market loads, split weapons from accessories, cache the special items
/// by name, install two weapons' fire/draw functions, set availability from price, then disable items per the
/// config.
pub fn setup_items(g: &mut Game) {
    todo!()
}

/// `set_item_names` (26b3:03d5): copy each item's name pointer from the name table into g_weapons().name. Unrolled,
/// one assignment per item.
pub fn set_item_names(g: &mut Game) {
    todo!()
}
