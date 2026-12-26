//! The palette of the screen (`palette.asm`, segment 4d9b).
//!
//! The colours go through a buffer whose entry 0 is always the first colour of a call, not colour 0.

use crate::platform::clock::Work;
use crate::platform::num::{byte, index};
use crate::state::Game;

pub struct State {
    /// C: `g_palette_buffer`
    pub buffer: [[u8; 3]; 256],
}

impl Default for State {
    fn default() -> Self {
        Self { buffer: [[0; 3]; 256] }
    }
}

/// The registers count with a byte: 0 means 256.
fn entries(count: i16) -> usize {
    match byte(count) {
        0 => 256,
        n => n.into(),
    }
}

fn begin(g: &mut Game, count: i16) {
    g.machine.wait_retrace();
    g.spend(Work::PaletteEntries { count: u32::try_from(entries(count)).unwrap_or_default() });
}

/// `palette_read` (4d9b:0006), C: `(*g_palette_read)(start, count)`: colours from `start` into the buffer
pub fn palette_read(g: &mut Game, start: i16, count: i16) {
    begin(g, count);
    let mut color = byte(start);
    for entry in &mut g.palette.buffer[..entries(count)] {
        *entry = g.machine.vga.color(color);
        color = color.wrapping_add(1);
    }
}

/// `palette_rotate` (4d9b:003b), C: `(*g_palette_rotate)(start, count)`: moves the buffer down by one colour and writes it
pub fn palette_rotate(g: &mut Game, start: i16, count: i16) {
    g.palette.buffer[..entries(count)].rotate_left(1);
    palette_write(g, start, count);
}

/// `palette_buffer_set` (4d9b:00a8), C: `(*g_palette_set_entry)(index, red, green, blue)`: one colour of the buffer
pub fn palette_buffer_set(g: &mut Game, entry: i16, red: i16, green: i16, blue: i16) {
    g.palette.buffer[index(byte(entry).into())] = [byte(red), byte(green), byte(blue)];
}

/// `palette_write` (4d9b:00db), C: `(*g_palette_upload)(start, count)`: colours from the buffer to the screen
pub fn palette_write(g: &mut Game, start: i16, count: i16) {
    begin(g, count);
    let mut color = byte(start);
    for entry in &g.palette.buffer[..entries(count)] {
        g.machine.vga.set_color(color, *entry);
        color = color.wrapping_add(1);
    }
}
