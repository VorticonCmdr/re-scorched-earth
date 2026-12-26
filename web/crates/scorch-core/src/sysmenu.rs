//! `sysmenu.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::choices::FlySound;
use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub saved_fly_sound: Option<FlySound>,
    pub yes_no_answer: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { saved_fly_sound: None, yes_no_answer: 0 }
    }
}

/// `sysmenu_can_clear` (4891:0001)
pub fn sysmenu_can_clear(g: &mut Game) -> bool {
    todo!()
}

/// `sysmenu_can_mass_kill` (4891:0016): during a round, once
pub fn sysmenu_can_mass_kill(g: &mut Game) -> bool {
    todo!()
}

/// `sysmenu_can_new_game` (4891:003d)
pub fn sysmenu_can_new_game(g: &mut Game) -> bool {
    todo!()
}

/// `sysmenu_can_reassign` (4891:0064)
pub fn sysmenu_can_reassign(g: &mut Game) -> bool {
    todo!()
}

/// `sysmenu_can_save` (4891:0079): in a game but not during a round
pub fn sysmenu_can_save(g: &mut Game) -> bool {
    todo!()
}

/// `sysmenu_can_restore` (4891:00a0)
pub fn sysmenu_can_restore(g: &mut Game) -> bool {
    todo!()
}

/// `sysmenu_button` (4891:00ba)
pub fn sysmenu_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `sysmenu_draw_line` (4891:0145)
pub fn sysmenu_draw_line(g: &mut Game, w: DialogId) {
    todo!()
}

/// `sysmenu_can_reassign_teams` (4891:01c1)
pub fn sysmenu_can_reassign_teams(g: &mut Game) -> bool {
    todo!()
}

/// `system_menu` (4891:01e8)
pub fn system_menu(g: &mut Game) {
    todo!()
}

/// `sysmenu_quit` (4891:0561)
pub fn sysmenu_quit(g: &mut Game) {
    todo!()
}

/// `sysmenu_new_game` (4891:058c)
pub fn sysmenu_new_game(g: &mut Game) {
    todo!()
}

/// `sysmenu_mass_kill` (4891:05c6)
pub fn sysmenu_mass_kill(g: &mut Game) {
    todo!()
}

/// `yes_no_button` (4891:0600)
pub fn yes_no_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `ask_yes_no` (4891:062b)
pub fn ask_yes_no(g: &mut Game, question: &[u8]) -> i16 {
    todo!()
}

/// `clear_traces` (4891:0795)
pub fn clear_traces(g: &mut Game) {
    todo!()
}

/// `debug_print_and_poll` (4891:07ee): nothing calls it
pub fn debug_print_and_poll(g: &mut Game, text: &[u8]) {
    todo!()
}
