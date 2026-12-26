//! Icons of the items and the control panel (`drawicon.c`, segment 2f71).

use crate::exe::addresses::drawicon::{G_ITEM_ICONS, G_SMALL_ICONS};
use crate::exe::{At, Exe, Text};
use crate::platform::num::{byte, index, low_byte};
use crate::state::Game;

/// x offset, y offset, width, pixels
const RECORD: usize = 125;
/// marks the end of the pixels
const END: i8 = -99;
/// first colour of the shaded icons
pub const SHADES: u8 = 169;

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

/// The two tables
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Icon {
    Item(usize),
    Small(usize),
}

/// `draw_icon_pixels` (2f71:0000)
fn draw_icon_pixels(x: i16, y: i16, width: i16, cells: &[u8], paint: Paint, mut plot: impl FnMut(i16, i16, u8)) {
    let (mut col, mut py) = (0, y);
    for cell in cells.iter().map(|c| i8::from_le_bytes([*c])).take_while(|c| *c != END) {
        let color = match paint {
            Paint::Flat(color) => (cell > 0).then_some(color),
            Paint::Shades(first) => (cell != 0).then(|| low_byte(u16::from(cell.unsigned_abs()) + u16::from(first))),
            Paint::Erase { background } => (cell != 0).then_some(background),
        };
        if let Some(color) = color {
            plot(x + col, py, color);
        }
        col += 1;
        if col == width {
            col = 0;
            py += 1;
        }
    }
}

/// An icon without the game around it
pub fn draw_icon(exe: &Exe, icon: Icon, x: i16, y: i16, paint: Paint, plot: impl FnMut(i16, i16, u8)) {
    let (table, number): (&At<Text>, _) = match icon {
        Icon::Item(n) => (&G_ITEM_ICONS, n),
        Icon::Small(n) => (&G_SMALL_ICONS, n),
    };
    let record = exe.raw(table).as_chunks::<RECORD>().0.get(number);
    let Some([dx, dy, width, cells @ ..]) = record else {
        panic!("icons.cpp: there is no icon {number}"); // assert_failed in the original
    };
    draw_icon_pixels(x + i16::from(*dx), y + i16::from(*dy), i16::from(*width), cells, paint, plot);
}

fn draw(g: &mut Game, icon: Icon, x: i16, y: i16, paint: Paint) {
    draw_icon(g.exe, icon, x, y, paint, |x, y, color| g.put_pixel(x, y, color.into()));
}

/// `draw_item_icon` (2f71:00c7): icon of an item in one colour.
pub fn draw_item_icon(g: &mut Game, x: i16, y: i16, item: i16, color: i16) {
    draw(g, Icon::Item(index(item)), x, y, Paint::Flat(byte(color)));
}

/// `draw_item_icon_shaded` (2f71:0135): colours 169 and up.
pub fn draw_item_icon_shaded(g: &mut Game, x: i16, y: i16, item: i16) {
    draw(g, Icon::Item(index(item)), x, y, Paint::Shades(SHADES));
}

/// `erase_item_icon` (2f71:01a3): paint it in the background colour.
pub fn erase_item_icon(g: &mut Game, x: i16, y: i16, item: i16) {
    let background = byte(g.gfxvars.color_panel);
    draw(g, Icon::Item(index(item)), x, y, Paint::Erase { background });
}

/// `draw_small_icon` (2f71:0210): from the table of small icons.
pub fn draw_small_icon(g: &mut Game, x: i16, y: i16, icon: i16, color: i16) {
    draw(g, Icon::Small(index(icon)), x, y, Paint::Flat(byte(color)));
}

// draw_small_icon_shaded (2f71:0280) has no caller.
