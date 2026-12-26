//! `strutil.cpp` (segment 4f15) has nothing to port: `out_of_memory` (4f15:0004) ends the program when there is no memory
//! left, `string_new_copy` (4f15:000e) is `to_vec`. Here are two forms that the source repeats many times.

use crate::bigint::BigInt;
use crate::bigintio::bigint_to_string;
use crate::exe::addresses::messages::G_MSG_DOLLARS;
use crate::platform::printf::{Arg, format};
use crate::state::Game;

/// C: `sprintf(g_text_buffer, fmt, ...)`, and the text
#[track_caller]
pub fn print(g: &mut Game, fmt: &[u8], args: &[Arg<'_>]) -> Vec<u8> {
    let text = format(fmt, args);
    g.game.text_buffer.clone_from(&text);
    text
}

/// C: `sprintf(g_text_buffer, g_msg_dollars, bigint_to_string(amount))`
pub fn print_dollars(g: &mut Game, amount: &BigInt) -> Vec<u8> {
    print(g, g.exe.pointed(&G_MSG_DOLLARS), &[bigint_to_string(amount).as_bytes().into()])
}
