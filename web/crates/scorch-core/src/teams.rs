//! `teams.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::bigint::BigInt;
use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::platform::files::File;
use crate::player::PlayerId;
use crate::state::Game;

/// One of the ten teams (C: a `Team *`).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct TeamId(i16);

impl TeamId {
    #[must_use]
    pub const fn new(i: i16) -> Self {
        Self(i)
    }

    /// The place in `g.game.teams`
    #[must_use]
    pub const fn index(self) -> i16 {
        self.0
    }
}

impl std::ops::Index<TeamId> for Game {
    type Output = Team;

    fn index(&self, t: TeamId) -> &Team {
        &self.game.teams[t.0]
    }
}

impl std::ops::IndexMut<TeamId> for Game {
    fn index_mut(&mut self, t: TeamId) -> &mut Team {
        &mut self.game.teams[t.0]
    }
}

/// `Team` in `player.h`
#[derive(Clone, Debug, Default)]
pub struct Team {
    pub members: i16,
    /// 2 = Corporate, 3 = Vicious
    pub kind: i16,
    pub rounds: i16,
    pub name: Vec<u8>,
    pub score: BigInt,
    pub cash: BigInt,
    pub interest: BigInt,
}

pub struct State {
    pub grid_x: i16,
    pub grid_y: i16,
    pub grid_column: i16,
    pub grid_cell: i16,
    pub grid_row: i16,
    pub grid_top: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { grid_x: 0, grid_y: 0, grid_column: 0, grid_cell: 0, grid_row: 0, grid_top: 0 }
    }
}

/// `teams_valid` (4a4c:0008): two or more teams, or one team in Vicious mode
pub fn teams_valid(g: &mut Game) -> bool {
    todo!()
}

/// `team_init` (4a4c:00d7)
pub fn team_init(g: &mut Game, t: TeamId) {
    todo!()
}

/// `init_teams` (4a4c:0152)
pub fn init_teams(g: &mut Game) {
    todo!()
}

/// `count_team_members` (4a4c:018c)
pub fn count_team_members(g: &mut Game) {
    todo!()
}

/// `teams_dialog_draw` (4a4c:0221)
pub fn teams_dialog_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `teams_grid_click` (4a4c:03ff)
pub fn teams_grid_click(g: &mut Game, w: DialogId, x: i16, y: i16) -> Outcome {
    todo!()
}

/// `teams_next_key` (4a4c:053e)
pub fn teams_next_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `configure_teams_dialog` (4a4c:0646)
pub fn configure_teams_dialog(g: &mut Game) {
    todo!()
}

// class: CXXConstructorDecl team_construct 4a4c:0961 [] -> void

// class: CXXDestructorDecl team_destruct 4a4c:09e2 [] -> void

/// `team_save` (4a4c:0a6e): unused
pub fn team_save(g: &mut Game, t: TeamId, f: &mut File) {
    todo!()
}

/// `team_load` (4a4c:0b2b): unused
pub fn team_load(g: &mut Game, t: TeamId, f: &mut File) {
    todo!()
}

/// `team_get_score` (4a4c:0c02)
pub fn team_get_score(g: &mut Game, t: TeamId) -> BigInt {
    todo!()
}

/// `team_is_vicious` (4a4c:0c54): unused
pub fn team_is_vicious(g: &mut Game, t: TeamId) {
    todo!()
}

/// `team_is_corporate` (4a4c:0c88): unused
pub fn team_is_corporate(g: &mut Game, t: TeamId) {
    todo!()
}

/// `team_set_name` (4a4c:0cbc)
pub fn team_set_name(g: &mut Game, t: TeamId, s: &[u8]) {
    todo!()
}

/// `team_compare_rank` (4a4c:0de6)
pub fn team_compare_rank(g: &mut Game, a: TeamId, b: TeamId) -> i16 {
    todo!()
}

/// `column_is_free` (4a4c:0ee9)
pub fn column_is_free(g: &mut Game, x: i16) -> bool {
    todo!()
}

/// `teleport_player` (4a4c:0f3f): unused
pub fn teleport_player(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `teleport_tank_to` (4a4c:0fbf)
pub fn teleport_tank_to(g: &mut Game, x: i16) {
    todo!()
}
