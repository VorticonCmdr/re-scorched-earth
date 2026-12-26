//! `player.cpp`.

use crate::award::award_damage;
use crate::bigint::BigInt;
use crate::bigintio::{bigint_read, bigint_write};
use crate::cash::player_get_cash;
use crate::choices::{PlayMode, Scoring, Sky, TeamMode};
use crate::drawtank::{draw_barrel_line, draw_tank, erase_tank, update_barrel};
use crate::exe::addresses::player as at;
use crate::exe::addresses::{computer, game, messages};
use crate::exe::{Exe, FarPtr, Value};
use crate::firewall::assert_failed;
use crate::font::draw_text;
use crate::initgfx::set_draw_color;
use crate::platform::clock::Work;
use crate::platform::files::File;
use crate::platform::num::{index, int, low_word, signed, unsigned};
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::playersetup::set_all_player_palettes;
use crate::simround::{status_draw_health_bar, status_draw_power_bar};
use crate::sky::set_shadow_color;
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::statshld::status_draw_guidance;
use crate::table::Table;
use crate::tankicon::walk_tank_outline;
use crate::vgacolor::set_vga_color;

/// One of the ten players (C: a `Player *`).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct PlayerId(i16);

impl PlayerId {
    /// C: a null pointer. `g.game.current_player` is nobody between turns. Using it as an index stops the program.
    pub const NOBODY: Self = Self(-1);

    #[must_use]
    pub const fn new(i: i16) -> Self {
        Self(i)
    }

    /// The place in `g.game.players`
    #[must_use]
    pub const fn index(self) -> i16 {
        self.0
    }
}

impl std::ops::Index<PlayerId> for Game {
    type Output = Player;

    fn index(&self, p: PlayerId) -> &Player {
        &self.game.players[p.0]
    }
}

impl std::ops::IndexMut<PlayerId> for Game {
    fn index_mut(&mut self, p: PlayerId) -> &mut Player {
        &mut self.game.players[p.0]
    }
}

/// What a player shoots at.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Target {
    Player(PlayerId),
    /// A place on the ground (`target_x`, `target_y`). The original has the address of `g_dirt_red` here.
    Ground,
}

/// `Player` in `player.h`
#[derive(Clone, Debug, Default)]
pub struct Player {
    pub tank_type: i16,
    pub barrel_length: i16,
    pub turret_dx: i16,
    pub turret_dy: i16,
    pub half_width: i16,
    pub height: i16,
    pub parachute_open: bool,
    pub x: i16,
    pub y: i16,
    pub barrel_x: i16,
    pub barrel_y: i16,
    pub weapon: i16,
    pub alive: bool,
    pub color: i16,
    pub red: i16,
    pub green: i16,
    pub blue: i16,
    /// 0 = human, else the place in `g.computer.ai_types` plus 1
    pub computer_type: i16,
    /// The type that others see: `HIDDEN` if it was drawn at random, else `computer_type` - 1
    pub type_hidden: i16,
    pub field_26: i16,
    pub parachute_ready: bool,
    pub trigger_on: bool,
    pub parachute_threshold: i16,
    pub shots_in_flight: i16,
    pub team: i16,
    pub aim_angle: i16,
    pub aim_power: i16,
    pub aim_weapon: i16,
    pub shots_at_target: i16,
    pub target_x: i16,
    pub target_y: i16,
    pub grudge_game: Table<i16>,
    pub grudge_round: Table<i16>,
    pub not_a_target: Table<i16>,
    /// place in `g.computer.ai_types`
    pub ai_method: Option<i16>,
    pub angle: i16,
    pub facing: i16,
    pub shield_energy: i16,
    pub mag_charge: i16,
    pub guidance: i16,
    pub max_power: i16,
    pub power: i16,
    pub index: i16,
    pub health: i32,
    pub max_health: i32,
    pub fuel: i16,
    pub rounds_won: i16,
    pub target: Option<Target>,
    /// how many of each item
    pub inventory: Table<i16>,
    pub name: Vec<u8>,
    pub score: BigInt,
    pub cash: BigInt,
    pub interest: BigInt,
    /// place in `g.shield.shield_types`
    pub shield: i16,
}

