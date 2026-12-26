//! `items.c`.

use crate::choices::PlayMode;
use crate::digger::digger_hit;
use crate::dirt::dirt_ball_hit;
use crate::dirt::dirt_charge_hit;
use crate::dirtcolumns::earth_disrupter_hit;
use crate::exe::addresses::items as at;
use crate::exe::addresses::messages as msg;
use crate::exe::{At, Exe, FarPtr};
use crate::firewall::assert_failed_msg;
use crate::funky::funky_bomb_hit;
use crate::laser::laser_stub;
use crate::leapfrog::leapfrog_hit;
use crate::liquid::napalm_hit;
use crate::market::load_market;
use crate::mirvdmg::mirv_hit;
use crate::mirvdmg::mirv_split;
use crate::plasmafx::plasma_fire;
use crate::riotfire::riot_bomb_hit;
use crate::riotfire::riot_charge_fire;
use crate::roller::roller_hit;
use crate::shotfall::is_shot_falling;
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

fn find(g: &Game, name: &At<FarPtr>) -> Option<i16> {
    let name = g.exe.pointed(name);
    (0..g.items.item_count).find(|i| g.items.weapons[*i].name == name)
}

/// `disable_item` (26b3:0002): find the item whose name matches and clear its available flag.
pub fn disable_item(g: &mut Game, name: &At<FarPtr>) {
    if let Some(i) = find(g, name) {
        g.items.weapons[i].available = false;
    }
}

/// `find_item` (26b3:004b): return the index of the item with this name, or report a fatal error and return -1 if
/// there is none.
pub fn find_item(g: &mut Game, name: &At<FarPtr>) -> i16 {
    find(g, name).unwrap_or_else(|| {
        assert_failed_msg(g, &at::LIT_00, 0x37, g.exe.text(&at::LIT_01));
        -1
    })
}

/// `setup_items` (26b3:00a4): the first time, count weapons and accessories, load the market and look up the special
/// items. Each time, decide what is on sale with the current settings.
pub fn setup_items(g: &mut Game) {
    if g.items.items_dirty {
        g.items.items_dirty = false;
        let count = g.items.item_count;
        g.game.weapon_count = (0..count).find(|i| g.items.weapons[*i].fire.is_none()).unwrap_or(count);
        g.game.accessory_count = count - g.game.weapon_count;
        load_market(g);
        g.game.item_no_guidance = g.game.weapon_count - 1;
        g.game.item_smoke_tracer = find_item(g, &msg::G_MSG_SMOKE_TRACER);
        g.game.item_heat_guidance = find_item(g, &msg::G_MSG_HEAT_GUIDANCE);
        g.game.item_bal_guidance = find_item(g, &msg::G_MSG_BAL_GUIDANCE);
        g.game.item_horz_guidance = find_item(g, &msg::G_MSG_HORZ_GUIDANCE);
        g.game.item_vert_guidance = find_item(g, &msg::G_MSG_VERT_GUIDANCE);
        g.game.item_lazy_boy = find_item(g, &msg::G_MSG_LAZY_BOY);
        g.game.item_parachute = find_item(g, &msg::G_MSG_PARACHUTE);
        g.game.item_battery = find_item(g, &msg::G_MSG_BATTERY);
        g.game.item_mag_deflector = find_item(g, &msg::G_MSG_MAG_DEFLECTOR);
        g.game.item_shield = find_item(g, &msg::G_MSG_SHIELD);
        g.game.item_force_shield = find_item(g, &msg::G_MSG_FORCE_SHIELD);
        g.game.item_heavy_shield = find_item(g, &msg::G_MSG_HEAVY_SHIELD);
        g.game.item_super_mag = find_item(g, &msg::G_MSG_SUPER_MAG);
        g.game.item_auto_defense = find_item(g, &msg::G_MSG_AUTO_DEFENSE);
        g.game.item_fuel_tank = find_item(g, &msg::G_MSG_FUEL_TANK);
        g.game.item_contact_trigger = find_item(g, &msg::G_MSG_CONTACT_TRIGGER);
        let shields = [
            g.game.item_mag_deflector,
            g.game.item_shield,
            g.game.item_force_shield,
            g.game.item_heavy_shield,
            g.game.item_super_mag,
        ];
        for (shield, item) in g.shield.shield_types.iter_mut().skip(1).zip(shields) {
            shield.item = item;
        }
        for name in [&msg::G_MSG_MIRV, &msg::G_MSG_DEATHS_HEAD] {
            let i = find_item(g, name);
            g.items.weapons[i].split = Some(is_shot_falling);
            g.items.weapons[i].at_split = Some(mirv_split);
        }
    }
    for w in g.items.weapons.iter_mut() {
        w.available = w.arms_level <= g.game.cfg_arms;
    }
    if g.game.cfg_useless_items {
        return;
    }
    if g.game.cfg_suspend_dirt_inv == 100 {
        disable_item(g, &msg::G_MSG_EARTH_DISRUPTER);
    }
    if !g.game.cfg_tunnelling {
        disable_item(g, &msg::G_MSG_CONTACT_TRIGGER);
    }
    if g.game.cfg_trace {
        disable_item(g, &msg::G_MSG_SMOKE_TRACER);
    }
    if !g.game.cfg_falling_tanks {
        disable_item(g, &msg::G_MSG_PARACHUTE);
    }
    match g.game.cfg_play_mode {
        PlayMode::Simultaneous => {
            for name in [
                &msg::G_MSG_FUEL_TANK,
                &msg::G_MSG_CONTACT_TRIGGER,
                &msg::G_MSG_HEAT_GUIDANCE,
                &msg::G_MSG_BAL_GUIDANCE,
                &msg::G_MSG_HORZ_GUIDANCE,
                &msg::G_MSG_VERT_GUIDANCE,
                &msg::G_MSG_LAZY_BOY,
            ] {
                disable_item(g, name);
            }
        }
        PlayMode::Synchronous => disable_item(g, &msg::G_MSG_AUTO_DEFENSE),
        PlayMode::Sequential | PlayMode::None => {}
    }
}

