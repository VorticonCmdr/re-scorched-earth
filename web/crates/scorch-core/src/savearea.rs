//! Saved parts of the screen (`savearea.cpp`, segment 4ed0).
//!
//! The original puts an area of 64 KB or more into a temporary file. Here there is always enough memory.

use crate::platform::vga::Image;
use crate::state::Game;

/// A saved part of the screen and its place.
#[derive(Clone, Debug)]
pub struct SaveArea {
    pub x: i16,
    pub y: i16,
    pub image: Image,
}

/// `save_screen_area`: 0x6ee0
pub fn save_screen_area(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> SaveArea {
    SaveArea { x: x1, y: y1, image: g.save_rect(x1, y1, x2, y2) }
}

/// `restore_screen_area` (4ed0:01f4): draw the saved rectangle and free it.
pub fn restore_screen_area(g: &mut Game, area: SaveArea) {
    g.restore_rect(area.x, area.y, &area.image);
}

// slow_save_rect (4ed0:0330) and slow_restore_rect (4ed0:038e) are for drivers that no mode uses.
