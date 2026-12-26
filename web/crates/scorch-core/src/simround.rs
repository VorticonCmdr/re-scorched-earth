//! `simround.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::simround as at;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub simul_computer_turn: i16,
    pub simul_computers: Table<i16>,
    pub simul_computer_count: i16,
    pub held_keys: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            simul_computer_turn: exe.get(&at::G_SIMUL_COMPUTER_TURN),
            simul_computers: Table::new(10),
            simul_computer_count: 0,
            held_keys: Table::new(11),
        }
    }
}

/// `play_round_simultaneous`: 03d6 (forward)
pub fn play_round_simultaneous(g: &mut Game) {
    todo!()
}

/// `simultaneous_poll_players` (4249:01ee): run the action bound to the key each living human currently holds down.
pub fn simultaneous_poll_players(g: &mut Game) {
    todo!()
}

/// `flash_player_colour` (4249:0255): briefly flash a player's palette colour (0 black, 1 white, else the inverted
/// colour) then restore it.
pub fn flash_player_colour(g: &mut Game, i: i16, mode: i16) {
    todo!()
}

/// `simultaneous_player_action` (4249:02fe): run one action for a player's key: 0/1 turn the barrel, 2/3 power
/// +2/-2, 4 fire (if no shot is airborne), 5 next weapon.
pub fn simultaneous_player_action(g: &mut Game, player: i16, key: i16) {
    todo!()
}

/// `simultaneous_computer_step` (4249:03d6): advance one living computer player's aim/power toward its chosen
/// target, then fire when lined up. (The power-adjust step has a historical bug: it moves by a fixed +/-15 in a
/// direction keyed off a -15 threshold, so power can step away from the goal.)
pub fn simultaneous_computer_step(g: &mut Game) {
    todo!()
}

/// `draw_small_bar` (4249:05f2): a 6-wide bar 0..10 pixels tall; the empty part is filled with the background
/// colour and the used part with `color`.
pub fn draw_small_bar(g: &mut Game, x: i16, y: i16, value: i16, color: i16) {
    todo!()
}

/// `status_draw_power_bar` (4249:0662): simultaneous mode -- power / 100 as a bar.
pub fn status_draw_power_bar(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `status_draw_shield_bar` (4249:06b4): shield percent / 10.
pub fn status_draw_shield_bar(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `status_draw_health_bar` (4249:070f): health * 10 / full health.
pub fn status_draw_health_bar(g: &mut Game, p: PlayerId) {
    todo!()
}
