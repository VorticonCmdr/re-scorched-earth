//! The rankings between the rounds and the final screen (`rankings.cpp`, segment 3cc4).

use crate::choices::{PlayMode, TeamMode};
use crate::dialog::{
    DialogId, Enabled, Outcome, dialog_add_button, dialog_add_key, dialog_add_label, dialog_center,
    dialog_center_widget, dialog_close_action, dialog_copy_rect, dialog_create, dialog_destroy, dialog_fit_size,
    dialog_ok, dialog_redraw_parts, dialog_run, dialog_spread_widgets, dialog_switch_to_redraw, dialog_update_enabled,
    label_hotkey,
};
use crate::draw3d::draw_sunken_frame;
use crate::environment::draw_field_frame;
use crate::exe::Exe;
use crate::exe::addresses::game::G_STATUS_Y;
use crate::exe::addresses::messages as msg;
use crate::exe::addresses::rankings as at;
use crate::font::{draw_text, draw_title_text, text_width};
use crate::initgfx::set_draw_color;
use crate::inventory::draw_frame;
use crate::palette::palette_rotate;
use crate::platform::num::{index, int};
use crate::player::{PlayerId, player_compare_rank, player_get_score, player_type_name};
use crate::playersetup::{set_all_player_palettes, set_setup_background_palette};
use crate::screenwipe::screen_wipe;
use crate::shop::{print_rounds_left, run_shopping_phase};
use crate::sky::black_sky_show;
use crate::state::Game;
use crate::strutil::{print, print_dollars};
use crate::table::Table;
use crate::teams::{TeamId, team_compare_rank, team_get_score};

