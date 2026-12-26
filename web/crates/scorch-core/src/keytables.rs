//! Key codes and characters (`keytables.c`, segment 565a).

use crate::exe::At;
use crate::exe::addresses::keytables::{G_GETCH_TO_SCAN, G_SCAN_TO_CHAR};
use crate::platform::num::unsigned;
use crate::state::Game;

/// `key_to_scancode` (565a:0003): from `getch`, plus 100h for keys without a character.
#[must_use]
pub fn key_to_scancode(g: &Game, code: i16) -> i16 {
    g.exe.get(&At::new(G_GETCH_TO_SCAN.offset + 2 * unsigned(code), 1))
}

/// `scancode_to_char` (565a:0013): a letter becomes a capital if a shift key is down.
///
/// The table ends at 53h, but the original looks up to A7h. For F11 and F12 it finds variables of Fastgraph; here it
/// finds their first values.
#[must_use]
pub fn scancode_to_char(g: &Game, scancode: i16, shift: i16) -> i16 {
    if scancode >= 0xa8 {
        return 0;
    }
    let c: i16 = g.exe.get(&At::new(G_SCAN_TO_CHAR.offset + 2 * unsigned(scancode), 1));
    if (0x61..=0x7a).contains(&c) && shift & 3 != 0 { c - 0x20 } else { c }
}
