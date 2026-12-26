//! Mountains from the `.MTN` files (`ranges.cpp`, segment 3c44).

use crate::choices::Sky;
use crate::dbgprintf::debug_printf;
use crate::environment::{DefaultLand, Land, LandGenerator, draw_dirt_pixel, set_dirt_color_mask};
use crate::exe::addresses::ranges as at;
use crate::exe::{Exe, FarPtr, Value};
use crate::firewall::assert_failed_msg;
use crate::platform::clock::Work;
use crate::platform::files::Files;
use crate::platform::num::{index, int};
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::sky::{draw_sky_pixel, set_shadow_color};
use crate::state::Game;
use crate::vgacolor::set_vga_color;

const HEADER: usize = 24;
pub const COLORS: usize = 16;

/// `MountainHeader`, with the fields that the game reads.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MountainHeader {
    /// columns
    pub width: i16,
    /// lines at the bottom that may be cut off
    pub base: i16,
    pub height: i16,
    pub colors: i16,
    /// the colour to use for dirt
    pub dirt_color: i16,
    pub dirt_mask: i16,
}

impl MountainHeader {
    /// `None` if the file has no mountain.
    #[must_use]
    pub fn read(file: &[u8]) -> Option<Self> {
        let head = file.get(..HEADER)?;
        let word = |at: usize| head.get(at..).map(i16::read);
        head.starts_with(b"MT\xbe\xef").then_some(())?;
        Some(Self {
            width: word(6)?,
            base: word(8)?,
            height: word(10)?,
            colors: word(12)?,
            dirt_color: word(16)?,
            dirt_mask: word(18)?,
        })
    }
}

/// A decoded file.
pub struct Mountain {
    pub header: MountainHeader,
    /// red, green and blue from 0 to 255
    pub palette: Vec<[u8; 3]>,
    /// from left to right, each from the bottom up
    pub columns: Vec<Vec<u8>>,
    /// bytes that are left after the last column
    pub rest: usize,
}

impl Mountain {
    #[must_use]
    pub fn decode(file: &[u8]) -> Option<Self> {
        let header = MountainHeader::read(file)?;
        let (palette, mut data) = file.get(HEADER..)?.split_at_checked(usize::try_from(header.colors).ok()? * 3)?;
        let palette = palette.as_chunks().0.to_vec();
        let mut columns = Vec::new();
        for _ in 0..header.width {
            let (count, rest) = data.split_at_checked(2)?;
            let count = usize::from(u16::read(count));
            let (pixels, rest) = rest.split_at_checked(count.div_ceil(2))?;
            columns.push(pixels.iter().flat_map(|b| [b & 15, b >> 4]).take(count).collect());
            data = rest;
        }
        Some(Self { header, palette, columns, rest: data.len() })
    }
}

/// The condition in `mountain_find_file` (3c44:0676): only the files that came with the game count, by name and size.
#[must_use]
pub fn is_valid(exe: &Exe, name: &str, data: &[u8]) -> bool {
    let known = exe.raw(&at::G_MOUNTAIN_FILES).as_chunks::<8>().0;
    let known = known.iter().any(|[pointer @ .., a, b, c, d]| {
        exe.text_at(FarPtr::read(pointer)).eq_ignore_ascii_case(name.as_bytes())
            && usize::try_from(i32::from_le_bytes([*a, *b, *c, *d])) == Ok(data.len())
    });
    known && MountainHeader::read(data).is_some()
}

/// The names of all valid files.
#[must_use]
pub fn valid_files<'a>(exe: &Exe, files: &'a Files) -> Vec<&'a str> {
    files.iter().filter(|(name, data)| is_valid(exe, name, data)).map(|(name, _)| name).collect()
}

pub struct State {
    /// -1 = not counted yet
    pub mountain_count: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { mountain_count: exe.get(&at::G_MOUNTAIN_COUNT) }
    }
}

/// `ScannedMountain` in `land.h`: a land from an MTN file.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct ScannedMountain {
    pub land: Land,
    pub file_name: Option<Vec<u8>>,
}

impl ScannedMountain {
    /// `mountain_choose_random` (3c44:05d6), with `mountain_set_file` (3c44:056a)
    pub fn choose_random(&mut self, g: &mut Game) {
        let count = mountain_count(g);
        let n = g.random.random_below(count);
        self.file_name = mountain_find_file(g, Some(n));
    }

    /// The file, unless a cavern is wanted. A damaged one counts as missing; the original would draw what it finds.
    fn open(&self, g: &Game) -> Option<Mountain> {
        if g.game.is_cavern {
            return None;
        }
        let name = String::from_utf8_lossy(self.file_name.as_deref()?);
        g.machine.files.get(&name).and_then(Mountain::decode)
    }
}

/// How many lines a mountain that is too high loses at the bottom: an even number.
///
/// `height * 95` does not fit into 16 bits in the high modes. It wraps in the original too, so there the product is wrong.
fn lines_to_cut(header: &MountainHeader, height: i16) -> i16 {
    let (most, limit) = (height * 4 / 5, height.wrapping_mul(95) / 100);
    if most >= header.height {
        return 0;
    }
    let mut cut = header.height - most;
    if cut > header.base {
        cut = header.base;
        if limit < header.height - cut {
            cut = header.height - limit;
        }
    }
    cut + (cut & 1)
}

