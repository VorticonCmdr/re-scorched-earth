//! Shows that everything is read from the original files: the font, the icons and a mountain. Not part of the game;
//! it goes away when the game itself starts.

use crate::drawicon::{ITEMS, Icon, Paint, SHADES, SMALL_ICONS, draw_icon};
use crate::exe::Exe;
use crate::font::Glyph;
use crate::platform::files::Files;
use crate::platform::host::{Frame, Host, InputEvent};
use crate::platform::vga::{Mode, Vga};
use crate::ranges::{COLORS, Mountain, valid_files};

const TEXT: u8 = 1;
const DIM: u8 = 2;
/// first colour of the mountain, as in the game
const LAND: u8 = 88;
/// height of the part with the mountain
const LAND_LINES: usize = 230;

/// What the picture shows.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct View {
    mountain: usize,
    /// first column
    left: usize,
}

fn write(vga: &mut Vga, exe: &Exe, mut x: i16, y: i16, text: &str, color: u8) {
    for c in text.bytes() {
        let g = Glyph::new(exe, c);
        g.draw(vga, x, y, color);
        x += i16::from(g.width) + 1;
    }
}

#[must_use]
pub fn draw(exe: &Exe, files: &Files, view: View) -> Frame {
    let mut vga = Vga::default();
    vga.set_color(TEXT, [63, 63, 63]);
    vga.set_color(DIM, [30, 40, 50]);
    for (i, shade) in (SHADES..SHADES + 40).zip(0_u8..) {
        vga.set_color(i, [63 - shade, 30 + shade / 2, 10 + shade]);
    }
    write(&mut vga, exe, 4, 3, "Font", DIM);
    let (mut x, mut y) = (4, 17);
    for c in 0..=255 {
        let g = Glyph::new(exe, c);
        if g.width > 0 {
            if x + 13 > 356 {
                (x, y) = (4, y + 14);
            }
            g.draw(&mut vga, x, y, TEXT);
            x += 13;
        }
    }
    y += 17;
    write(&mut vga, exe, 4, y, "Icons", DIM);
    let mut place = (0_i16..).map(|n| (4 + n % 25 * 14, y + 14 + n / 25 * 14));
    for (item, (x, y)) in (0..ITEMS).zip(&mut place) {
        draw_icon(exe, Icon::Item(item), x, y, Paint::Shades(SHADES), |x, y, c| vga.put_pixel(x, y, c));
    }
    for (icon, (x, y)) in (0..SMALL_ICONS).zip(&mut place) {
        draw_icon(exe, Icon::Small(icon), x, y, Paint::Flat(TEXT), |x, y, c| vga.put_pixel(x, y, c));
    }
    let names = valid_files(exe, files);
    let name = names.get(view.mountain).copied();
    y += 60;
    write(&mut vga, exe, 4, y, name.unwrap_or("No mountains"), DIM);
    if let Some(m) = name.and_then(|n| files.get(n)).and_then(Mountain::decode) {
        for (i, [r, g, b]) in (LAND..).zip(m.palette.iter().take(COLORS)) {
            vga.set_color(i, [r >> 2, g >> 2, b >> 2]);
        }
        let base = usize::try_from(m.header.base).unwrap_or_default();
        let height = usize::try_from(m.header.height).unwrap_or_default();
        let cut = height.saturating_sub(LAND_LINES).min(base);
        for (x, column) in (0..Mode::X360.width.cast_signed()).zip(m.columns.iter().skip(view.left)) {
            for (y, c) in (0..Mode::X360.height.cast_signed()).rev().zip(column.iter().skip(cut).take(LAND_LINES)) {
                vga.put_pixel(x, y, LAND + c);
            }
        }
    }
    vga.frame()
}

impl View {
    /// Up and down choose a mountain, left and right move it.
    fn key(&mut self, exe: &Exe, files: &Files, scan: u8) {
        let names = valid_files(exe, files);
        let last = names.len().saturating_sub(1);
        let width = names.get(self.mountain).and_then(|n| files.get(n)).and_then(Mountain::decode);
        let end = width.map_or(0, |m| m.columns.len().saturating_sub(usize::from(Mode::X360.width)));
        match scan {
            0x48 => *self = Self { mountain: self.mountain.saturating_sub(1), left: 0 },
            0x50 => *self = Self { mountain: (self.mountain + 1).min(last), left: 0 },
            0x4b => self.left = self.left.saturating_sub(40),
            0x4d => self.left = (self.left + 40).min(end),
            _ => {}
        }
    }
}

/// Never returns: the worker of the browser stays in here.
pub fn run(exe: &Exe, files: &Files, host: &mut impl Host) -> ! {
    let mut view = View::default();
    host.present(&draw(exe, files, view));
    let mut time = 0;
    loop {
        time += 16_000_000;
        host.sync(time);
        while let Some(event) = host.poll_input(0) {
            if let InputEvent::Key { scan, pressed: true, .. } = event {
                view.key(exe, files, scan);
                host.present(&draw(exe, files, view));
            }
        }
    }
}
