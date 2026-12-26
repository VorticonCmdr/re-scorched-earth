//! Names of the computer players (`aiplayer.c`, segment 36e4).

use crate::exe::addresses::aiplayer as at;
use crate::state::Game;
use crate::table::Table;

/// `random_name` (36e4:0004): one of the 67 first names.
pub fn random_name(g: &mut Game) -> Vec<u8> {
    let i = g.random.random_below(67);
    g.exe.text_at(Table::from(g.exe.all(&at::G_NAMES))[i]).to_vec()
}
