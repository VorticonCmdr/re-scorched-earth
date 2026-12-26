//! Quotations about war (`quote.c`, segment 3bf3).

use crate::exe::addresses::quote::G_QUOTES;
use crate::exe::{At, FarPtr};
use crate::platform::num::unsigned;
use crate::state::Game;

const COUNT: i16 = 15;

fn pointer(n: i16, field: u16) -> At<FarPtr> {
    At::new(G_QUOTES.offset + 8 * unsigned(n) + 4 * field, 1)
}

/// `random_quote` (3bf3:0002): the text and its number
pub fn random_quote(g: &mut Game) -> (&'static [u8], i16) {
    let n = g.random.random_below(COUNT);
    (g.exe.pointed(&pointer(n, 0)), n)
}

/// `quote_author` (3bf3:0044)
#[must_use]
pub fn quote_author(g: &Game, n: i16) -> &'static [u8] {
    g.exe.pointed(&pointer(n, 1))
}
