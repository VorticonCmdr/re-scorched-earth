//! `teams.cpp`.

use crate::bigint::BigInt;
use crate::choices::{Scoring, TeamMode};
use crate::dialog::{
    DialogId, Outcome, dialog_add_button, dialog_add_click_area, dialog_add_key, dialog_add_label, dialog_center,
    dialog_center_widget, dialog_close_action, dialog_create, dialog_destroy, dialog_fit_size, dialog_ok, dialog_run,
    dialog_update_enabled,
};
use crate::draw3d::{draw_groove, draw_sunken_frame};
use crate::drawtank::draw_tank_at;
use crate::exe::Exe;
use crate::exe::addresses::messages::{G_MSG_CONFIGURE_TEAMS, G_MSG_OK};
use crate::exe::addresses::teams as at;
use crate::exe::{At, Text};
use crate::firewall::assert_failed;
use crate::font::{draw_text, text_width};
use crate::platform::printf::format;
use crate::player::{PlayerId, trimmed};
use crate::speaker::beep;
use crate::state::Game;
use crate::table::Table;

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

/// The team of a player; one that does not exist is reported.
fn team_of(g: &mut Game, i: i16, file: &At<Text>, line: i32) -> i16 {
    let team = g.game.players[i].team;
    if !(0..10).contains(&team) {
        assert_failed(g, file, line);
    }
    team
}

/// `teams_valid` (4a4c:0008): two or more teams, or one team in Vicious mode
pub fn teams_valid(g: &mut Game) -> bool {
    let mut count = Table::<i16>::new(10);
    for i in 0..g.game.cfg_maxplayers {
        count[team_of(g, i, &at::LIT_00, 30)] += 1;
    }
    let teams: Vec<i16> = (0..g.game.cfg_maxplayers).filter(|i| count[*i] != 0).collect();
    let Some(last) = teams.last() else {
        assert_failed(g, &at::LIT_01, 41);
        return false;
    };
    g.game.teams[*last].kind == TeamMode::Vicious.to_int() || teams.len() > 1
}

/// `team_init` (4a4c:00d7)
pub fn team_init(g: &mut Game, t: TeamId) {
    let mode = g.game.cfg_team_mode;
    let cash = if mode == TeamMode::Corporate { g.game.cfg_initial_cash } else { 0 };
    let team = &mut g[t];
    team.rounds = 0;
    team.score = BigInt::default();
    team.interest = BigInt::default();
    team.kind = mode.to_int();
    team.cash = cash.into();
}

/// `init_teams` (4a4c:0152)
pub fn init_teams(g: &mut Game) {
    for i in 0..g.game.cfg_maxplayers {
        g.game.players[i].team = i;
        team_init(g, TeamId(i));
    }
}

/// `count_team_members` (4a4c:018c)
pub fn count_team_members(g: &mut Game) {
    let count = g.game.cfg_maxplayers;
    for i in 0..count {
        g.game.teams[i].members = 0;
    }
    for i in 0..count {
        let team = team_of(g, i, &at::LIT_02, 83);
        g.game.teams[team].members += 1;
    }
    g.game.team_count = (0..count).map(|i| i16::from(g.game.teams[i].members != 0)).sum();
}

/// The tank of a player in the row and the column of its team.
fn draw_in_grid(g: &mut Game, p: PlayerId) {
    let (row, team, s) = (p.index(), g[p].team, &g.teams);
    let (x, y) = (team * s.grid_column + s.grid_x + s.grid_cell / 2, row * s.grid_row + s.grid_y + 10);
    let facing = if team < g.game.cfg_maxplayers / 2 { 1 } else { -1 };
    draw_tank_at(g, p, x, y, facing, 30);
}

/// Moves a player to another team, on the screen too.
fn change_team(g: &mut Game, w: DialogId, p: PlayerId, team: i16) {
    let s = &g.teams;
    let (x, y) = (g[p].team * s.grid_column + s.grid_x, p.index() * s.grid_row + s.grid_y);
    g.fill_rect(x + 1, y + 1, x + s.grid_cell - 1, y + 11, g.gfxvars.color_panel);
    g[p].team = team;
    draw_in_grid(g, p);
    dialog_update_enabled(g, w);
}

/// `teams_dialog_draw` (4a4c:0221)
pub fn teams_dialog_draw(g: &mut Game, w: DialogId) {
    let (x1, x2, top) = (g[w].x1, g[w].x2, g[w].y1);
    let title = (g.widget(w, 0).y1, g.widget(w, 0).y2);
    let y = top + title.0 - 5;
    g.hline(x1 + 5, x2 - 5, top + title.1 + 2, g.gfxvars.color_light_edge);
    g.hline(x1 + 5, x2 - 5, top + title.1 + 3, g.gfxvars.color_dark_edge);
    let count = g.game.cfg_maxplayers;
    let (grid_x, column, cell) = (g.teams.grid_x, g.teams.grid_column, g.teams.grid_cell);
    for i in 0..count {
        let row = i * g.teams.grid_row + g.teams.grid_y;
        draw_sunken_frame(g, grid_x, row, (count - 1) * column + grid_x + cell, row + 12);
        for j in 1..count {
            draw_groove(g, j * column + grid_x - 2, row + 2, row + 10);
        }
        draw_in_grid(g, PlayerId::new(i));
    }
    for i in 0..count {
        let text = format(g.exe.text(&at::LIT_03), &[(i + 1).into()]);
        let x = (column - text_width(g, &text)) / 2;
        draw_text(g, i * column + grid_x + x, y + 20, &text);
    }
}