impl Player {
    /// A place in `g_players` before somebody plays there
    #[must_use]
    pub fn unused() -> Self {
        let zeros = || Table::new(10);
        Self {
            grudge_game: zeros(),
            grudge_round: zeros(),
            not_a_target: zeros(),
            inventory: Table::new(48),
            ..Self::default()
        }
    }
}

/// `type_hidden` of a player whose type is a secret
pub const HIDDEN: i16 = -2;

/// An `int` or a flag of the record in a saved game.
trait Int {
    fn get(&self) -> i16;
    fn set(&mut self, v: i16);
}

impl Int for i16 {
    fn get(&self) -> i16 {
        *self
    }
    fn set(&mut self, v: i16) {
        *self = v;
    }
}

impl Int for bool {
    fn get(&self) -> i16 {
        (*self).into()
    }
    fn set(&mut self, v: i16) {
        *self = v != 0;
    }
}

/// `g_players` and `g_dirt_red` in the data segment, for the two pointers in a saved record
const PLAYERS: u16 = 0xd568;
const PLAYER_SIZE: u16 = 0xca;
const DIRT_RED: u16 = 0xdd4c;
const AI_TYPE_SIZE: u16 = 0x10;
/// The data segment if the program is loaded at 1000h, as everywhere in `docs/`
const DGROUP: u16 = 0x5f38;
/// Bytes between `target_y` and `grudge_game` that nothing uses
const UNUSED: usize = 0x14;

impl Player {
    /// The record from its start up to `target_y`
    fn first_numbers(&mut self) -> [&mut dyn Int; 31] {
        [
            &mut self.tank_type,
            &mut self.barrel_length,
            &mut self.turret_dx,
            &mut self.turret_dy,
            &mut self.half_width,
            &mut self.height,
            &mut self.parachute_open,
            &mut self.x,
            &mut self.y,
            &mut self.barrel_x,
            &mut self.barrel_y,
            &mut self.weapon,
            &mut self.alive,
            &mut self.color,
            &mut self.red,
            &mut self.green,
            &mut self.blue,
            &mut self.computer_type,
            &mut self.type_hidden,
            &mut self.field_26,
            &mut self.parachute_ready,
            &mut self.trigger_on,
            &mut self.parachute_threshold,
            &mut self.shots_in_flight,
            &mut self.team,
            &mut self.aim_angle,
            &mut self.aim_power,
            &mut self.aim_weapon,
            &mut self.shots_at_target,
            &mut self.target_x,
            &mut self.target_y,
        ]
    }

    fn grudges(&mut self) -> impl Iterator<Item = &mut i16> {
        self.grudge_game.iter_mut().chain(self.grudge_round.iter_mut()).chain(self.not_a_target.iter_mut())
    }

    /// The numbers behind `ai_method`
    fn last_numbers(&mut self) -> [&mut dyn Int; 8] {
        [
            &mut self.angle,
            &mut self.facing,
            &mut self.shield_energy,
            &mut self.mag_charge,
            &mut self.guidance,
            &mut self.max_power,
            &mut self.power,
            &mut self.index,
        ]
    }

    /// The first B2h bytes of the record in memory, with its pointers.
    fn to_record(&self) -> Vec<u8> {
        let pointer = |offset: Option<u16>| {
            let (offset, segment) = offset.map_or((0, 0), |o| (o, DGROUP));
            [offset.to_le_bytes(), segment.to_le_bytes()].concat()
        };
        let mut p = self.clone();
        let mut out: Vec<u8> = p.first_numbers().iter().flat_map(|n| n.get().to_le_bytes()).collect();
        out.extend([0; UNUSED]);
        out.extend(p.grudges().flat_map(|n| n.to_le_bytes()));
        out.extend(pointer(self.ai_method.map(|i| computer::G_AI_TYPES.offset + unsigned(i) * AI_TYPE_SIZE)));
        out.extend(p.last_numbers().iter().flat_map(|n| n.get().to_le_bytes()));
        out.extend([self.health.to_le_bytes(), self.max_health.to_le_bytes()].concat());
        out.extend([self.fuel.to_le_bytes(), self.rounds_won.to_le_bytes()].concat());
        out.extend(pointer(self.target.map(|t| match t {
            Target::Player(q) => PLAYERS + unsigned(q.0) * PLAYER_SIZE,
            Target::Ground => DIRT_RED,
        })));
        out
    }

