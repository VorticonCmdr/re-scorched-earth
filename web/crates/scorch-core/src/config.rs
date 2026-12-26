//! The file `SCORCH.CFG` (`config.cpp`, segment 246a); `settings.rs` knows what is in it.

use crate::exe::Exe;
use crate::exe::addresses::config as at;
use crate::exe::addresses::messages::{G_MSG_CANNOT_OPEN, G_MSG_CANNOT_RENAME};
use crate::filedlg::show_error_message;
use crate::platform::files::File;
use crate::platform::printf::format;
use crate::pointer::pointer_show;
use crate::state::Game;

/// Size of `g_line`
const LINE: usize = 128;

pub struct State {
    /// empty = no name yet
    pub config_name: Vec<u8>,
    pub config_file: Option<File>,
    pub config_exists: bool,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { config_name: Vec::new(), config_file: None, config_exists: exe.get(&at::G_CONFIG_EXISTS) != 0 }
    }
}

/// `config_open` (246a:000b): remember the config file name and whether it exists.
pub fn config_open(g: &mut Game, name: &[u8]) -> bool {
    g.config.config_name = name.to_vec();
    g.config.config_exists = file_exists(g, name);
    g.config.config_exists
}

/// `config_open_file` (246a:0055): open the config file in the given mode, but only if a name is set, it is not
/// already open, and the file exists.
pub fn config_open_file(g: &mut Game, mode: &str) {
    let c = &g.config;
    if !c.config_name.is_empty() && c.config_file.is_none() && c.config_exists {
        g.config.config_file = g.machine.fopen(&c.config_name, mode);
    }
}

/// `config_close` (246a:009f): close the config file if it is open.
pub fn config_close(g: &mut Game) {
    if let Some(f) = g.config.config_file.take() {
        g.machine.fclose(f);
    }
}

/// `config_get_value` (246a:00d4): scan the config file for a KEY=value line and return the value text; empty if
/// absent. It goes on behind the last key that was found. After a key that is missing it starts at the top again.
pub fn config_get_value(g: &mut Game, key: &[u8]) -> Vec<u8> {
    config_open_file(g, "rt");
    let Some(f) = &mut g.config.config_file else { return Vec::new() };
    while let Some(line) = f.gets(LINE) {
        let mut parts = line.split(|c| *c == 0).next().unwrap_or_default().splitn(2, |c| *c == b'=');
        if let (Some(name), Some(value)) = (parts.next(), parts.next())
            && !name.starts_with(b";")
            && name == key
        {
            return value.strip_suffix(b"\n").unwrap_or(value).to_vec();
        }
    }
    config_close(g);
    Vec::new()
}

// config_set_value (246a:01a8) and config_set_valuef (246a:042f) have no caller. They would lose the value.

/// `file_exists` (246a:0470): true when access() reports the file is present.
pub fn file_exists(g: &Game, name: &[u8]) -> bool {
    g.machine.files.exists(name)
}

/// `config_create` (246a:049d): rename any existing config to .bak and open a fresh one for writing; pop an error
/// box (and return nothing) if the rename or open fails.
pub fn config_create(g: &mut Game) -> Option<File> {
    config_close(g);
    let name = g.config.config_name.clone();
    if file_exists(g, &name) {
        let stem = name.iter().rposition(|c| *c == b'.').map_or(&name[..], |dot| &name[..dot]);
        let backup = [stem, g.exe.text(&at::LIT_08)].concat();
        g.machine.unlink(&backup);
        g.machine.rename(&name, &backup);
        if !file_exists(g, &backup) {
            pointer_show(g);
            let text = format(g.exe.pointed(&G_MSG_CANNOT_RENAME), &[(&name).into(), (&backup).into()]);
            show_error_message(g, &text);
            return None;
        }
    }
    let f = g.machine.fopen(&name, "w+t");
    if f.is_none() {
        pointer_show(g);
        let text = format(g.exe.pointed(&G_MSG_CANNOT_OPEN), &[(&name).into()]);
        show_error_message(g, &text);
    } else {
        g.config.config_exists = true;
    }
    f
}

/// `config_free` (246a:05b4): close the file and release the stored name.
pub fn config_free(g: &mut Game) {
    config_close(g);
    g.config.config_name = Vec::new();
    g.config.config_exists = false;
}
