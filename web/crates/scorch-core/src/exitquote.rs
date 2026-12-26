//! The last screen: a thank-you, and a quotation in a box (`exitquote.c`, segment 60b2).

use crate::exe::addresses::exitquote::G_EXIT_TEXT;
use crate::platform::num::int;
use crate::platform::printf::format;
use crate::quote::{quote_author, random_quote};
use crate::state::Game;

/// `print_exit_quote` (60b2:0002)
pub fn print_exit_quote(g: &mut Game) {
    // the text, then the formats
    let mut texts = g.exe.raw(&G_EXIT_TEXT).split(|c| *c == 0).filter(|t| !t.is_empty());
    let mut next = || texts.next().unwrap_or_default();
    g.machine.print(next());
    next(); // its format, %s
    let (quote, num) = random_quote(g);
    let mut lines: Vec<&[u8]> = quote.splitn(3, |c| *c == b'\n').collect();
    if lines.len() == 1 {
        lines.insert(0, b"");
    }
    lines.resize(3, b"");
    for line in lines {
        g.machine.print(&format(next(), &[line.into(), (0x43 - int(line.len())).into(), b""[..].into()]));
    }
    let author = quote_author(g, num);
    g.machine.print(&format(next(), &[(0x3f - int(author.len())).into(), b""[..].into(), author.into()]));
    g.machine.print(next());
}