    /// Reads what `to_record` has written. The segment of a pointer depends on the free memory of DOS, so only the
    /// offset counts.
    fn read_record(&mut self, f: &mut File) {
        self.first_numbers().into_iter().for_each(|n| n.set(f.read_int()));
        f.read(UNUSED);
        self.grudges().for_each(|n| *n = f.read_int());
        f.read(4); // ai_method
        self.last_numbers().into_iter().for_each(|n| n.set(f.read_int()));
        self.health = f.read_long();
        self.max_health = f.read_long();
        self.fuel = f.read_int();
        self.rounds_won = f.read_int();
        let at = FarPtr::read(f.read(4)).offset;
        self.target = if at == DIRT_RED {
            Some(Target::Ground)
        } else {
            let number = at.checked_sub(PLAYERS).map(|d| d / PLAYER_SIZE).filter(|n| *n < 10);
            number.map(|n| Target::Player(PlayerId(signed(n))))
        };
    }

    /// `player_construct` (3a16:0005): the lists get their length
    fn allocate(&mut self, items: i16) {
        for list in [&mut self.grudge_game, &mut self.grudge_round, &mut self.not_a_target] {
            list.resize(10, 0);
        }
        self.inventory.resize(index(items), 0);
    }
}

/// `g_player_colors`: red, green and blue
fn standard_color(exe: &Exe, i: i16) -> (i16, i16, i16) {
    let color = &exe.raw(&at::G_PLAYER_COLORS)[index(i) * 6..];
    (i16::read(color), i16::read(&color[2..]), i16::read(&color[4..]))
}

/// C: `isspace`
#[must_use]
pub const fn is_space(c: u8) -> bool {
    matches!(c, 9..=13 | b' ')
}

/// A name without spaces around it, or nothing if nothing is left.
#[must_use]
pub fn trimmed(name: &[u8]) -> Option<&[u8]> {
    let start = name.iter().position(|c| !is_space(*c))?;
    let end = name.iter().rposition(|c| !is_space(*c))?;
    Some(&name[start..=end])
}

pub struct State {
    pub contrast_count: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { contrast_count: exe.get(&at::G_CONTRAST_COUNT) }
    }
}

/// `player_assign` (3a16:0146): only what a picture of the tank needs
pub fn player_assign(p: &mut Player, src: &Player) {
    p.name.clone_from(&src.name);
    p.inventory.clone_from(&src.inventory);
    p.color = src.color;
    (p.red, p.green, p.blue) = (src.red, src.green, src.blue);
    p.tank_type = src.tank_type;
}

/// `player_start_round` (3a16:0245)
pub fn player_start_round(g: &mut Game, p: PlayerId) {
    let health = g.exe.get(&game::G_START_HEALTH);
    let guidance = g.game.item_no_guidance;
    let q = &mut g[p];
    q.alive = true;
    q.trigger_on = false;
    q.max_health = health;
    q.health = health;
    (q.barrel_x, q.barrel_y) = (0, 0);
    q.shield_energy = 0;
    q.guidance = guidance;
    q.target = None;
    q.ai_method = None;
    q.grudge_round.fill(0);
    q.not_a_target.fill(0);
    q.power = 200;
    player_update_max_power(g, p);
}

/// `player_init` (3a16:0320)
pub fn player_init(g: &mut Game, p: PlayerId, index: i16) {
    let count = g.items.item_count;
    let color = standard_color(g.exe, index);
    let q = &mut g[p];
    q.allocate(count);
    q.index = index;
    (q.red, q.green, q.blue) = color;
    q.team = index;
    q.shield_energy = 0;
    q.shield = 0;
    q.parachute_ready = false;
    q.parachute_threshold = 5;
    q.computer_type = 0;
    q.type_hidden = -1;
    q.rounds_won = 0;
    q.color = index * 8;
    q.weapon = 0;
    q.shots_in_flight = 0;
    q.inventory[0] = 99;
    for i in 1..count {
        let all = g.game.mayhem && g.items.weapons[i].available;
        g[p].inventory[i] = if all { 99 } else { 0 };
    }
    for i in 0..g.game.cfg_maxplayers {
        g[p].grudge_game[i] = 0;
    }
    let cash = if g.game.cfg_team_mode == TeamMode::Corporate { 0 } else { g.game.cfg_initial_cash };
    let q = &mut g[p];
    q.fuel = 0;
    q.score = BigInt::default();
    q.interest = BigInt::default();
    q.cash = cash.into();
}