impl LandGenerator for ScannedMountain {
    const IS_FILE: bool = true;

    fn land(&mut self) -> &mut Land {
        &mut self.land
    }

    /// `mountain_draw` (3c44:0004). The original reads the file while it draws; each `fread` costs its time here too.
    fn draw(&mut self, g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
        let Some(Mountain { header, palette, columns, .. }) = self.open(g) else {
            DefaultLand::default().paint(g, left, bottom, right, top);
            return;
        };
        g.spend(Work::FileRead);
        let width = right - left + 1;
        // wide enough: a random part of the mountain
        let mut skip = 0;
        if width <= header.width {
            skip = (g.random.random_unit() * x87(header.width - width - 1)).trunc_to_i16();
        }
        let cut = lines_to_cut(&header, bottom - top + 1);
        set_dirt_color_mask(g, header.dirt_mask);
        let black = g.game.cfg_sky == Sky::Black;
        for (i, rgb) in (0..).zip(palette) {
            g.spend(Work::FileRead);
            let [red, green, blue] = rgb.map(|c| i16::from(c >> 2));
            if i == header.dirt_color {
                (g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue) = (red, green, blue);
            }
            if black {
                set_shadow_color(g, i + 88, red >> 1, green >> 1, blue >> 1, false);
            } else {
                set_vga_color(g, i + 88, red, green, blue);
            }
        }
        let (red, green, blue) = (g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue);
        if black {
            set_shadow_color(g, 80, red >> 1, green >> 1, blue >> 1, false);
        } else {
            set_vga_color(g, 80, red, green, blue);
        }
        for _ in 0..skip {
            g.spend(Work::FileRead);
        }
        // too narrow: back and forth
        let columns = &columns[index(skip)..];
        let there = columns.iter();
        let back = columns.iter().rev().skip(1);
        let again = back.chain(columns.iter().skip(1)).cycle();
        for (x, column) in (left..=right).zip(there.chain(again)) {
            draw_mountain_column(g, x, column, cut, bottom, top);
        }
    }
}

/// One column: the mountain from the bottom up, then sky. The original has this part twice.
fn draw_mountain_column(g: &mut Game, x: i16, column: &[u8], cut: i16, bottom: i16, top: i16) {
    g.spend(Work::FileRead);
    for (i, pair) in (0..).zip(column.chunks(2)) {
        g.spend(Work::FileRead);
        if 2 * i >= cut {
            for (y, color) in (2 * i..).zip(pair) {
                g.put_pixel(x, bottom - y + cut, i16::from(*color) + 88);
            }
        }
    }
    let mut y = bottom - int(column.len()) + cut + 1;
    // at least three lines of dirt
    if bottom - 2 < y {
        for y in (bottom - 2..=bottom).rev() {
            draw_dirt_pixel(g, x, y);
        }
        y = bottom - 3;
    }
    for y in (top..=y).rev() {
        draw_sky_pixel(g, x, y);
    }
}

/// `mountain_find_file` (3c44:0676): the name of valid file `n`; without a number it only counts them.
fn mountain_find_file(g: &mut Game, n: Option<i16>) -> Option<Vec<u8>> {
    let files = g.machine.files.iter().filter(|(name, _)| name.ends_with(".MTN"));
    let files: Vec<_> = files.map(|(name, data)| (name.as_bytes().to_vec(), is_valid(g.exe, name, data))).collect();
    let mut count = 0;
    for (name, valid) in files {
        g.spend(Work::FileRead);
        if valid {
            if n == Some(count) {
                return Some(name);
            }
            count += 1;
        }
    }
    if n.is_some() {
        assert_failed_msg(g, &at::LIT_13, 250, g.exe.text(&at::LIT_14));
    } else {
        g.ranges.mountain_count = count;
    }
    let text = format(g.exe.text(&at::LIT_15), &[g.ranges.mountain_count.into()]);
    debug_printf(g, &text);
    None
}

/// `mountain_count` (3c44:07ec)
pub fn mountain_count(g: &mut Game) -> i16 {
    if g.ranges.mountain_count < 0 {
        mountain_find_file(g, None);
    }
    g.ranges.mountain_count
}

#[cfg(test)]
mod tests {
    use super::Mountain;

    /// Two columns with 3 and 0 pixels, one colour, one byte too many.
    #[test]
    fn small_mountain() {
        let mut f = b"MT\xbe\xef\0\x01".to_vec();
        for v in [2_i16, 0, 3, 1, 0, 0, 0, 0, 0] {
            f.extend(v.to_le_bytes());
        }
        f.extend([10, 20, 30, 3, 0, 0x21, 0xf3, 0, 0, 99]);
        let m = Mountain::decode(&f).expect("a mountain");
        assert_eq!(m.columns, [vec![1, 2, 3], vec![]]);
        assert_eq!((m.palette, m.rest), (vec![[10, 20, 30]], 1));
        assert!(Mountain::decode(&f[..f.len() - 4]).is_none());
    }
}
