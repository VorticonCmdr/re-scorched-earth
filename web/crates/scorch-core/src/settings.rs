//! `settings.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::platform::x87::X87;
use crate::state::Game;

/// `config_int`: What a setting is, or the default if it is not in the file.
pub fn config_int(g: &mut Game, key: &[u8], def: i16) -> i16 {
    todo!()
}

/// `config_long`
pub fn config_long(g: &mut Game, key: &[u8], def: i32) -> i32 {
    todo!()
}

/// `config_double`
pub fn config_double(g: &mut Game, key: &[u8], def: f64) -> X87 {
    todo!()
}

/// `config_flag`
pub fn config_flag(g: &mut Game, key: &[u8], def: bool) -> bool {
    todo!()
}

// inline limit

// inline limit

// inline limit

/// `load_config` (22a5:0005)
pub fn load_config(g: &mut Game, file: &[u8], graphics: bool) {
    todo!()
}

/// `save_config` (22a5:141a)
pub fn save_config(g: &mut Game) {
    todo!()
}