pub struct State {
    pub rankings_show_teams: i16,
    pub player_ranking: Table<i16>,
    pub team_ranking: Table<i16>,
    pub rankings_dialogs: [Option<DialogId>; 2],
    pub rankings_close_time: i32,
    /// -1: more than one leader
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

fn last_round(g: &Game) -> bool {
    g.game.round == g.game.cfg_maxrounds
}

fn has_teams(g: &Game) -> bool {
    g.game.cfg_team_mode != TeamMode::None
}

/// `ranking_column_widths` (3cc4:000f): widest player and team name
#[must_use]
pub fn ranking_column_widths(g: &Game) -> (i16, i16) {
    let players = || (0..g.game.cfg_maxplayers).map(PlayerId::new);
    let mut name = players().map(|p| text_width(g, &g[p].name)).max().unwrap_or_default();
    if last_round(g) {
        // the original leaves out the first player
        name = players().skip(1).map(|p| text_width(g, &player_type_name(g, p, true))).fold(name, i16::max);
    }
    if !has_teams(g) {
        return (name, 0);
    }
    let team = players().map(|p| text_width(g, &g[TeamId::new(g[p].team)].name)).max().unwrap_or_default();
    (name.max(text_width(g, g.exe.text(&at::LIT_00))), team)
}

/// `shuffle_ints` (3cc4:0128)
pub fn shuffle_ints(g: &mut Game, list: &mut [i16]) {
    let count = list.len();
    for i in 0..count.saturating_sub(1) {
        let j = g.random.random_below(int(count - i));
        list.swap(i, i + index(j));
    }
}

/// Puts players or teams with the same rank in random order. Only players are compared, in the original too.
fn shuffle_ties(g: &mut Game, order: &mut [i16], tie: impl Fn(&Game, i16, i16) -> bool, stop: impl Fn(i16) -> bool) {
    let same_rank = |g: &Game, a: i16, b: i16| player_compare_rank(g, PlayerId::new(a), PlayerId::new(b)) == 0;
    let end = order.len() - 1;
    let mut i = 0;
    while i < end && !stop(order[i]) {
        if tie(g, order[i], order[i + 1]) {
            let first = i;
            while i < end && same_rank(g, order[i], order[i + 1]) {
                i += 1;
            }
            let last = if i == end { i } else { i + 1 };
            shuffle_ints(g, &mut order[first..=last]);
        }
        i += 1;
    }
}

/// `sort_players_by_rank` (3cc4:0184): best player first; players with the same rank in random order
pub fn sort_players_by_rank(g: &mut Game, shuffle: bool) -> Vec<i16> {
    let compare = |g: &Game, a: i16, b: i16| player_compare_rank(g, PlayerId::new(a), PlayerId::new(b));
    let mut left: Vec<i16> = (0..g.game.cfg_maxplayers).collect();
    let mut order = Vec::new();
    while let Some(best) = left.iter().copied().reduce(|best, i| if compare(g, best, i) < 0 { i } else { best }) {
        order.push(best);
        left.retain(|i| *i != best);
    }
    if shuffle {
        shuffle_ties(g, &mut order, |g, a, b| compare(g, a, b) == 0, |_| false);
    }
    order
}

/// `sort_teams_by_rank` (3cc4:02f2): teams without members come last. The search for the end of a tie compares
/// players, not teams.
pub fn sort_teams_by_rank(g: &mut Game) -> Vec<i16> {
    let compare = |g: &Game, a: i16, b: i16| team_compare_rank(g, TeamId::new(a), TeamId::new(b));
    let count = g.game.cfg_maxplayers;
    let has_members: Vec<bool> =
        (0..count).map(|t| g.game.players.iter().take(index(count)).any(|p| p.team == t)).collect();
    // A team is found to be empty only when it is compared with one before it, so the first team never is.
    let mut empty = vec![false; index(count)];
    let mut left: Vec<i16> = (0..count).collect();
    let mut order = Vec::new();
    while let Some((first, others)) = left.split_first() {
        let mut best = *first;
        for i in others {
            if !has_members[index(*i)] {
                empty[index(*i)] = true;
            } else if compare(g, best, *i) < 0 {
                best = *i;
            }
        }
        order.push(best);
        left.retain(|i| *i != best);
    }
    shuffle_ties(g, &mut order, |g, a, b| compare(g, a, b) == 0, |t| empty[index(t)]);
    order
}

/// `rankings_timeout` (3cc4:04d3)
pub fn rankings_timeout(g: &mut Game) -> bool {
    g.machine.time() > g.rankings.rankings_close_time
}

const fn row_height(g: &Game) -> i16 {
    if g.gfxvars.screen_bottom < 220 { 11 } else { 13 }
}

/// Where a row is in the window
fn row_y(g: &Game, i: i16) -> i16 {
    row_height(g) * i + if last_round(g) { 33 } else { 25 }
}

/// `rankings_draw` (3cc4:0523)
pub fn rankings_draw(g: &mut Game, w: DialogId) {
    let (x1, x2, y1) = (g[w].x1, g[w].x2, g[w].y1);
    let title = g.widget(w, 0);
    let (top, line) = (y1 + title.y1 - 5, y1 + title.y2);
    if last_round(g) {
        let buttons = g.widget(w, int(g[w].widgets.len()) - 1).y1;
        g.fill_rect(x1 + 4, y1 + 33, x2 - 4, y1 + buttons - 1, g.gfxvars.color_grey45);
    } else {
        let side = (x2 - x1 - 8 - text_width(g, &title.label)) >> 1;
        g.hline(x1 + 5, x2 - 5, line + 2, g.gfxvars.color_light_edge);
        g.hline(x1 + 5, x2 - 5, line + 3, g.gfxvars.color_dark_edge);
        let color = g.rankings.rankings_leader_color;
        if color != -1 && g.rankings.rankings_show_teams == 0 {
            g.fill_rect(x1 + 4, top + 5, x1 + side, top + 16, color);
            g.fill_rect(x2 - side, top + 5, x2 - 4, top + 16, color);
        }
        draw_sunken_frame(g, x1 + 4, top + 5, x1 + side, top + 16);
        draw_sunken_frame(g, x2 - side, top + 5, x2 - 4, top + 16);
    }
    if g.rankings.rankings_show_teams == 1 {
        draw_teams(g, x1 + 10, y1);
    }
}

fn draw_teams(g: &mut Game, x: i16, top: i16) {
    let (name_width, team_width) = ranking_column_widths(g);
    let tanks_x = x + team_width + 30;
    let rounds_x = tanks_x + name_width + 10;
    let mut rank = 1;
    for i in 0..g.game.cfg_maxplayers {
        let t = TeamId::new(g.rankings.team_ranking[i]);
        if g[t].members == 0 {
            continue;
        }
        let y = row_y(g, i) + top;
        if i > 0 && team_compare_rank(g, t, TeamId::new(g.rankings.team_ranking[i - 1])) != 0 {
            rank = i + 1;
        }
        let text = print(g, g.exe.text(&at::LIT_01), &[rank.into()]);
        draw_text(g, x, y, &text);
        let name = g[t].name.clone();
        draw_text(g, x + 20, y, &name);
        let members = g[t].members;
        let plural = g.exe.text(if members == 1 { &at::LIT_03 } else { &at::LIT_04 });
        let text = print(g, g.exe.text(&at::LIT_02), &[members.into(), plural.into()]);
        draw_text(g, tanks_x, y, &text);
        let text = print(g, g.exe.text(&at::LIT_05), &[g[t].rounds.into()]);
        draw_text(g, rounds_x, y, &text);
        let text = print_dollars(g, &team_get_score(g, t));
        draw_text(g, rounds_x + 25, y, &text);
    }
}

/// One of the two windows: players or teams
fn page(g: &Game, i: i16) -> DialogId {
    g.rankings.rankings_dialogs[index(i)].expect("the rankings are open")
}

/// `rankings_switch_page` (3cc4:0927)
pub fn rankings_switch_page(g: &mut Game, _w: DialogId, _i: i16) -> Outcome {
    g.rankings.rankings_show_teams = i16::from(g.rankings.rankings_show_teams != 1);
    dialog_switch_to_redraw(g, page(g, g.rankings.rankings_show_teams));
    Outcome::Stay
}

/// The winner in the status line
fn show_winner(g: &mut Game) {
    let y = g.exe.get(&G_STATUS_Y);
    let (x, right) = (g.play.status_x[4], g.play.status_x[5] - 1);
    g.fill_rect(x, y, right, y + 11, g.gfxvars.color_panel);
    let winner = (0..g.game.cfg_maxplayers).map(PlayerId::new).rfind(|p| g[*p].alive);
    let (color, text) = match winner {
        _ if g.game.mass_kill => (g.gfxvars.color_text, g.exe.pointed(&msg::G_MSG_MASS_KILL).to_vec()),
        None => (g.gfxvars.color_text, g.exe.pointed(&msg::G_MSG_NO_WINNER).to_vec()),
        Some(p) if has_teams(g) => (g.gfxvars.color_text, g[TeamId::new(g[p].team)].name.clone()),
        Some(p) => (g[p].color, g[p].name.clone()),
    };
    set_draw_color(g, color);
    draw_text(g, x, y, &text);
}

/// `show_rankings` (3cc4:0983)
pub fn show_rankings(g: &mut Game) {
    black_sky_show(g, true);
    if g.game.cfg_play_mode != PlayMode::Simultaneous {
        show_winner(g);
    }
    let teams = has_teams(g);
    let no_humans = (0..g.game.cfg_maxplayers).all(|i| g.game.players[i].computer_type != 0);
    set_all_player_palettes(g);
    let order = sort_players_by_rank(g, false);
    g.rankings.player_ranking.as_mut_slice()[..order.len()].copy_from_slice(&order);
    if teams {
        let order = sort_teams_by_rank(g);
        g.rankings.team_ranking.as_mut_slice()[..order.len()].copy_from_slice(&order);
    }
    let ok: Option<Enabled> = Some(dialog_ok);
    let w = dialog_create(g, 0, 0, 0, 0);
    g[w].f0c = true;
    let title = match (last_round(g), teams) {
        (true, _) => g.exe.text(&at::LIT_06),
        (false, false) => g.exe.pointed(&msg::G_MSG_RANKINGS),
        (false, true) => g.exe.text(&at::LIT_08),
    };
    let title = dialog_add_label(g, w, 0, 5, title, ok);
    g[w].on_draw = Some(rankings_draw);
    add_players(g, w);
    let x = 10;
    let below = row_y(g, g.game.cfg_maxplayers - 1) + row_height(g);
    if last_round(g) {
        show_final_scoring(g, w, PlayerId::new(order[0]), below + 5);
        return;
    }
    let mut text = print_rounds_left(g);
    text.extend_from_slice(g.exe.text(&at::LIT_11));
    g.game.text_buffer.clone_from(&text);
    let rounds = dialog_add_label(g, w, x, below, &text, ok);
    let y = below + row_height(g) + 5;
    let go = g.exe.pointed(&msg::G_MSG_GO);
    let close = dialog_add_button(g, w, 10, y, -1, -1, go, ok, 0, dialog_close_action);
    let mut switch = 0;
    if teams {
        switch = dialog_add_button(g, w, 5, y, -1, -1, g.exe.text(&at::LIT_12), ok, 0, rankings_switch_page);
        dialog_add_key(g, w, 9, ok, switch, rankings_switch_page);
    }
    dialog_add_key(g, w, b' '.into(), ok, close, dialog_close_action);
    dialog_add_key(g, w, 13, ok, close, dialog_close_action);
    dialog_fit_size(g, w, 10);
    dialog_center_widget(g, w, 0);
    dialog_center_widget(g, w, rounds);
    if teams {
        dialog_spread_widgets(g, w, &[switch, close]);
    } else {
        dialog_center_widget(g, w, close);
    }
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    g.rankings.rankings_dialogs[0] = Some(w);
    let team_page = teams.then(|| create_team_page(g, w, [title, rounds, switch, close]));
    if !teams {
        g.rankings.rankings_show_teams = 0;
    }
    if no_humans {
        g.rankings.rankings_close_time = g.machine.time() + 2;
        for w in [Some(w), team_page].into_iter().flatten() {
            g[w].on_idle = Some(rankings_timeout);
        }
    }
    dialog_run(g, page(g, g.rankings.rankings_show_teams), false);
    dialog_destroy(g, w);
    if let Some(w) = team_page {
        dialog_destroy(g, w);
    }
    let s = &g.gfxvars;
    let (x1, y1, x2, y2) = (s.field_left, s.field_top, s.field_right, s.field_bottom);
    screen_wipe(g, x1, y1, x2, y2);
    draw_field_frame(g);
    run_shopping_phase(g, &order);
}

/// The table of the players, 4 labels for each and one more with teams
fn add_players(g: &mut Game, w: DialogId) {
    let (name_width, team_width) = ranking_column_widths(g);
    let team_x = 10 + name_width + 30;
    let rounds_x = if team_width > 0 { team_x + team_width + 10 } else { team_x };
    let ok: Option<Enabled> = Some(dialog_ok);
    let mut rank = 1;
    for i in 0..g.game.cfg_maxplayers {
        let y = row_y(g, i);
        let p = PlayerId::new(g.rankings.player_ranking[i]);
        if i > 0 && player_compare_rank(g, p, PlayerId::new(g.rankings.player_ranking[i - 1])) != 0 {
            rank = i + 1;
        }
        if i == 0 {
            g.rankings.rankings_leader_color = g[p].color;
        }
        if i == 1 && rank == 1 {
            g.rankings.rankings_leader_color = -1;
        }
        let text = print(g, g.exe.text(&at::LIT_09), &[rank.into()]);
        dialog_add_label(g, w, 10, y, &text, ok);
        let name = g[p].name.clone();
        dialog_add_label(g, w, 30, y, &name, ok);
        if has_teams(g) {
            let name = g[TeamId::new(g[p].team)].name.clone();
            dialog_add_label(g, w, team_x, y, &name, ok);
        }
        let text = print(g, g.exe.text(&at::LIT_10), &[g[p].rounds_won.into()]);
        dialog_add_label(g, w, rounds_x, y, &text, ok);
        let text = print_dollars(g, &player_get_score(g, p));
        dialog_add_label(g, w, rounds_x + 25, y, &text, ok);
    }
}

/// The second window, with title, text and buttons at the places of the first
fn create_team_page(g: &mut Game, first: DialogId, [title, rounds, switch, close]: [i16; 4]) -> DialogId {
    let ok: Option<Enabled> = Some(dialog_ok);
    let w = dialog_create(g, 0, 0, 0, 0);
    g.rankings.rankings_dialogs[1] = Some(w);
    g[w].f0c = true;
    dialog_copy_rect(g, w, first);
    let place = |g: &Game, i: i16| (g.widget(first, i).x1, g.widget(first, i).y1);
    let (x, y) = place(g, title);
    let title = dialog_add_label(g, w, x, y, g.exe.text(&at::LIT_14), ok);
    dialog_center_widget(g, w, title);
    let (x, y) = place(g, rounds);
    let text = g.widget(first, rounds).label.clone();
    dialog_add_label(g, w, x, y, &text, ok);
    let edge = g.gfxvars.box_edge_rows;
    let (x, y) = place(g, switch);
    let players = g.exe.text(&at::LIT_15);
    let switch = dialog_add_button(g, w, x, y + edge, -1, -1, players, ok, 0, rankings_switch_page);
    let (x, y) = place(g, close);
    let go = g.exe.pointed(&msg::G_MSG_GO);
    let close = dialog_add_button(g, w, x, y + edge, -1, -1, go, ok, 0, dialog_close_action);
    dialog_add_key(g, w, 9, ok, switch, rankings_switch_page);
    dialog_add_key(g, w, b' '.into(), ok, close, dialog_close_action);
    dialog_add_key(g, w, 13, ok, close, dialog_close_action);
    dialog_spread_widgets(g, w, &[switch, close]);
    g[w].on_draw = Some(rankings_draw);
    w
}

fn set_label(g: &mut Game, w: DialogId, i: i16, label: &[u8]) {
    let hotkey = label_hotkey(g, label);
    let button = g.widget_mut(w, i);
    button.label = label.to_vec();
    button.hotkey = hotkey;
}

/// The button that shows the other page
fn label_team_button(g: &mut Game, w: DialogId, i: i16) {
    let label = g.exe.text(if g.rankings.rankings_show_teams == 1 { &at::LIT_15 } else { &at::LIT_12 });
    set_label(g, w, i, label);
}

/// `final_toggle_teams` (3cc4:131d)
pub fn final_toggle_teams(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    g.rankings.rankings_show_teams = i16::from(g.rankings.rankings_show_teams != 1);
    label_team_button(g, w, i);
    rankings_draw(g, w);
    if g.rankings.rankings_show_teams == 0 {
        dialog_redraw_parts(g, w, 2);
    }
    dialog_update_enabled(g, w);
    Outcome::Stay
}

/// `final_toggle_names` (3cc4:13dd): player names or computer types
pub fn final_toggle_names(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    let name_label = g.exe.pointed(&msg::G_MSG_NAME);
    let names = g.widget(w, i).label == name_label;
    let columns = if has_teams(g) { 5 } else { 4 };
    for n in 0..g.game.cfg_maxplayers {
        let label = n * columns + 2;
        let p = PlayerId::new(g.rankings.player_ranking[n]);
        let new = if names { g[p].name.clone() } else { player_type_name(g, p, true) };
        let (x, y) = (g.widget(w, label).x1 + g[w].x1, g.widget(w, label).y1 + g[w].y1);
        set_draw_color(g, g.gfxvars.color_panel);
        let old = std::mem::replace(&mut g.widget_mut(w, label).label, new.clone());
        draw_text(g, x, y, &old);
        set_draw_color(g, g.gfxvars.color_text);
        draw_text(g, x, y, &new);
    }
    let label = if names { type_label(g) } else { name_label };
    set_label(g, w, i, label);
    dialog_update_enabled(g, w);
    Outcome::Stay
}

/// "Type", with another hotkey if there is a button for the teams
fn type_label(g: &Game) -> &'static [u8] {
    if has_teams(g) { g.exe.text(&at::LIT_16) } else { g.exe.pointed(&msg::G_MSG_TYPE) }
}

