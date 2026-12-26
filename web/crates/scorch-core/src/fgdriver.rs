//! The graphics modes of Fastgraph (`fgdriver.c`, segment 4e7e). The functions that draw are methods of `Game` in
//! `gfxvars.rs`.

use crate::exe::addresses::fgdriver as at;
use crate::exe::{At, Text};
use crate::game::exit_program;
use crate::platform::num::{int, low_byte, signed, unsigned};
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
        exit_program(g, 1);
    };
    (entry.width, entry.height) = (signed(mode.width), signed(mode.height));
    g.machine.vga.set_mode(mode);
}

/// `fg_makepcx` (5847:0002) of Fastgraph, for the whole screen. It does nothing in 360x480, a mode that Fastgraph does
/// not know.
pub fn fg_makepcx(g: &mut Game, name: &At<Text>) {
    const HEADER: usize = 128;
    /// longest run of one colour, and the mark of a run
    const LONGEST: usize = 63;
    const RUN: u8 = 0xc0;
    let mode = g.machine.vga.mode();
    if mode == Mode::X360 {
        return;
    }
    let (width, height) = (mode.width, mode.height);
    let mut out = vec![0x0a, 5, 1, 8, 0, 0, 0, 0];
    out.extend([width - 1, height - 1, width, height].into_iter().flat_map(u16::to_le_bytes));
    out.resize(65, 0);
    out.push(1);
    out.extend([width, 1, width, height].into_iter().flat_map(u16::to_le_bytes));
    out.resize(HEADER, 0);
    let vga = &g.machine.vga;
    for row in vga.memory().chunks_exact(width.into()).take(height.into()) {
        for run in row.chunk_by(|a, b| a == b).flat_map(|run| run.chunks(LONGEST)) {
            let color = run[0];
            if run.len() > 1 || color >= RUN {
                out.push(RUN | low_byte(unsigned(int(run.len()))));
            }
            out.push(color);
        }
    }
    out.push(12);
    out.extend((0..=255).flat_map(|i| vga.color(i)).map(|c| low_byte(u16::from(c) * 255 / 63)));
    if let Some(mut file) = g.machine.fopen(g.exe.text(name), "wb") {
        file.write(&out);
        g.machine.fclose(file);
    }
}
