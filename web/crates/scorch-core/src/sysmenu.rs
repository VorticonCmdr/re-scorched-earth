//! The System Menu and the Yes/No box (`sysmenu.c`, segment 4891).

use crate::choices::{FlySound, TeamMode};
use crate::dialog::{
    DialogId, Kind, OK, Outcome, dialog_add_button, dialog_add_checkbox, dialog_add_label, dialog_center_on_screen,
    dialog_center_widget, dialog_create, dialog_destroy, dialog_fit_size, dialog_ok, dialog_restore_background,
    dialog_run, dialog_spread_widgets, draw_title_line, right_edge,
};
use crate::exe::Exe;
use crate::exe::addresses::messages::{
    G_MSG_ASK_MASS_KILL, G_MSG_ASK_NEW_GAME, G_MSG_ASK_QUIT, G_MSG_CLEAR_SCREEN, G_MSG_MASS_KILL_BUTTON,
    G_MSG_NEW_GAME, G_MSG_NO, G_MSG_QUIT_GAME, G_MSG_REASSIGN, G_MSG_REASSIGN_TEAMS, G_MSG_RESTORE_GAME,
    G_MSG_SAVE_GAME, G_MSG_SOUND, G_MSG_SYSTEM_MENU, G_MSG_YES,
};
use crate::filedlg::{load_game, save_game};
use crate::font::text_width;
use crate::game::quit_program;
use crate::keyboard::{NO_KEY, kb_poll_scan, kb_set_mode};
use crate::pointer::pointer_get;
use crate::projectiles::remove_all_projectiles;
use crate::reassign::reassign_players_dialog;
use crate::sky::draw_sky_pixel;
use crate::speaker::speaker_off;
use crate::state::Game;
use crate::teams::configure_teams_dialog;

pub struct State {
    /// `None` = not saved yet
    pub saved_fly_sound: Option<FlySound>,
    pub yes_no_answer: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { saved_fly_sound: None, yes_no_answer: false }
    }
}

/// `sysmenu_can_clear` (4891:0001)
fn sysmenu_can_clear(g: &mut Game) -> bool {
    g.game.traces_on_screen
}

/// `sysmenu_can_mass_kill` (4891:0016): during a round, once
fn sysmenu_can_mass_kill(g: &mut Game) -> bool {
    g.game.in_round && !g.game.mass_kill
}

/// `sysmenu_can_new_game` (4891:003d)
fn sysmenu_can_new_game(g: &mut Game) -> bool {
    g.game.game_running && g.game.leave_game == 0
}

/// `sysmenu_can_reassign` (4891:0064)
fn sysmenu_can_reassign(g: &mut Game) -> bool {
    g.game.can_reassign
}

/// `sysmenu_can_save` (4891:0079): in a game but not during a round
fn sysmenu_can_save(g: &mut Game) -> bool {
    g.game.can_reassign && !g.game.in_round
}

/// `sysmenu_can_restore` (4891:00a0)
fn sysmenu_can_restore(g: &mut Game) -> bool {
    g.game.leave_game == 0
}

/// `sysmenu_button` (4891:00ba)
fn sysmenu_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    dialog_restore_background(g, w);
    match g.widget(w, i).value {
        0 => clear_traces(g),
        1 => sysmenu_mass_kill(g),
        2 => sysmenu_quit(g),
        3 => reassign_players_dialog(g),
        4 => sysmenu_new_game(g),
        5 => save_game(g),
        6 => load_game(g),
        7 => configure_teams_dialog(g),
        _ => {}
    }
    Outcome::CloseAsIs
}

/// `sysmenu_draw_line` (4891:0145)
fn sysmenu_draw_line(g: &mut Game, w: DialogId) {
    draw_title_line(g, w, 0);
}

/// `sysmenu_can_reassign_teams` (4891:01c1)
fn sysmenu_can_reassign_teams(g: &mut Game) -> bool {
    g.game.can_reassign && g.game.cfg_team_mode != TeamMode::None
}

