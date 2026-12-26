//! Checks inside the program (`firewall.c`, segment 2d0b).

use crate::dbgprintf::debug_printf;
use crate::exe::addresses::firewall as at;
use crate::exe::{At, Exe, Text};
use crate::game::exit_program;
use crate::platform::files::File;
use crate::platform::printf::format;
use crate::state::Game;

/// What `abort` of the C library writes
const ABORT: At<Text> = At::new(0xc040, 31);

pub struct State {
    pub debug_log_open: bool,
    /// Only the first failed check asks for `FIREWALL_FATAL`.
    pub firewall_flag: bool,
    pub debug_file: Option<File>,
    pub firewall_count: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            debug_log_open: exe.get(&at::G_DEBUG_LOG_OPEN) != 0,
            firewall_flag: exe.get(&at::G_FIREWALL_FLAG) != 0,
            debug_file: None,
            firewall_count: 0,
        }
    }
}

/// `firewall_count` (2d0b:000c)
pub fn firewall_count(g: &mut Game) {
    g.firewall.firewall_count += 1;
    if g.firewall.firewall_flag {
        if g.machine.getenv("FIREWALL_FATAL").is_some() {
            g.machine.set_text_mode();
            g.machine.print(g.exe.text(&ABORT));
            exit_program(g, 3);
        }
        g.firewall.firewall_flag = false;
    }
}

/// `debug_reopen_log` (2d0b:0043)
pub fn debug_reopen_log(g: &mut Game) {
    if g.firewall.debug_log_open {
        debug_open_log(g);
    }
}

/// `firewall_summary` (2d0b:005f): at exit.
pub fn firewall_summary(g: &mut Game) {
    if let Some(f) = g.firewall.debug_file.take() {
        g.machine.fclose(f);
    }
    let count = g.firewall.firewall_count;
    if count != 0 {
        g.machine.print(g.exe.text(&at::LIT_01));
        let was = g.exe.text(if count == 1 { &at::LIT_03 } else { &at::LIT_04 });
        g.machine.print(&format(g.exe.text(&at::LIT_02), &[count.into(), was.into()]));
        g.machine.print(g.exe.text(&at::LIT_05));
    }
}

/// `assert_failed` (2d0b:00da): the program goes on.
pub fn assert_failed(g: &mut Game, file: &At<Text>, line: i32) {
    let text = format(g.exe.text(&at::LIT_06), &[g.exe.text(file).into(), line.into()]);
    debug_printf(g, &text);
    firewall_count(g);
}

/// `assert_failed_msg` (2d0b:0108)
pub fn assert_failed_msg(g: &mut Game, file: &At<Text>, line: i32, msg: &[u8]) {
    let text = format(g.exe.text(&at::LIT_07), &[g.exe.text(file).into(), line.into()]);
    debug_printf(g, &text);
    debug_printf(g, &format(g.exe.text(&at::LIT_08), &[msg.into()]));
    firewall_count(g);
}

/// `debug_open_log` (2d0b:03c2): recreate scorch.dbg.
pub fn debug_open_log(g: &mut Game) {
    g.firewall.debug_log_open = true;
    g.machine.unlink(b"scorch.dbg");
    g.firewall.debug_file = g.machine.fopen(b"scorch.dbg", "wt");
}

// Only debug_print_category (2d0b:0211), which has no caller, uses the categories of DEBUG_OPT:
// debug_category_on (2d0b:0148) and debug_parse_categories (2d0b:0284).