/// `final_choice_button` (3cc4:163b)
pub fn final_choice_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    g.game.leave_game = g.widget(w, i).value;
    Outcome::Close
}

/// `final_rotate_palette` (3cc4:1666)
pub fn final_rotate_palette(g: &mut Game) -> bool {
    palette_rotate(g, 180, 40);
    false
}

/// `final_draw_background` (3cc4:1686): frames in the colour of the winner
pub fn final_draw_background(g: &mut Game, w: DialogId) {
    set_setup_background_palette(g, g.game.current_player);
    palette_rotate(g, 180, 40);
    let (right, bottom, black) = (g.gfxvars.screen_right, g.gfxvars.screen_bottom, g.gfxvars.color_black);
    let (x1, y1, x2, y2) = (g[w].x1, g[w].y1, g[w].x2, g[w].y2);
    let mut n = 1;
    for color in (180..220).cycle() {
        set_draw_color(g, color);
        if x1 - n < 0 || x2 + n > right || y1 - n < 0 || y2 + n > bottom {
            break;
        }
        draw_frame(g, x1 - n, y1 - n, x2 + n, y2 + n);
        n += 1;
    }
    let (left_end, right_end) = ((x1 - n).max(0), (x2 + n).min(right));
    for x in 0..=x1 - n {
        g.vline(x, 0, bottom, black);
    }
    for y in (0..=y1 - n).chain(y2 + n..=bottom) {
        g.hline(left_end, right_end, y, black);
    }
    for x in x2 + n..=right {
        g.vline(x, 0, bottom, black);
    }
    set_draw_color(g, g.gfxvars.color_white);
    let title = g.exe.pointed(&msg::G_MSG_FINAL_SCORING);
    let x = (right - text_width(g, title) * 2 - 4) / 2;
    draw_title_text(g, x, y1 + 5, title);
}

