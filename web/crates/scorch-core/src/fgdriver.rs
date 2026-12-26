//! The graphics modes of Fastgraph (`fgdriver.c`, segment 4e7e). The functions that draw are methods of `Game` in
//! `gfxvars.rs`.

use crate::exe::addresses::fgdriver as at;
use crate::platform::num::signed;
use crate::platform::printf::format;
use crate::platform::vga::Mode;
use crate::state::Game;

/// `fg_driver_init` (4e7e:0001): sets the mode and learns the size of the picture.
pub fn fg_driver_init(g: &mut Game) {
    let number = g.gfxvars.graphics_mode;
    let entry = &mut g.videomodes.video_modes[number];
    let Some(mode) = Mode::fastgraph(entry.mode) else {
        let text = format(g.exe.text(&at::LIT_01), &[entry.name.into()]);
        g.machine.set_text_mode();
        g.machine.print(&text);
        g.machine.exit(1);
    };
    (entry.width, entry.height) = (signed(mode.width), signed(mode.height));
    g.machine.vga.set_mode(mode);
}