/// `player_save` (3a16:04bf)
pub fn player_save(g: &mut Game, p: PlayerId, f: &mut File) {
    let q = &g[p];
    let mut out = q.to_record();
    out.extend((int(q.name.len()) + 1).to_le_bytes());
    out.extend(&q.name);
    out.push(0);
    out.extend(q.inventory.iter().flat_map(|n| n.to_le_bytes()));
    [&q.score, &q.cash, &q.interest].into_iter().for_each(|n| bigint_write(n, &mut out));
    f.write(&out);
}

/// `player_load` (3a16:05a2)
pub fn player_load(g: &mut Game, p: PlayerId, f: &mut File) {
    let big = |f: &mut File| {
        let size = unsigned(f.read_int());
        let mut bytes = size.to_le_bytes().to_vec();
        bytes.extend(f.read(2 * usize::from(size)));
        bigint_read(&mut &bytes[..]).unwrap_or_default()
    };
    let count = g.items.item_count;
    let q = &mut g[p];
    q.allocate(count);
    q.read_record(f);
    let length = unsigned(f.read_int());
    q.name = f.read(length.into()).iter().copied().take_while(|c| *c != 0).collect();
    q.inventory.iter_mut().for_each(|n| *n = f.read_int());
    q.score = big(f);
    q.cash = big(f);
    q.interest = big(f);
    q.shield = 0;
    q.ai_method = None;
    (0..10).for_each(|_| g.spend(Work::FileRead));
}

/// `tank_can_move` (3a16:06be)
pub fn tank_can_move(g: &Game, p: PlayerId) -> bool {
    !matches!(g[p].tank_type, 0 | 1)
}

/// `player_fuel` (3a16:06e9)
pub fn player_fuel(g: &Game, p: PlayerId) -> i16 {
    g[p].inventory[g.game.item_fuel_tank] * 10 + g[p].fuel
}

/// `player_use_fuel` (3a16:0718)
pub fn player_use_fuel(g: &mut Game, p: PlayerId, amount: i16) {
    let tank = g.game.item_fuel_tank;
    let q = &mut g[p];
    q.fuel -= amount;
    while q.fuel < 0 && q.inventory[tank] > 0 {
        q.fuel += 10;
        q.inventory[tank] -= 1;
    }
    q.fuel = q.fuel.max(0);
}

/// `player_get_score` (3a16:0819): Greedy counts money and unused items
pub fn player_get_score(g: &Game, p: PlayerId) -> BigInt {
    match g.game.cfg_scoring {
        Scoring::Basic | Scoring::Standard => g[p].score.clone(),
        Scoring::Greedy => {
            let mut worth = player_get_cash(g, p);
            for i in 1..g.items.item_count {
                let (n, w) = (g[p].inventory[i], &g.items.weapons[i]);
                if n > 0 {
                    let value = x87(n) * x87(w.price) / x87(w.bundle_size) * x87(0.8);
                    worth = &worth + &value.trunc_to_i32().into();
                }
            }
            worth
        }
    }
}

/// `player_set_name` (3a16:09bf)
pub fn player_set_name(g: &mut Game, p: PlayerId, name: &[u8]) {
    g[p].name = trimmed(name).unwrap_or_else(|| g.exe.text(&at::LIT_00)).to_vec();
}

/// `player_change_power` (3a16:0abe)
pub fn player_change_power(g: &mut Game, p: PlayerId, delta: i16) {
    if g.gfxvars.cfg_sound {
        g.machine.sound(20);
    }
    player_set_power(g, p, g[p].power + delta);
    if g.gfxvars.cfg_sound {
        speaker_off(g);
    }
}

/// The most power that a player with this health has.
fn power_of_health(p: &Player) -> i32 {
    1000 * p.health / p.max_health
}

/// `player_update_max_power` (3a16:0b03)
pub fn player_update_max_power(g: &mut Game, p: PlayerId) {
    let q = &mut g[p];
    q.max_power = low_word(power_of_health(q).into());
    if q.power > q.max_power {
        let power = q.max_power;
        player_set_power(g, p, power);
    }
}

