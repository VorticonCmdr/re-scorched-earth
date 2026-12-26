//! The turn of a computer player, and what it buys (`computer.cpp`, segment 21b5).

use crate::aisolve::spoiler_after_shot;
use crate::aisolve::spoiler_aim;
use crate::bigint::BigInt;
use crate::cash::player_get_cash;
use crate::choices::PlayMode;
use crate::chooser::chooser_after_shot;
use crate::chooser::chooser_aim;
use crate::clearpath::{barrel_is_clear, count_tanks_by_side};
use crate::dbgprintf::debug_printf;
use crate::drawtank::current_aim_angle;
use crate::exe::Exe;
use crate::exe::addresses::computer as at;
use crate::keyboard::kb_poll_scan;
use crate::lineoff::shooter_after_shot;
use crate::lineoff::shooter_aim;
use crate::moronai::moron_aim;
use crate::moronai::moron_buy;
use crate::platform::num::low_word;
use crate::platform::printf::format;
use crate::play::{cycle_weapon, fire_weapon};
use crate::player::PlayerId;
use crate::player::{Target, is_enemy, player_change_power, player_damage, player_set_power, player_turn_barrel};
use crate::poolaim::poolshark_after_shot;
use crate::poolaim::poolshark_aim;
use crate::shield::shield_activate;
use crate::shop::buy_item;
use crate::speaker::beep;
use crate::state::Game;
use crate::table::Table;
use crate::tanksbtw::cyborg_after_shot;
use crate::tanksbtw::cyborg_aim;
use crate::tosser::tosser_after_shot;
use crate::tosser::tosser_aim;

/// Places in `State::ai_types`
pub const SHOOTER: i16 = 1;
pub const POOLSHARK: i16 = 2;
pub const TOSSER: i16 = 3;
pub const SPOILER: i16 = 5;

/// One kind of computer player (C: `AiType`).
#[derive(Clone, Copy, Debug)]
pub struct AiMethod {
    pub name: &'static [u8],
    pub buy: fn(&mut Game, PlayerId),
    pub aim: fn(&mut Game, PlayerId),
    pub after_shot: Option<fn(&mut Game, PlayerId)>,
}

impl AiMethod {
    fn table() -> Table<Self> {
        let method = |buy, aim, after_shot| Self { name: b"", buy, aim, after_shot };
        Table::from(vec![
            method(moron_buy, moron_aim, None),
            method(ai_buy, shooter_aim, Some(shooter_after_shot)),
            method(ai_buy, poolshark_aim, Some(poolshark_after_shot)),
            method(ai_buy, tosser_aim, Some(tosser_after_shot)),
            method(ai_buy, chooser_aim, Some(chooser_after_shot)),
            method(ai_buy, spoiler_aim, Some(spoiler_after_shot)),
            method(ai_buy, cyborg_aim, Some(cyborg_after_shot)),
        ])
    }
}

pub struct State {
    pub ai_types: Table<AiMethod>,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { ai_types: AiMethod::table() }
    }
}

/// The player that `p` shoots at. The ground is a target of humans only.
#[must_use]
pub fn target_player(g: &Game, p: PlayerId) -> Option<PlayerId> {
    match g[p].target {
        Some(Target::Player(t)) => Some(t),
        Some(Target::Ground) | None => None,
    }
}

/// The same, if it is alive.
#[must_use]
pub fn living_target(g: &Game, p: PlayerId) -> Option<PlayerId> {
    target_player(g, p).filter(|&t| g[t].alive)
}

/// The highest power of a damaged tank
#[must_use]
pub fn full_power(g: &Game, p: PlayerId) -> i16 {
    low_word(i64::from(g[p].health) * 10)
}

/// The functions of the type that `p` imitates (`ai_method`). After a shot there may be none: the original
/// then calls a wrong address (bug 42), the port nothing.
fn method(g: &Game, p: PlayerId) -> Option<AiMethod> {
    g[p].ai_method.map(|i| g.computer.ai_types[i])
}

pub fn aim_as_method(g: &mut Game, p: PlayerId) {
    if let Some(m) = method(g, p) {
        (m.aim)(g, p);
    }
}

pub fn after_shot_as_method(g: &mut Game, p: PlayerId) {
    if let Some(after_shot) = method(g, p).and_then(|m| m.after_shot) {
        after_shot(g, p);
    }
}

/// Looks at the keyboard, which can end the round or the game.
fn interrupted(g: &mut Game) -> bool {
    kb_poll_scan(g);
    g.game.mass_kill || g.game.leave_game != 0
}

