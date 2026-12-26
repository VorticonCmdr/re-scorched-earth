//! File name box, error box, Save Game and Restore Game (`filedlg.c`, segment 400b).

use crate::config::file_exists;
use crate::dialog::{
    DialogId, Enabled, OK, Outcome, dialog_add_button, dialog_add_key, dialog_add_label, dialog_add_text_field,
    dialog_center_on_screen, dialog_center_widget, dialog_create, dialog_destroy, dialog_fit_size, dialog_push_key,
    dialog_run, dialog_spread_widgets, dialog_update_enabled, draw_title_line,
};
use crate::exe::addresses::filedlg as at;
use crate::exe::addresses::messages::{
    G_MSG_ASK_OVERWRITE, G_MSG_CANCEL, G_MSG_CANNOT_OPEN, G_MSG_CANNOT_SAVE, G_MSG_ERROR, G_MSG_FILE,
    G_MSG_NO_SUCH_FILE, G_MSG_NOT_A_SAVE, G_MSG_OK, G_MSG_RESTORE, G_MSG_RESTORE_TITLE, G_MSG_SAVE, G_MSG_SAVE_TITLE,
    G_MSG_WRONG_VERSION,
};
use crate::exe::{At, Exe, FarPtr};
use crate::mainmenu::is_filename_char;
use crate::platform::clock::Work;
use crate::platform::num::index;
use crate::platform::printf::format;
use crate::player::{PlayerId, player_load, player_save};
use crate::speaker::beep;
use crate::state::Game;
use crate::sysmenu::ask_yes_no;

/// At the start of a saved game, after the signature
const FORMAT: i16 = 24;
const VERSION: i16 = 150;
/// `sizeof(struct player)`
const PLAYER_SIZE: i16 = 0xca;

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
fn file_dialog_draw(g: &mut Game, w: DialogId) {
    draw_title_line(g, w, 0);
}

/// `file_dialog_button` (400b:008b)
fn file_dialog_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    g.filedlg.file_answer = g.widget(w, i).value;
    Outcome::Close
}

/// `file_dialog_check_name` (400b:00b6): Save needs a name
fn file_dialog_check_name(g: &mut Game, w: DialogId) -> Outcome {
    let has_name = !g.widget(w, g.filedlg.file_field).text.is_empty();
    if std::mem::replace(&mut g.filedlg.file_has_name, has_name) != has_name {
        dialog_update_enabled(g, w);
    }
    Outcome::Stay
}

/// `file_dialog_has_name` (400b:0119)
fn file_dialog_has_name(g: &mut Game) -> bool {
    g.filedlg.file_has_name
}

/// `ask_file_name` (400b:012e): nothing if cancelled
pub fn ask_file_name(g: &mut Game, title: &[u8], button: &[u8]) -> Option<Vec<u8>> {
    g.filedlg.file_answer = 0;
    g.filedlg.file_has_name = false;
    let w = dialog_create(g, 0, 0, 0, 0);
    dialog_add_label(g, w, 0, 5, title, OK);
    g[w].on_draw = Some(file_dialog_draw);
    g[w].after_action = Some(file_dialog_check_name);
    let field = dialog_add_text_field(g, w, 15, 25, g.exe.pointed(&G_MSG_FILE), OK, b"", Some(is_filename_char), 15);
    g.filedlg.file_field = field;
    let has_name: Option<Enabled> = Some(file_dialog_has_name);
    let save = dialog_add_button(g, w, 10, 45, -1, -1, button, has_name, 1, file_dialog_button);
    let cancel = dialog_add_button(g, w, 40, 45, -1, -1, g.exe.pointed(&G_MSG_CANCEL), OK, 0, file_dialog_button);
    dialog_add_key(g, w, 13, has_name, save, file_dialog_button);
    dialog_fit_size(g, w, 10);
    dialog_center_widget(g, w, 0);
    dialog_center_widget(g, w, field);
    dialog_spread_widgets(g, w, &[save, cancel]);
    dialog_center_on_screen(g, w);
    dialog_push_key(g, g.widget(w, field).hotkey);
    dialog_run(g, w, true);
    g.filedlg.file_name = g.widget(w, field).text.clone();
    dialog_destroy(g, w);
    (g.filedlg.file_answer != 0).then(|| g.filedlg.file_name.clone())
}