/// A number in the status line. `column` and `line` (0 or 1) are its place, the text starts at `x`.
fn status_number(g: &mut Game, column: i16, line: i16, x: i16, text: &[u8]) {
    let y = g.exe.get(&game::G_STATUS_Y) + line * 12;
    let (left, right) = (g.play.status_x[column], g.play.status_x[column + 1] - 1);
    g.fill_rect(left, y, right, y + 11, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, x, y, text);
}

fn has_turn(g: &Game, p: PlayerId) -> bool {
    g.game.turn_active && g.game.current_player == p
}

/// `player_set_power` (3a16:0b6e)
pub fn player_set_power(g: &mut Game, p: PlayerId, power: i16) {
    let power = if power < 0 { 0 } else { power.min(g[p].max_power) };
    if g[p].power == power {
        return;
    }
    g[p].power = power;
    if g.game.cfg_play_mode == PlayMode::Simultaneous {
        status_draw_power_bar(g, p);
    } else if has_turn(g, p) {
        let text = format(g.exe.text(&at::LIT_01), &[power.into()]);
        g.game.text_buffer.clone_from(&text);
        status_number(g, 1, 0, g.play.status_x[1], &text);
    }
}

/// `player_compare_rank` (3a16:0c71)
pub fn player_compare_rank(g: &Game, a: PlayerId, b: PlayerId) -> i16 {
    if g.game.cfg_scoring != Scoring::Greedy && g[a].rounds_won != g[b].rounds_won {
        return g[a].rounds_won - g[b].rounds_won;
    }
    let difference = &player_get_score(g, a) - &player_get_score(g, b);
    if difference < BigInt::default() { -1 } else { 1 }
}

/// `player_draw_max_power` (3a16:0d78): a damaged tank gets darker
pub fn player_draw_max_power(g: &mut Game, p: PlayerId) {
    let q = &g[p];
    let (color, red, green, blue) = (q.color, q.red, q.green, q.blue);
    let damage = low_word((100 * (q.max_health - q.health) / q.max_health).into());
    if g.game.cfg_sky != Sky::Black {
        for i in 1..4_i16 {
            // 16-bit integers wrap, and the health can be far below 0
            let level = f64::from(x87(100 - i.wrapping_mul(damage) / 3) / x87(100.0));
            let part = |c: i16| (x87(c) * x87(level)).trunc_to_i16();
            set_shadow_color(g, color + i, part(red), part(green), part(blue), 1);
        }
    }
    if g.game.cfg_status_bar {
        if g.game.cfg_play_mode == PlayMode::Simultaneous {
            status_draw_health_bar(g, p);
        } else if has_turn(g, p) {
            let power = power_of_health(&g[p]).max(0);
            let text = format(g.exe.text(&at::LIT_02), &[power.into()]);
            g.game.text_buffer.clone_from(&text);
            status_number(g, 1, 1, g.play.status2_x[1], &text);
        }
    }
}

/// `tank_falls_dead` (3a16:0f44): killed by a fall
pub fn tank_falls_dead(g: &mut Game, p: PlayerId) {
    for i in 0..4 {
        set_vga_color(g, g[p].color + i, 63, 20, 20);
    }
    beep(g, 100, 15);
    g.delay(5);
    beep(g, 200, 10);
    g.delay(10);
    beep(g, 100, 20);
    if g[p].shield_energy != 0 {
        draw_tank(g, p, false, true);
        g[p].shield_energy = 0;
        draw_tank(g, p, false, false);
    }
}

/// `player_damage` (3a16:0fe8): a negative amount heals
pub fn player_damage(g: &mut Game, p: PlayerId, amount: i16, by_shot: bool) {
    let old = low_word(g[p].health.into());
    if amount < 0 {
        let q = &mut g[p];
        q.health = (q.health - i32::from(amount)).min(q.max_health);
        if i32::from(old) != q.health {
            player_draw_max_power(g, p);
            player_update_max_power(g, p);
        }
        return;
    }
    if amount > 0 {
        let done = i32::from(amount).min(g[p].health.max(0));
        let shooter = g.game.current_player;
        if !g.game.tanks_settling && by_shot && shooter != PlayerId::NOBODY {
            let i = g[shooter].index;
            g[p].grudge_game[i] += 1;
            g[p].grudge_round[i] += 1;
        }
        award_damage(g, shooter, p, done, 0);
        g[p].health -= i32::from(amount);
        if old > 0 && g[p].health <= 0 && g.game.tanks_settling {
            tank_falls_dead(g, p);
        }
        if g.game.cfg_play_mode == PlayMode::Simultaneous {
            let battery = g.game.item_battery;
            let q = &mut g[p];
            while q.inventory[battery] > 0 && q.health > 0 && q.health < q.max_health - 10 {
                q.inventory[battery] -= 1;
                q.health += 10;
            }
        }
    }
    player_draw_max_power(g, p);
    player_update_max_power(g, p);
}