/// `set_item_names` (26b3:03d5): the names in the order of the items.
pub fn set_item_names(g: &mut Game) {
    const NAMES: [&At<FarPtr>; 48] = [
        &msg::G_MSG_BABY_MISSILE,
        &msg::G_MSG_MISSILE,
        &msg::G_MSG_BABY_NUKE,
        &msg::G_MSG_NUKE,
        &msg::G_MSG_LEAPFROG,
        &msg::G_MSG_FUNKY_BOMB,
        &msg::G_MSG_MIRV,
        &msg::G_MSG_DEATHS_HEAD,
        &msg::G_MSG_NAPALM,
        &msg::G_MSG_HOT_NAPALM,
        &msg::G_MSG_TRACER,
        &msg::G_MSG_SMOKE_TRACER,
        &msg::G_MSG_BABY_ROLLER,
        &msg::G_MSG_ROLLER,
        &msg::G_MSG_HEAVY_ROLLER,
        &msg::G_MSG_RIOT_CHARGE,
        &msg::G_MSG_RIOT_BLAST,
        &msg::G_MSG_RIOT_BOMB,
        &msg::G_MSG_HEAVY_RIOT_BOMB,
        &msg::G_MSG_BABY_DIGGER,
        &msg::G_MSG_DIGGER,
        &msg::G_MSG_HEAVY_DIGGER,
        &msg::G_MSG_BABY_SANDHOG,
        &msg::G_MSG_SANDHOG,
        &msg::G_MSG_HEAVY_SANDHOG,
        &msg::G_MSG_DIRT_CLOD,
        &msg::G_MSG_DIRT_BALL,
        &msg::G_MSG_TON_OF_DIRT,
        &msg::G_MSG_LIQUID_DIRT,
        &msg::G_MSG_DIRT_CHARGE,
        &msg::G_MSG_EARTH_DISRUPTER,
        &msg::G_MSG_PLASMA_BLAST,
        &msg::G_MSG_LASER,
        &msg::G_MSG_HEAT_GUIDANCE,
        &msg::G_MSG_BAL_GUIDANCE,
        &msg::G_MSG_HORZ_GUIDANCE,
        &msg::G_MSG_VERT_GUIDANCE,
        &msg::G_MSG_LAZY_BOY,
        &msg::G_MSG_PARACHUTE,
        &msg::G_MSG_BATTERY,
        &msg::G_MSG_MAG_DEFLECTOR,
        &msg::G_MSG_SHIELD,
        &msg::G_MSG_FORCE_SHIELD,
        &msg::G_MSG_HEAVY_SHIELD,
        &msg::G_MSG_SUPER_MAG,
        &msg::G_MSG_AUTO_DEFENSE,
        &msg::G_MSG_FUEL_TANK,
        &msg::G_MSG_CONTACT_TRIGGER,
    ];
    for (w, name) in g.items.weapons.iter_mut().zip(NAMES) {
        w.name = g.exe.pointed(name);
    }
}
