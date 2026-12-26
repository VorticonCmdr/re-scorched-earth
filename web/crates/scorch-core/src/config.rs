//! `config.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::config as at;
use crate::platform::files::File;
use crate::state::Game;

pub struct State {
    pub config_name: &'static [u8],
    pub config_file: Option<File>,
    pub config_exists: bool,
    pub line: Vec<u8>,
    pub name: Vec<u8>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            config_name: exe.pointed(&at::G_CONFIG_NAME),
            config_file: None,
            config_exists: exe.get(&at::G_CONFIG_EXISTS) != 0,
            line: Vec::new(),
            name: Vec::new(),
        }
    }
}

/// `config_open` (246a:000b): remember the config file name and whether it exists.
pub fn config_open(g: &mut Game, name: &[u8]) -> bool {
    todo!()
}

/// `config_open_file` (246a:0055): open the config file in the given mode, but only if a name is set, it is not
/// already open, and the file exists.
pub fn config_open_file(g: &mut Game, mode: &[u8]) {
    todo!()
}

/// `config_close` (246a:009f): close the config file if it is open.
pub fn config_close(g: &mut Game) {
    todo!()
}

/// `config_get_value` (246a:00d4): scan the config file for a KEY=value line and return the value text (into the
/// shared line buffer); empty string if absent.
pub fn config_get_value(g: &mut Game, key: &[u8]) -> Vec<u8> {
    todo!()
}

/// `config_set_value` (246a:01a8): rewrite the KEY=value line for the key named in `line` ("KEY=value"), copying
/// the file through a .bak. No real caller, and it carries a bug: the matched line is rewritten with only the key
/// (the value is dropped).
pub fn config_set_value(g: &mut Game, line: &[u8]) {
    todo!()
}

/// `config_set_valuef` (246a:042f): printf-style front end for config_set_value.
pub fn config_set_valuef(g: &mut Game, fmt: &[u8]) {
    todo!()
}

/// `file_exists` (246a:0470): true when access() reports the file is present.
pub fn file_exists(g: &mut Game, name: &[u8]) -> bool {
    todo!()
}

/// `config_create` (246a:049d): rename any existing config to .bak and open a fresh one for writing; pop an error
/// box (and return 0) if the rename or open fails.
pub fn config_create(g: &mut Game) -> Option<File> {
    todo!()
}

/// `config_free` (246a:05b4): close the file and release the stored name.
pub fn config_free(g: &mut Game) {
    todo!()
}
