//! `player.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::bigint::BigInt;
use crate::exe::Exe;
use crate::exe::addresses::player as at;
use crate::platform::files::File;
use crate::state::Game;
use crate::table::Table;

/// One of the ten players (C: a `Player *`).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct PlayerId(i16);

impl PlayerId {
    /// C: a null pointer in `g_current_player`, between the turns. As an index it stops the program.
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
    pub type_hidden: bool,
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

pub struct State {
    pub contrast_count: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { contrast_count: exe.get(&at::G_CONTRAST_COUNT) }
    }
}

// class: CXXConstructorDecl player_construct 3a16:0005 [] -> void

// class: CXXDestructorDecl player_destruct 3a16:00a3 [] -> void

// class: CXXMethodDecl player_assign 3a16:0146 [('src', 'const Player &')] -> Player &

/// `player_start_round` (3a16:0245)
pub fn player_start_round(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `player_init` (3a16:0320)
pub fn player_init(g: &mut Game, p: PlayerId, index: i16) {
    todo!()
}

/// `player_save` (3a16:04bf)
pub fn player_save(g: &mut Game, p: PlayerId, f: &mut File) {
    todo!()
}

/// `player_load` (3a16:05a2)
pub fn player_load(g: &mut Game, p: PlayerId, f: &mut File) {
    todo!()
}

/// `tank_can_move` (3a16:06be)
pub fn tank_can_move(g: &mut Game, p: PlayerId) -> bool {
    todo!()
}

/// `player_fuel` (3a16:06e9)
pub fn player_fuel(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `player_use_fuel` (3a16:0718)
pub fn player_use_fuel(g: &mut Game, p: PlayerId, amount: i16) {
    todo!()
}

/// `player_get_score` (3a16:0819): Greedy counts money and unused items
pub fn player_get_score(g: &mut Game, p: PlayerId) -> BigInt {
    todo!()
}

/// `player_set_name` (3a16:09bf)
pub fn player_set_name(g: &mut Game, p: PlayerId, name: &[u8]) {
    todo!()
}

/// `player_change_power` (3a16:0abe)
pub fn player_change_power(g: &mut Game, p: PlayerId, delta: i16) {
    todo!()
}

/// `player_update_max_power` (3a16:0b03)
pub fn player_update_max_power(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `player_set_power` (3a16:0b6e)
pub fn player_set_power(g: &mut Game, p: PlayerId, power: i16) {
    todo!()
}

/// `player_compare_rank` (3a16:0c71)
pub fn player_compare_rank(g: &mut Game, a: PlayerId, b: PlayerId) -> i16 {
    todo!()
}

/// `player_draw_max_power` (3a16:0d78): a damaged tank gets darker
pub fn player_draw_max_power(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `tank_falls_dead` (3a16:0f44): killed by a fall
pub fn tank_falls_dead(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `player_damage` (3a16:0fe8): a negative amount heals
pub fn player_damage(g: &mut Game, p: PlayerId, amount: i16, by_shot: bool) {
    todo!()
}

/// `player_get_mag_charge` (3a16:11f6)
pub fn player_get_mag_charge(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `player_shield_percent` (3a16:121f)
pub fn player_shield_percent(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `player_turn_barrel` (3a16:12e0)
pub fn player_turn_barrel(g: &mut Game, p: PlayerId, delta: i16) {
    todo!()
}

/// `player_set_angle` (3a16:135d)
pub fn player_set_angle(g: &mut Game, p: PlayerId, facing: i16, angle: i16) {
    todo!()
}

/// `player_set_guidance` (3a16:14e9)
pub fn player_set_guidance(g: &mut Game, p: PlayerId, item: i16) {
    todo!()
}

/// `player_use_guidance` (3a16:1530)
pub fn player_use_guidance(g: &mut Game, p: PlayerId) -> i16 {
    todo!()
}

/// `player_use_magnet` (3a16:15a6)
pub fn player_use_magnet(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `player_set_mag_charge` (3a16:15e3)
pub fn player_set_mag_charge(g: &mut Game, p: PlayerId, charge: i16) {
    todo!()
}

/// `next_player` (3a16:1606)
pub fn next_player(g: &mut Game, cursor: &mut i16) -> Option<PlayerId> {
    todo!()
}

/// `next_living_player` (3a16:1648)
pub fn next_living_player(g: &mut Game, cursor: &mut i16) -> Option<PlayerId> {
    todo!()
}

/// `player_type_name` (3a16:1715): a human with less than a tenth of the best score is only "Sentient?"
pub fn player_type_name(g: &mut Game, p: PlayerId, reveal: bool) -> Vec<u8> {
    todo!()
}

/// `player_set_palette` (3a16:18d0)
pub fn player_set_palette(g: &mut Game) {
    todo!()
}

/// `count_living_teams` (3a16:1915)
pub fn count_living_teams(g: &mut Game) -> i16 {
    todo!()
}

/// `is_enemy` (3a16:198d)
pub fn is_enemy(g: &mut Game, a: PlayerId, b: PlayerId) -> bool {
    todo!()
}

/// `contrast_check_pixel` (3a16:1a20)
pub fn contrast_check_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `adjust_tank_contrast` (3a16:1ad8): a darker tank in front of similar colours
pub fn adjust_tank_contrast(g: &mut Game) {
    todo!()
}