/// `show_error_message` (400b:033a), with the finished text
pub fn show_error_message(g: &mut Game, text: &[u8]) {
    g.game.text_buffer = text.to_vec();
    let w = dialog_create(g, 0, 0, 0, 0);
    dialog_add_label(g, w, 0, 5, g.exe.pointed(&G_MSG_ERROR), OK);
    g[w].on_draw = Some(file_dialog_draw);
    dialog_add_label(g, w, 15, 25, text, OK);
    let button = dialog_add_button(g, w, 10, 45, -1, -1, g.exe.pointed(&G_MSG_OK), OK, 0, file_dialog_button);
    dialog_add_key(g, w, 13, OK, button, file_dialog_button);
    dialog_fit_size(g, w, 10);
    for i in 0..3 {
        dialog_center_widget(g, w, i);
    }
    dialog_center_on_screen(g, w);
    dialog_run(g, w, true);
    dialog_destroy(g, w);
}

/// A beep and an error box about a file
fn file_error(g: &mut Game, message: &At<FarPtr>, name: &[u8]) {
    beep(g, 200, 40);
    show_error_message(g, &format(g.exe.pointed(message), &[name.into()]));
}

/// `save_game` (400b:04ab)
pub fn save_game(g: &mut Game) {
    let name = loop {
        let Some(name) = ask_file_name(g, g.exe.pointed(&G_MSG_SAVE_TITLE), g.exe.pointed(&G_MSG_SAVE)) else { return };
        if file_exists(g, &name) {
            let question = format(g.exe.pointed(&G_MSG_ASK_OVERWRITE), &[(&name).into()]);
            g.game.text_buffer.clone_from(&question);
            if ask_yes_no(g, &question) {
                g.machine.unlink(&name);
            }
        }
        if !file_exists(g, &name) {
            break name;
        }
    };
    let Some(mut f) = g.machine.fopen(&name, "ab") else {
        file_error(g, &G_MSG_CANNOT_SAVE, &name);
        return;
    };
    f.write(g.exe.pointed(&at::G_SAVE_SIGNATURE));
    for n in [FORMAT, VERSION, PLAYER_SIZE, g.game.cfg_maxplayers] {
        f.write(&n.to_le_bytes());
    }
    g.game.player_keys.iter().take(index(g.game.cfg_maxplayers)).for_each(|keys| f.write(keys));
    for i in 0..g.game.cfg_maxplayers {
        player_save(g, PlayerId::new(i), &mut f);
    }
    for n in [g.game.round, g.game.cfg_maxrounds] {
        f.write(&n.to_le_bytes());
    }
    g.machine.fclose(f);
}

/// `load_game` (400b:0686)
pub fn load_game(g: &mut Game) {
    let name = loop {
        let Some(name) = ask_file_name(g, g.exe.pointed(&G_MSG_RESTORE_TITLE), g.exe.pointed(&G_MSG_RESTORE)) else {
            return;
        };
        if file_exists(g, &name) {
            break name;
        }
        file_error(g, &G_MSG_NO_SUCH_FILE, &name);
    };
    let Some(mut f) = g.machine.fopen(&name, "rb") else {
        file_error(g, &G_MSG_CANNOT_OPEN, &name);
        return;
    };
    let signature = g.exe.pointed(&at::G_SAVE_SIGNATURE);
    let is_save = f.read(signature.len()) == signature;
    (0..2).for_each(|_| g.spend(Work::FileRead));
    if f.read_int() != FORMAT || !is_save {
        g.machine.fclose(f);
        file_error(g, &G_MSG_NOT_A_SAVE, &name);
        return;
    }
    (0..2).for_each(|_| g.spend(Work::FileRead));
    if (f.read_int(), f.read_int()) != (VERSION, PLAYER_SIZE) {
        g.machine.fclose(f);
        file_error(g, &G_MSG_WRONG_VERSION, &name);
        return;
    }
    (0..2).for_each(|_| g.spend(Work::FileRead));
    g.game.cfg_maxplayers = f.read_int();
    g.game.player_keys.iter_mut().take(index(g.game.cfg_maxplayers)).for_each(|keys| *keys = f.read_array());
    for i in 0..g.game.cfg_maxplayers {
        player_load(g, PlayerId::new(i), &mut f);
    }
    (0..2).for_each(|_| g.spend(Work::FileRead));
    g.game.round = f.read_int();
    g.game.cfg_maxrounds = f.read_int();
    g.machine.fclose(f);
    g.game.leave_game = 2;
}
