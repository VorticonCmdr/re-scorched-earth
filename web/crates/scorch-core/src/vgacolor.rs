//! `vgacolor.c`.

use crate::platform::clock::Work;
use crate::platform::num::byte;
use crate::state::Game;

/// `set_vga_color` (556b:0005): INT 10h / AX=1010h -- load DAC register `index` with the 6-bit components
/// red/green/blue.
pub fn set_vga_color(g: &mut Game, index: i16, red: i16, green: i16, blue: i16) {
    g.spend(Work::PaletteEntries { count: 1 });
    g.machine.vga.set_color(byte(index), [byte(red), byte(green), byte(blue)]);
}

/// `set_overscan_color` (556b:003f): INT 10h / AX=1001h -- set the overscan (screen border) colour.
pub fn set_overscan_color(g: &mut Game, color: i16) {
    g.machine.vga.set_overscan(byte(color));
}
