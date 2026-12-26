//! `filedlg.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub file_answer: i16,
    pub file_field: i16,
    pub file_has_name: bool,
    pub file_name: Vec<u8>,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { file_answer: 0, file_field: 0, file_has_name: false, file_name: Vec::new() }
    }
}

/// `file_dialog_draw` (400b:000f): the separating line under the title
pub fn file_dialog_draw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `file_dialog_button` (400b:008b)
pub fn file_dialog_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `file_dialog_check_name` (400b:00b6): Save needs a name
pub fn file_dialog_check_name(g: &mut Game, w: DialogId) -> bool {
    todo!()
}

/// `file_dialog_has_name` (400b:0119)
pub fn file_dialog_has_name(g: &mut Game) -> bool {
    todo!()
}

/// `ask_file_name` (400b:012e): 0 if cancelled
pub fn ask_file_name(g: &mut Game, title: &[u8], button: &[u8]) -> Vec<u8> {
    todo!()
}

/// `show_error_message` (400b:033a)
pub fn show_error_message(g: &mut Game, format: &[u8]) {
    todo!()
}

/// `save_game` (400b:04ab)
pub fn save_game(g: &mut Game) {
    todo!()
}

/// `load_game` (400b:0686)
pub fn load_game(g: &mut Game) {
    todo!()
}
