//! Messages for the developer (`dbgprintf.c`, segment 4e60).
//!
//! With `ASGARD=ragnarok` they go to `scorch.dbg`. The second, monochrome screen does not exist here.

use crate::exe::Exe;
use crate::exe::addresses::dbgprintf as at;
use crate::platform::files::File;
use crate::state::Game;

pub struct State {
    /// 0 = off, 1 = monochrome screen, 2 = file
    pub debug_output: i16,
    pub debug_first: bool,
    pub debug_fp: Option<File>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            debug_output: exe.get(&at::G_DEBUG_OUTPUT),
            debug_first: exe.get(&at::G_DEBUG_FIRST) != 0,
            debug_fp: None,
        }
    }
}

/// `debug_printf` (4e60:0002); the text is complete already.
pub fn debug_printf(g: &mut Game, text: &[u8]) {
    if g.dbgprintf.debug_output != 2 {
        return;
    }
    if g.dbgprintf.debug_first {
        g.dbgprintf.debug_first = false;
        g.dbgprintf.debug_fp = g.machine.fopen(b"scorch.dbg", "wt");
    }
    if let Some(f) = &mut g.dbgprintf.debug_fp {
        f.write(text);
        let f = f.clone(); // fflush
        g.machine.fclose(f);
    }
}

// mono_puts (4e60:00b6), mono_scroll (4e60:0114) and mono_clear (4e60:0181) write to the monochrome screen.