/// `player_get_mag_charge` (3a16:11f6)
pub fn player_get_mag_charge(g: &Game, p: PlayerId) -> i16 {
    if g[p].shield_energy == 0 { 0 } else { g[p].mag_charge }
}

/// `player_shield_percent` (3a16:121f)
pub fn player_shield_percent(g: &mut Game, p: PlayerId) -> i16 {
    let energy = g[p].shield_energy;
    if energy == 0 {
        return 0;
    }
    let full = g.shield.shield_types[g[p].shield].energy;
    if full <= 0 {
        assert_failed(g, &at::LIT_04, 366);
    }
    match (x87(energy) / x87(full) * x87(100.0)).trunc_to_i16() {
        100 if energy != full => 99,
        0 => 1,
        percent => percent,
    }
}

/// `player_turn_barrel` (3a16:12e0)
pub fn player_turn_barrel(g: &mut Game, p: PlayerId, delta: i16) {
    let facing = g[p].facing;
    let right = facing == 1;
    let other = if right { -1 } else { 1 };
    let (facing, angle) = match if right { g[p].angle + delta } else { g[p].angle - delta } {
        91 => (other, 89),
        -1 => (other, 0),
        angle => (facing, angle),
    };
    player_set_angle(g, p, facing, angle);
}

/// `player_set_angle` (3a16:135d)
pub fn player_set_angle(g: &mut Game, p: PlayerId, facing: i16, angle: i16) {
    let in_round = g.game.in_round;
    if in_round && g[p].facing != facing && g[p].turret_dx != 0 {
        let energy = std::mem::take(&mut g[p].shield_energy);
        erase_tank(g, p);
        g[p].facing = facing;
        g[p].shield_energy = energy;
        draw_tank(g, p, true, false);
    }
    g[p].facing = facing;
    g[p].angle = angle;
    if in_round {
        if g.gfxvars.cfg_sound {
            g.machine.sound(20);
        }
        if g.game.cfg_play_mode != PlayMode::Simultaneous {
            let text = format(g.exe.text(&at::LIT_05), &[g[g.game.current_player].angle.into()]);
            status_number(g, 3, 0, g.play.status_x[3], &text);
        }
    }
    if update_barrel(g, p) && in_round {
        let c = &g[g.game.current_player];
        let (x, y) = (c.facing * c.turret_dx + c.x, c.y + c.turret_dy);
        let (x2, y2, color) = (c.barrel_x, c.barrel_y, c.color + 4);
        draw_barrel_line(g, x, y, x2, y2, 0, color);
    }
    if in_round && g.gfxvars.cfg_sound {
        speaker_off(g);
    }
}

/// `player_set_guidance` (3a16:14e9)
pub fn player_set_guidance(g: &mut Game, p: PlayerId, item: i16) {
    if g[p].guidance == item {
        return;
    }
    g[p].guidance = item;
    if !g.game.auto_defense_panel && g.game.cfg_status_bar {
        status_draw_guidance(g, p);
    }
}

/// `player_use_guidance` (3a16:1530)
pub fn player_use_guidance(g: &mut Game, p: PlayerId) -> i16 {
    let (item, none) = (g[p].guidance, g.game.item_no_guidance);
    if item != none {
        if g[p].inventory[item] <= 0 {
            player_set_guidance(g, p, none);
        } else {
            g[p].inventory[item] -= 1;
        }
    }
    g[p].guidance
}

/// `player_use_magnet` (3a16:15a6)
pub fn player_use_magnet(g: &mut Game, p: PlayerId) {
    player_set_mag_charge(g, p, g[p].mag_charge - 1);
    g.game.shot_deflected = true;
    g.game.deflecting_player = Some(p);
}

