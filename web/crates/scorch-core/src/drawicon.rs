//! Icons of the items and the control panel (`drawicon.c`, segment 2f71).

use crate::exe::addresses::drawicon::{G_ITEM_ICONS, G_SMALL_ICONS};
use crate::exe::{At, Exe, Text};
use crate::platform::num::low_byte;
use crate::platform::vga::Vga;
use crate::state::Game;

/// x offset, y offset, width, pixels
const RECORD: usize = 125;
/// marks the end of the pixels
const END: i8 = -99;
/// first colour of the shaded icons
const SHADES: u8 = 169;

pub const ITEMS: usize = 48;
pub const SMALL_ICONS: usize = 12;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Paint {
    /// positive pixels in one colour
    Flat(u8),
    /// each pixel has its own shade above this colour
    Shades(u8),
    /// all pixels in the background colour (`g_color_panel`)
    Erase { background: u8 },
}

/// `draw_icon_pixels` (2f71:0000)
fn draw_icon_pixels(vga: &mut Vga, x: i16, y: i16, width: i16, cells: &[u8], paint: Paint) {
    let (mut col, mut py) = (0, y);
    for cell in cells.iter().map(|c| i8::from_le_bytes([*c])).take_while(|c| *c != END) {
        let color = match paint {
            Paint::Flat(color) => (cell > 0).then_some(color),
            Paint::Shades(first) => (cell != 0).then(|| low_byte(u16::from(cell.unsigned_abs()) + u16::from(first))),
            Paint::Erase { background } => (cell != 0).then_some(background),
        };
        if let Some(color) = color {
            vga.put_pixel(x + col, py, color);
        }
        col += 1;
        if col == width {
            col = 0;
            py += 1;
        }
    }
}

fn draw_icon(vga: &mut Vga, exe: &Exe, table: &At<Text>, number: usize, (x, y): (i16, i16), paint: Paint) {
    let record = exe.raw(table).as_chunks::<RECORD>().0.get(number);
    let Some([dx, dy, width, cells @ ..]) = record else {
        panic!("icons.cpp: there is no icon {number}"); // assert_failed in the original
    };
    draw_icon_pixels(vga, x + i16::from(*dx), y + i16::from(*dy), i16::from(*width), cells, paint);
}

/// `draw_item_icon` (2f71:00c7): icon of an item in one colour.
pub fn item_icon_on(vga: &mut Vga, exe: &Exe, x: i16, y: i16, item: usize, color: u8) {
    draw_icon(vga, exe, &G_ITEM_ICONS, item, (x, y), Paint::Flat(color));
}

/// `draw_item_icon_shaded` (2f71:0135): colours 169 and up.
pub fn item_icon_shaded_on(vga: &mut Vga, exe: &Exe, x: i16, y: i16, item: usize) {
    draw_icon(vga, exe, &G_ITEM_ICONS, item, (x, y), Paint::Shades(SHADES));
}

/// `erase_item_icon` (2f71:01a3): paint it in the background colour.
pub fn item_icon_erase_on(vga: &mut Vga, exe: &Exe, x: i16, y: i16, item: usize, background: u8) {
    draw_icon(vga, exe, &G_ITEM_ICONS, item, (x, y), Paint::Erase { background });
}

/// `draw_small_icon` (2f71:0210): from the table of small icons.
pub fn small_icon_on(vga: &mut Vga, exe: &Exe, x: i16, y: i16, icon: usize, color: u8) {
    draw_icon(vga, exe, &G_SMALL_ICONS, icon, (x, y), Paint::Flat(color));
}

// draw_small_icon_shaded (2f71:0280) has no caller.

/// `draw_item_icon` (2f71:00c7)
pub fn draw_item_icon(_g: &mut Game, _x: i16, _y: i16, _item: i16, _color: i16) {
    todo!()
}

/// `draw_item_icon_shaded` (2f71:0135)
pub fn draw_item_icon_shaded(_g: &mut Game, _x: i16, _y: i16, _item: i16) {
    todo!()
}

/// `erase_item_icon` (2f71:01a3)
pub fn erase_item_icon(_g: &mut Game, _x: i16, _y: i16, _item: i16) {
    todo!()
}

/// `draw_small_icon` (2f71:0210)
pub fn draw_small_icon(_g: &mut Game, _x: i16, _y: i16, _icon: i16, _color: i16) {
    todo!()
}