/// `system_menu` (4891:01e8)
pub fn system_menu(g: &mut Game) {
    let row = if g.gfxvars.screen_bottom <= 200 { 20 } else { 24 };
    if g.gfxvars.cfg_sound {
        speaker_off(g);
    }
    let w = dialog_create(g, 0, 0, 0, 0);
    dialog_add_label(g, w, 0, 5, g.exe.pointed(&G_MSG_SYSTEM_MENU), OK);
    g[w].on_draw = Some(sysmenu_draw_line);
    let button = |g: &mut Game, x, line: i16, message, enabled, value| {
        let text = g.exe.pointed(message);
        dialog_add_button(g, w, x, row * line + 5, -1, -1, text, Some(enabled), value, sysmenu_button);
    };
    button(g, 10, 1, &G_MSG_CLEAR_SCREEN, sysmenu_can_clear, 0);
    button(g, 10, 2, &G_MSG_MASS_KILL_BUTTON, sysmenu_can_mass_kill, 1);
    button(g, 10, 3, &G_MSG_REASSIGN, sysmenu_can_reassign, 3);
    button(g, 10, 4, &G_MSG_REASSIGN_TEAMS, sysmenu_can_reassign_teams, 7);
    let sound = g.gfxvars.cfg_sound.into();
    let sound = dialog_add_checkbox(g, w, 10, row * 5 + 5, g.exe.pointed(&G_MSG_SOUND), OK, sound);
    let x = right_edge(g, w, &[Kind::Button, Kind::Checkbox]) + 10;
    button(g, x, 1, &G_MSG_SAVE_GAME, sysmenu_can_save, 5);
    button(g, x, 2, &G_MSG_RESTORE_GAME, sysmenu_can_restore, 6);
    button(g, x, 3, &G_MSG_NEW_GAME, sysmenu_can_new_game, 4);
    button(g, x, 4, &G_MSG_QUIT_GAME, dialog_ok, 2);
    dialog_fit_size(g, w, 10);
    dialog_center_widget(g, w, 0);
    dialog_center_on_screen(g, w);
    let old_mode = kb_set_mode(g, 1);
    dialog_run(g, w, true);
    kb_set_mode(g, old_mode);
    g.gfxvars.cfg_sound = g.widget(w, sound).value != 0;
    dialog_destroy(g, w);
    let saved = *g.sysmenu.saved_fly_sound.get_or_insert(g.game.cfg_fly_sound);
    g.game.cfg_fly_sound = if g.gfxvars.cfg_sound { saved } else { FlySound::None };
    while kb_poll_scan(g) != NO_KEY {}
    while pointer_get(g).0 != 0 {}
}

/// `sysmenu_quit` (4891:0561)
fn sysmenu_quit(g: &mut Game) {
    if ask_yes_no(g, g.exe.pointed(&G_MSG_ASK_QUIT)) {
        quit_program(g);
    }
}

/// `sysmenu_new_game` (4891:058c)
fn sysmenu_new_game(g: &mut Game) {
    if g.game.leave_game == 0 && ask_yes_no(g, g.exe.pointed(&G_MSG_ASK_NEW_GAME)) {
        g.game.leave_game = 1;
        remove_all_projectiles(g);
    }
}

/// `sysmenu_mass_kill` (4891:05c6)
fn sysmenu_mass_kill(g: &mut Game) {
    if !g.game.mass_kill && ask_yes_no(g, g.exe.pointed(&G_MSG_ASK_MASS_KILL)) {
        g.game.mass_kill = true;
        remove_all_projectiles(g);
    }
}

/// `yes_no_button` (4891:0600)
fn yes_no_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    g.sysmenu.yes_no_answer = g.widget(w, i).value != 0;
    Outcome::Close
}

/// `ask_yes_no` (4891:062b). Escape gives the answer of the last time: a fault of the original.
pub fn ask_yes_no(g: &mut Game, question: &[u8]) -> bool {
    let (yes, no) = (g.exe.pointed(&G_MSG_YES), g.exe.pointed(&G_MSG_NO));
    let width = (text_width(g, question) + 20).max(text_width(g, yes) + text_width(g, no) + 30);
    let w = dialog_create(g, 0, 0, width, 53);
    g[w].f0c = true;
    dialog_center_on_screen(g, w);
    let label = dialog_add_label(g, w, 0, 10, question, OK);
    dialog_center_widget(g, w, label);
    let buttons =
        [(yes, 1), (no, 0)].map(|(text, value)| dialog_add_button(g, w, 0, 27, -1, -1, text, OK, value, yes_no_button));
    dialog_spread_widgets(g, w, &buttons);
    dialog_run(g, w, true);
    dialog_destroy(g, w);
    g.sysmenu.yes_no_answer
}

/// `clear_traces` (4891:0795)
fn clear_traces(g: &mut Game) {
    for y in g.gfxvars.field_top..=g.gfxvars.field_bottom {
        for x in g.gfxvars.field_left..=g.gfxvars.field_right {
            if (0x6e..=0x77).contains(&g.get_pixel(x, y)) {
                draw_sky_pixel(g, x, y);
            }
        }
    }
    g.game.traces_on_screen = false;
}

// debug_print_and_poll (4891:07ee) has no caller.