/// `player_set_mag_charge` (3a16:15e3)
pub fn player_set_mag_charge(g: &mut Game, p: PlayerId, charge: i16) {
    g[p].mag_charge = charge.max(0);
}

/// `next_player` (3a16:1606)
pub fn next_player(g: &Game, cursor: &mut i16) -> Option<PlayerId> {
    let p = PlayerId(*cursor);
    (*cursor < g.game.cfg_maxplayers).then(|| {
        *cursor += 1;
        p
    })
}

/// `next_living_player` (3a16:1648)
pub fn next_living_player(g: &Game, cursor: &mut i16) -> Option<PlayerId> {
    std::iter::from_fn(|| next_player(g, cursor)).find(|p| g[*p].alive)
}

/// `player_type_name` (3a16:1715): a human with less than a tenth of the best score is only "Sentient?"
pub fn player_type_name(g: &Game, p: PlayerId, reveal: bool) -> Vec<u8> {
    let name = if g[p].computer_type == 0 {
        let mut best = BigInt::default();
        for q in (0..g.game.cfg_maxplayers).map(PlayerId) {
            let score = player_get_score(g, q);
            if score > best {
                best = score;
            }
        }
        let far_behind = player_get_score(g, p) < &best / &10.into();
        g.exe.pointed(if far_behind { &messages::G_MSG_SENTIENT_Q } else { &messages::G_MSG_SENTIENT })
    } else if g[p].type_hidden == HIDDEN && !reveal {
        g.exe.pointed(&messages::G_MSG_UNKNOWN)
    } else {
        g.computer.ai_types[g[p].computer_type - 1].name
    };
    name.to_vec()
}

/// `player_set_palette` (3a16:18d0)
pub fn player_set_palette(g: &mut Game) {
    for i in 0..10 {
        let (red, green, blue) = standard_color(g.exe, i);
        set_vga_color(g, i + 110, red, green, blue);
    }
}

/// `count_living_teams` (3a16:1915)
pub fn count_living_teams(g: &Game) -> i16 {
    let mut seen = Table::new(10);
    for p in (0..g.game.cfg_maxplayers).map(PlayerId).filter(|p| g[*p].alive) {
        seen[g[p].team] = true;
    }
    seen.iter().map(|s| i16::from(*s)).sum()
}

/// `is_enemy` (3a16:198d)
pub fn is_enemy(g: &Game, a: PlayerId, b: PlayerId) -> bool {
    let other_team = g[a].team != g[b].team;
    g[a].index != g[b].index
        && match g.game.cfg_team_mode {
            TeamMode::None => true,
            TeamMode::Standard | TeamMode::Corporate => other_team,
            TeamMode::Vicious => count_living_teams(g) == 1 || other_team,
        }
}

/// `contrast_check_pixel` (3a16:1a20)
pub fn contrast_check_pixel(g: &mut Game, x: i16, y: i16) {
    let c = g.get_pixel(x, y);
    if c < 80 {
        return;
    }
    let p = &g[g.game.current_player];
    let square = |(shown, own): (u8, i16)| (i16::from(shown) - own) * (i16::from(shown) - own);
    let distance: i16 = g.game.shadow_palette[c].into_iter().zip([p.red, p.green, p.blue]).map(square).sum();
    if distance <= 100 {
        g.player.contrast_count += 1;
    }
}

/// `adjust_tank_contrast` (3a16:1ad8): a darker tank in front of similar colours
pub fn adjust_tank_contrast(g: &mut Game) {
    let p = g.game.current_player;
    let (red, green, blue) = standard_color(g.exe, g[p].index);
    let changed = (g[p].red, g[p].green, g[p].blue) != (red, green, blue);
    (g[p].red, g[p].green, g[p].blue) = (red, green, blue);
    g.player.contrast_count = 0;
    walk_tank_outline(g, p, contrast_check_pixel);
    let similar = g.player.contrast_count > 15;
    if similar {
        (g[p].red, g[p].green, g[p].blue) = (red * 8 / 10, green * 8 / 10, blue * 8 / 10);
    }
    if similar != changed {
        set_all_player_palettes(g);
    }
}