/// `computer_turn` (21b5:0003)
pub fn computer_turn(g: &mut Game) {
    let p = g.game.current_player;
    for i in 0..10 {
        let enemy = is_enemy(g, p, PlayerId::new(i));
        g[p].not_a_target[i] = (!enemy).into();
    }
    if living_target(g, p).is_none() {
        g[p].target = None;
    }
    let battery = g.game.item_battery;
    while g[p].inventory[battery] > 0 && g[p].health < 85 {
        beep(g, 2000, 40);
        g[p].inventory[battery] -= 1;
        player_damage(g, p, -10, true);
    }
    (own_type(g, p).aim)(g, p);
    if !g[p].alive {
        return;
    }
    let me = &mut g[p];
    me.aim_power = me.aim_power.max(0);
    if i32::from(me.aim_power) > me.health * 10 {
        me.aim_power = low_word(i64::from(me.health) * 10);
    }
    me.aim_angle = me.aim_angle.clamp(0, 180);
    if me.inventory[me.aim_weapon] == 0 {
        me.aim_weapon = 0;
    }
    if g[p].shield_energy == 0 {
        // the best one that it has; the first of the types is no shield
        let c = &g.game;
        let items = [c.item_super_mag, c.item_heavy_shield, c.item_force_shield, c.item_shield, c.item_mag_deflector];
        if let Some((s, _)) = (1..=5).rev().zip(items).find(|&(_, item)| g[p].inventory[item] > 0) {
            shield_activate(g, p, s, None);
        }
    }
    if g[p].inventory[g.game.item_parachute] > 0 {
        g[p].parachute_ready = g.gfxvars.field_bottom - g[p].y > 10;
        // g_unused_5100, which the original asks here, is always 1
        g[p].parachute_threshold = if g[p].inventory[battery] > 0 { 10 } else { 5 };
    }
    if interrupted(g) {
        return;
    }
    while g[p].power != g[p].aim_power {
        let wanted = g[p].aim_power;
        if g.game.fast_mode {
            player_set_power(g, p, wanted);
        } else {
            let d = (wanted - g[p].power).clamp(-15, 15);
            player_change_power(g, p, d);
        }
        if interrupted(g) {
            return;
        }
    }
    while current_aim_angle(g) != g[p].aim_angle {
        if interrupted(g) {
            return;
        }
        if !g.game.fast_mode {
            g.delay(10);
        }
        let d = if current_aim_angle(g) > g[p].aim_angle { -1 } else { 1 };
        player_turn_barrel(g, p, d);
    }
    let step = if g[p].aim_weapon < g[p].weapon { 1 } else { -1 };
    while g[p].weapon != g[p].aim_weapon {
        cycle_weapon(g, step);
    }
    if interrupted(g) || g.game.cfg_play_mode != PlayMode::Sequential {
        return;
    }
    debug_check_ai_aim(g);
    fire_weapon(g);
    let p = g.game.current_player;
    if !g[p].alive || g[p].computer_type == 0 || interrupted(g) {
        return;
    }
    if let Some(after_shot) = own_type(g, p).after_shot {
        after_shot(g, p);
    }
}

/// The type of a computer player
fn own_type(g: &Game, p: PlayerId) -> AiMethod {
    g.computer.ai_types[g[p].computer_type - 1]
}

/// `computer_buy` (21b5:04df)
pub fn computer_buy(g: &mut Game, p: PlayerId) {
    if g.game.cfg_computers_buy {
        (own_type(g, p).buy)(g, p);
    }
}

/// More cash than the price, not just as much
fn can_buy(g: &mut Game, p: PlayerId, item: i16) -> bool {
    player_get_cash(g, p) > BigInt::from(g.items.weapons[item].price) && g.items.weapons[item].available
}

/// `ai_buy` (21b5:05f7): all types but the Moron buy the same.
pub fn ai_buy(g: &mut Game, p: PlayerId) {
    let buy_first = |g: &mut Game, item: i16| {
        let buy = g[p].inventory[item] == 0 && can_buy(g, p, item);
        if buy {
            if item == g.game.item_parachute {
                g[p].parachute_ready = true;
            }
            buy_item(g, p, item);
        }
    };
    if player_get_cash(g, p) > BigInt::from(50000) {
        buy_first(g, g.game.item_heavy_shield);
        buy_first(g, g.game.item_force_shield);
    }
    buy_first(g, g.game.item_shield);
    buy_first(g, g.game.item_parachute);
    // Baby Nuke, Missile
    for item in [2, 1] {
        while can_buy(g, p, item) && g[p].inventory[item] < 5 {
            buy_item(g, p, item);
        }
    }
    let battery = g.game.item_battery;
    if g[p].inventory[battery] < 8 && can_buy(g, p, battery) {
        buy_item(g, p, battery);
    }
}

/// `ai_pick_weapon` (21b5:0abc): Nuke, Baby Nuke or Missile if the blast stays away from the player.
///
/// Original fault: `barrel_is_clear` looks along the barrel, which has not been turned yet.
pub fn ai_pick_weapon(g: &mut Game, p: PlayerId) {
    let weapon = barrel_is_clear(g, p).map(|distance| {
        let fits = |&i: &i16| g[p].inventory[i] > 0 && g.items.weapons[i].scaled_radius < distance;
        (1..=3).rev().find(fits).unwrap_or(g[p].weapon)
    });
    g[p].aim_weapon = weapon.unwrap_or(0);
}

/// `debug_check_ai_aim` (21b5:0b3b): a message for the developer if nobody stands where the barrel points. The count
/// may use up a random number.
fn debug_check_ai_aim(g: &mut Game) {
    let p = g.game.current_player;
    let (left, right, _) = count_tanks_by_side(g, p);
    if g[p].facing == 1 && right == 0 || g[p].facing == -1 && left == 0 {
        let text = format(g.exe.text(&at::LIT_00), &[own_type(g, p).name.into()]);
        debug_printf(g, &text);
    }
}

/// `set_ai_type_names` (21b5:0bab)
pub fn set_ai_type_names(g: &mut Game) {
    use crate::exe::addresses::messages as msg;
    let names = [
        &msg::G_MSG_MORON,
        &msg::G_MSG_SHOOTER,
        &msg::G_MSG_POOLSHARK,
        &msg::G_MSG_TOSSER,
        &msg::G_MSG_CHOOSER,
        &msg::G_MSG_SPOILER,
        &msg::G_MSG_CYBORG,
    ];
    for (t, name) in g.computer.ai_types.iter_mut().zip(names) {
        t.name = g.exe.pointed(name);
    }
}
