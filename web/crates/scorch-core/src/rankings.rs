//! `rankings.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::exe::addresses::rankings as at;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub rankings_show_teams: i16,
    pub player_ranking: Table<i16>,
    pub team_ranking: Table<i16>,
    pub rankings_dialogs: [Option<DialogId>; 2],
    pub rankings_close_time: i32,
    pub rankings_leader_color: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            rankings_show_teams: exe.get(&at::G_RANKINGS_SHOW_TEAMS),
            player_ranking: Table::new(10),
            team_ranking: Table::new(10),
            rankings_dialogs: [None; 2],
            rankings_close_time: 0,
            rankings_leader_color: 0,
        }
    }
}

/// `ranking_column_widths` (3cc4:000f): widest player and team name
pub fn ranking_column_widths(g: &mut Game) -> (i16, i16) {
    todo!()
}

/// `shuffle_ints` (3cc4:0128)
pub fn shuffle_ints(g: &mut Game, list: &mut [i16]) {
    todo!()
}

/// `sort_players_by_rank` (3cc4:0184): best player first; players with the same rank in random order
pub fn sort_players_by_rank(g: &mut Game, shuffle: bool) -> Vec<i16> {
    todo!()
}

/// `sort_teams_by_rank` (3cc4:02f2): teams without members come last. The search for the end of a tie compares
/// players, not teams.
pub fn sort_teams_by_rank(g: &mut Game) -> Vec<i16> {
    todo!()
}

/// `rankings_timeout` (3cc4:04d3)
pub fn rankings_timeout(g: &mut Game) -> bool {
    todo!()
}

/// `rankings_draw` (3cc4:0523)
pub fn rankings_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `rankings_switch_page` (3cc4:0927)
pub fn rankings_switch_page(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `show_rankings` (3cc4:0983)
pub fn show_rankings(g: &mut Game) {
    todo!()
}

/// `final_toggle_teams` (3cc4:131d)
pub fn final_toggle_teams(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `final_toggle_names` (3cc4:13dd): player names or computer types
pub fn final_toggle_names(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `final_choice_button` (3cc4:163b)
pub fn final_choice_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `final_rotate_palette` (3cc4:1666)
pub fn final_rotate_palette(g: &mut Game) -> bool {
    todo!()
}

/// `final_draw_background` (3cc4:1686): frames in the colour of the winner
pub fn final_draw_background(g: &mut Game, w: DialogId) {
    todo!()
}

/// `any_computer_players` (3cc4:189e)
pub fn any_computer_players(g: &mut Game) -> bool {
    todo!()
}

/// `final_players_shown` (3cc4:18cf)
pub fn final_players_shown(g: &mut Game) -> bool {
    todo!()
}

/// `show_final_scoring` (3cc4:18ef)
pub fn show_final_scoring(g: &mut Game, w: DialogId, p: PlayerId, y: i16) {
    todo!()
}