/// `teams_grid_click` (4a4c:03ff)
pub fn teams_grid_click(g: &mut Game, w: DialogId, x: i16, y: i16) -> Outcome {
    beep(g, 200, 40);
    let s = &g.teams;
    let row = (g[w].y1 + (y - s.grid_y)) / s.grid_row;
    let column = (x - s.grid_x + g[w].x1) / s.grid_column;
    let grid = 0..g.game.cfg_maxplayers;
    if grid.contains(&row) && grid.contains(&column) {
        change_team(g, w, PlayerId::new(row), column);
    }
    Outcome::Stay
}

/// `teams_next_key` (4a4c:053e)
pub fn teams_next_key(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    let p = PlayerId::new(g.widget(w, i).value + 10);
    let team = g[p].team + 1;
    change_team(g, w, p, if team >= g.game.cfg_maxplayers { 0 } else { team });
    Outcome::Stay
}

/// `configure_teams_dialog` (4a4c:0646)
pub fn configure_teams_dialog(g: &mut Game) {
    let count = g.game.cfg_maxplayers;
    for i in 0..count {
        let name = format(g.exe.text(&at::LIT_04), &[(i + 1).into()]);
        g.game.text_buffer.clone_from(&name);
        team_set_name(g, TeamId(i), &name);
    }
    let w = dialog_create(g, 0, 0, 0, 0);
    g[w].f0c = true;
    dialog_add_label(g, w, 0, 5, g.exe.pointed(&G_MSG_CONFIGURE_TEAMS), Some(dialog_ok));
    g[w].on_draw = Some(teams_dialog_draw);
    let low = g.gfxvars.screen_bottom < 220;
    (g.teams.grid_row, g.teams.grid_top) = if low && count > 6 { (14, 22) } else { (15, 24) };
    let row = |g: &Game, i: i16| i * g.teams.grid_row + g.teams.grid_top;
    for i in 0..count {
        let name = g.game.players[i].name.clone();
        dialog_add_label(g, w, 10, row(g, i + 1), &name, Some(dialog_ok));
    }
    for (i, key) in (0..count).zip(*b"1234567890") {
        dialog_add_key(g, w, key.into(), Some(dialog_ok), i - 10, teams_next_key);
    }
    let y = row(g, count + 1) + 5;
    let ok = g.exe.pointed(&G_MSG_OK);
    let button = dialog_add_button(g, w, 10, y, -1, -1, ok, Some(teams_valid), 0, dialog_close_action);
    for key in *b" \r" {
        dialog_add_key(g, w, key.into(), Some(teams_valid), button, dialog_close_action);
    }
    let right = (1..=count).map(|i| g.widget(w, i).x2).max().unwrap_or_default();
    g.teams.grid_x = right + 12;
    g.teams.grid_y = g.widget(w, 1).y1;
    g.teams.grid_cell = 15;
    g.teams.grid_column = 20;
    let s = &g.teams;
    let (x, y, x2, y2) = (s.grid_x, s.grid_y, count * s.grid_column + s.grid_x, count * s.grid_row + s.grid_y);
    dialog_add_click_area(g, w, x, y, x2, y2, teams_grid_click);
    dialog_fit_size(g, w, if low && count > 9 { 3 } else { 10 });
    dialog_center_widget(g, w, 0);
    dialog_center_widget(g, w, button);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    g.teams.grid_x += g[w].x1;
    g.teams.grid_y += g[w].y1;
    dialog_run(g, w, true);
    dialog_destroy(g, w);
    count_team_members(g);
}

// team_construct (4a4c:0961) and team_destruct (4a4c:09e2): `Team::default()` and dropping it.
// team_save (4a4c:0a6e) and team_load (4a4c:0b2b) have no caller: teams are not in a saved game.

/// `team_get_score` (4a4c:0c02)
pub fn team_get_score(g: &Game, t: TeamId) -> BigInt {
    g[t].score.clone()
}

// team_is_vicious (4a4c:0c54) and team_is_corporate (4a4c:0c88) have no caller.

/// `team_set_name` (4a4c:0cbc)
pub fn team_set_name(g: &mut Game, t: TeamId, s: &[u8]) {
    g[t].name = trimmed(s).unwrap_or_else(|| g.exe.text(&at::LIT_07)).to_vec();
}

/// `team_compare_rank` (4a4c:0de6)
pub fn team_compare_rank(g: &Game, a: TeamId, b: TeamId) -> i16 {
    if g.game.cfg_scoring != Scoring::Greedy && g[a].rounds != g[b].rounds {
        return g[a].rounds - g[b].rounds;
    }
    let difference = &team_get_score(g, a) - &team_get_score(g, b);
    if difference < BigInt::default() { -1 } else { 1 }
}

// teleport_player (4a4c:0f3f) has no caller, and only it uses column_is_free (4a4c:0ee9) and teleport_tank_to
// (4a4c:0fbf): the teleporter was never finished.