/// `any_computer_players` (3cc4:189e)
#[must_use]
pub fn any_computer_players(g: &Game) -> bool {
    (0..g.game.cfg_maxplayers).any(|i| g.game.players[i].computer_type != 0)
}

/// `final_players_shown` (3cc4:18cf)
pub fn final_players_shown(g: &mut Game) -> bool {
    g.rankings.rankings_show_teams != 1
}

/// `show_final_scoring` (3cc4:18ef)
pub fn show_final_scoring(g: &mut Game, w: DialogId, p: PlayerId, y: i16) {
    g.game.current_player = p;
    g[w].on_draw = Some(final_draw_background);
    let ok: Option<Enabled> = Some(dialog_ok);
    let quit = g.exe.pointed(&msg::G_MSG_QUIT);
    let new_game = g.exe.pointed(&msg::G_MSG_NEW_GAME_BUTTON);
    let mut buttons = vec![
        dialog_add_button(g, w, 10, y, -1, -1, quit, ok, 0, final_choice_button),
        dialog_add_button(g, w, 10, y, -1, -1, new_game, ok, 1, final_choice_button),
    ];
    if any_computer_players(g) {
        let shown: Option<Enabled> = Some(final_players_shown);
        buttons.push(dialog_add_button(g, w, 10, y, -1, -1, type_label(g), shown, 0, final_toggle_names));
    }
    if has_teams(g) {
        let label = g.exe.text(&at::LIT_17);
        let i = dialog_add_button(g, w, 10, y, -1, -1, label, ok, 0, final_toggle_teams);
        if g.rankings.rankings_show_teams == 0 {
            label_team_button(g, w, i);
        }
        buttons.push(i);
    }
    dialog_fit_size(g, w, 10);
    dialog_center_widget(g, w, 0);
    dialog_spread_widgets(g, w, &buttons);
    g[w].on_idle = Some(final_rotate_palette);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    dialog_run(g, w, false);
    dialog_destroy(g, w);
}
