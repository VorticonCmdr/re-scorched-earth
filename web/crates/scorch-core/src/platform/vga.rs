//! Video memory and palette of all nine graphics modes.
//!
//! 360x480 follows the original's own code (`x360mode.asm`), the others follow Fastgraph 4.02. Coordinates outside
//! of the screen land somewhere in the memory, except for points and lines in the Fastgraph modes.

use super::host::Frame;
use super::num::{byte, unsigned};

const PLANE: usize = 0x10000;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Memory {
    /// 4 planes of 64 KB with this many bytes in a row
    Planes { row: u16 },
    /// one byte after the other, with this many in a row
    Linear { row: usize },
}

/// A graphics mode, with the number that Fastgraph has for it (0 for the game's own 360x480).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Mode {
    pub width: u16,
    pub height: u16,
    memory: Memory,
    /// nanoseconds from one vertical retrace to the next
    pub frame: u64,
}

const NS: u64 = 1_000_000_000;
const HZ_70: u64 = NS * 800 * 449 / 25_175_000;
const HZ_60: u64 = NS * 800 * 525 / 25_175_000;

impl Mode {
    /// 360x480, `x360_set_mode` (4d6e:0002)
    pub const X360: Self =
        Self { width: 360, height: 480, memory: Memory::Planes { row: 90 }, frame: NS * 896 * 527 / 28_322_000 };

    /// `fg_setmode`; `None` for a mode that the game does not have.
    #[must_use]
    pub fn fastgraph(number: i16) -> Option<Self> {
        let planes = |height, frame| Self { width: 320, height, memory: Memory::Planes { row: 80 }, frame };
        let linear =
            |width: u16, height, frame| Self { width, height, memory: Memory::Linear { row: width.into() }, frame };
        Some(match number {
            0x13 => linear(320, 200, HZ_70),
            0x15 => planes(400, HZ_70),
            0x16 => planes(240, HZ_60),
            0x17 => planes(480, HZ_60),
            0x18 => linear(640, 400, HZ_70),
            0x19 => linear(640, 480, HZ_60),
            0x1a => linear(800, 600, HZ_60),
            0x1b => linear(1024, 768, HZ_60),
            _ => return None,
        })
    }

    fn bytes(self) -> usize {
        match self.memory {
            Memory::Planes { .. } => 4 * PLANE,
            Memory::Linear { row } => (row * usize::from(self.height)).next_multiple_of(PLANE),
        }
    }
}

/// Where a rectangle begins.
#[derive(Clone, Copy)]
struct Place {
    plane: u16,
    offset: usize,
}

/// A saved rectangle. The pixels lie row by row; the original has them in another order, which nothing looks at.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Image {
    pub width: u16,
    pub height: u16,
    pub pixels: Vec<u8>,
}

pub struct Vga {
    mode: Mode,
    memory: Vec<u8>,
    /// 256 colours with red, green and blue from 0 to 63
    dac: [u8; 768],
    overscan: u8,
    /// Something was drawn since the last `frame`.
    pub changed: bool,
}

impl Default for Vga {
    fn default() -> Self {
        Self { mode: Mode::X360, memory: vec![0; Mode::X360.bytes()], dac: [0; 768], overscan: 0, changed: true }
    }
}

impl Vga {
    /// Changes the mode and clears the memory.
    pub fn set_mode(&mut self, mode: Mode) {
        self.mode = mode;
        self.memory = vec![0; mode.bytes()];
        self.changed = true;
    }

    #[must_use]
    pub const fn mode(&self) -> Mode {
        self.mode
    }

    /// The 16-bit registers of the original wrap.
    fn place(&self, x: i16, y: i16) -> Place {
        let (x, y) = (unsigned(x), unsigned(y));
        match self.mode.memory {
            Memory::Planes { row } => Place { plane: x & 3, offset: y.wrapping_mul(row).wrapping_add(x >> 2).into() },
            Memory::Linear { row } => {
                let signed =
                    |v: u16| if v >= 0x8000 { self.memory.len() - usize::from(v.wrapping_neg()) } else { v.into() };
                let y = if y >= 0x8000 {
                    self.memory.len() * row - usize::from(y.wrapping_neg()) * row
                } else {
                    usize::from(y) * row
                };
                Place { plane: 0, offset: (y + signed(x)) % self.memory.len() }
            }
        }
    }

    /// The same for `fg_rect` and `fg_getpixel`. In 320x200 they multiply with 320 by swapping the bytes of `y`, which is
    /// only right from 0 to 255.
    fn swapped_place(&self, x: i16, y: i16) -> Place {
        if self.mode.memory != (Memory::Linear { row: 320 }) {
            return self.place(x, y);
        }
        let y = unsigned(y).swap_bytes();
        Place { plane: 0, offset: y.wrapping_add(y >> 2).wrapping_add(unsigned(x)).into() }
    }

    /// The address of a pixel of a rectangle: the original calculates the first address and goes on from there.
    fn address(&self, start: Place, column: u16, line: u16) -> usize {
        match self.mode.memory {
            Memory::Planes { row } => {
                let plane = usize::from(start.plane) + usize::from(column);
                (plane & 3) * PLANE + (start.offset + (plane >> 2) + usize::from(line) * usize::from(row)) % PLANE
            }
            Memory::Linear { row } => {
                (start.offset + usize::from(column) + usize::from(line) * row) % self.memory.len()
            }
        }
    }

    fn set(&mut self, address: usize, color: u8) {
        self.memory[address] = color;
        self.changed = true;
    }

    fn is_visible(&self, x: i16, y: i16) -> bool {
        unsigned(x) < self.mode.width && unsigned(y) < self.mode.height
    }

    /// `x360_put_pixel` (4d6e:004a)
    pub fn put_pixel(&mut self, x: i16, y: i16, color: u8) {
        self.set(self.address(self.place(x, y), 0, 0), color);
    }

    /// `fg_point`: only on the screen
    pub fn point(&mut self, x: i16, y: i16, color: u8) {
        if self.is_visible(x, y) {
            self.put_pixel(x, y, color);
        }
    }

    /// `x360_get_pixel` (4d6e:007d), `fg_getpixel`
    #[must_use]
    pub fn get_pixel(&self, x: i16, y: i16) -> u8 {
        self.memory[self.address(self.swapped_place(x, y), 0, 0)]
    }

    /// `x360_hline` (4d6e:00ae). If the ends are swapped, the original begins in the right column but in the plane of
    /// the wrong end.
    pub fn x360_hline(&mut self, x1: i16, x2: i16, y: i16, color: u8) {
        let mut start = self.place(signed_min(x1, x2), y);
        start.plane = unsigned(x1) & 3;
        for i in 0..=unsigned(x1).abs_diff(unsigned(x2)) {
            self.set(self.address(start, i, 0), color);
        }
    }

    /// `x360_vline` (4d6e:0106) goes down from `y1`, even if `y2` is higher.
    pub fn x360_vline(&mut self, x: i16, y1: i16, y2: i16, color: u8) {
        self.fill(x, y1, 1, rows(y1, y2), color);
    }

    /// `fg_draw` along one axis: only on the screen
    pub fn draw(&mut self, (x1, y1): (i16, i16), (x2, y2): (i16, i16), color: u8) {
        let last = |n: u16| i16::try_from(n - 1).unwrap_or(i16::MAX);
        let (right, bottom) = (last(self.mode.width), last(self.mode.height));
        for y in y1.min(y2).max(0)..=y1.max(y2).min(bottom) {
            for x in x1.min(x2).max(0)..=x1.max(x2).min(right) {
                self.put_pixel(x, y, color);
            }
        }
    }

    /// `x360_fill_box` (4d6e:0256) and `fg_rect`: from (`x1`, `y1`) to the right and down
    pub fn fill_box(&mut self, x1: i16, y1: i16, x2: i16, y2: i16, color: u8) {
        self.fill(x1, y1, rows(x1, x2), rows(y1, y2), color);
    }

    fn fill(&mut self, x: i16, y: i16, width: u16, height: u16, color: u8) {
        let start = self.swapped_place(x, y);
        for line in 0..height {
            for column in 0..width {
                self.set(self.address(start, column, line), color);
            }
        }
    }

    /// `x360_get_image` (4d6e:0150), `fg_getimage`
    #[must_use]
    pub fn get_image(&self, x1: i16, y1: i16, x2: i16, y2: i16) -> Image {
        let (width, height, start) = (rows(x1, x2), rows(y1, y2), self.place(x1, y1));
        let pixel = |line, column| self.memory[self.address(start, column, line)];
        let pixels = (0..height).flat_map(|line| (0..width).map(move |column| pixel(line, column))).collect();
        Image { width, height, pixels }
    }

    /// `x360_put_image` (4d6e:01a7), `fg_putimage`
    pub fn put_image(&mut self, x: i16, y: i16, image: &Image) {
        let mut start = self.place(x, y);
        if x < 0 && self.mode != Mode::X360 && matches!(self.mode.memory, Memory::Planes { .. }) {
            // Fastgraph shifts the sign in here, but nowhere else.
            start.offset = (start.offset + 0xc000) % PLANE;
        }
        let mut pixels = image.pixels.iter();
        for line in 0..image.height {
            for column in 0..image.width {
                self.set(self.address(start, column, line), pixels.next().copied().unwrap_or_default());
            }
        }
    }

    pub fn set_color(&mut self, index: u8, rgb: [u8; 3]) {
        for (d, c) in self.dac.iter_mut().skip(usize::from(index) * 3).zip(rgb) {
            *d = c & 63;
        }
        self.changed = true;
    }

    /// The colour around the picture. The page does not show it.
    pub fn set_overscan(&mut self, index: u8) {
        self.overscan = index;
    }

    #[must_use]
    pub const fn overscan(&self) -> u8 {
        self.overscan
    }

    #[must_use]
    pub fn color(&self, index: u8) -> [u8; 3] {
        let at = usize::from(index) * 3;
        [self.dac[at], self.dac[at + 1], self.dac[at + 2]]
    }

    /// What the monitor shows.
    pub fn frame(&mut self) -> Frame {
        self.changed = false;
        Frame { width: self.mode.width, height: self.mode.height, pixels: self.pixels(), palette: self.dac }
    }

    /// The visible pixels, line by line.
    #[must_use]
    pub fn pixels(&self) -> Vec<u8> {
        let (width, height) = (self.mode.width, self.mode.height);
        let start = Place { plane: 0, offset: 0 };
        let pixel = |line, column| self.memory[self.address(start, column, line)];
        (0..height).flat_map(|line| (0..width).map(move |column| pixel(line, column))).collect()
    }

    /// The whole memory, for comparisons with the original.
    #[must_use]
    pub fn memory_mut(&mut self) -> &mut [u8] {
        self.changed = true;
        &mut self.memory
    }

    #[must_use]
    pub fn memory(&self) -> &[u8] {
        &self.memory
    }
}

/// The lower one of two coordinates as `unsigned`, as the assembler code compares them.
fn signed_min(a: i16, b: i16) -> i16 {
    if unsigned(b) < unsigned(a) { b } else { a }
}

/// Lines from `a` to `b`. The original counts with 16 bits: it stops at 65535 here instead of 0 for 65536.
fn rows(a: i16, b: i16) -> u16 {
    unsigned(a).abs_diff(unsigned(b)).saturating_add(1)
}

/// The driver takes an `int`, the memory a byte.
#[must_use]
pub const fn color_byte(color: i16) -> u8 {
    byte(color)
}

#[cfg(test)]
mod tests {
    use super::{Mode, Vga};

    #[test]
    fn coordinates_wrap_as_in_video_memory() {
        let mut v = Vga::default();
        v.put_pixel(360, 7, 9);
        assert_eq!(v.get_pixel(0, 8), 9);
        v.put_pixel(5, -1, 3);
        assert_eq!(v.get_pixel(5, -1), 3);
        assert!(v.frame().pixels.iter().filter(|p| **p != 0).eq([9_u8].iter()));
    }

    /// The numbers come from the original library in the oracle.
    #[test]
    fn fastgraph_modes() {
        let first = |v: &Vga, planar: bool| {
            let at = |i: usize| if planar { v.memory()[(i & 3) * 0x10000 + (i >> 2)] } else { v.memory()[i] };
            (0..v.memory().len()).find(|i| at(*i) != 0).map(|i| (i % 320, i / 320))
        };
        let mode = |n| {
            let mut v = Vga::default();
            v.set_mode(Mode::fastgraph(n).expect("mode"));
            v
        };
        let mut v = mode(0x13);
        v.draw((300, 3), (700, 3), 5);
        v.point(320, 3, 5);
        assert_eq!(v.memory().iter().filter(|p| **p == 5).count(), 20);
        let mut v = mode(0x13);
        v.fill_box(10, -3, 20, -3, 5);
        assert_eq!(first(&v, false), Some((72, 49)));
        let mut v = mode(0x16);
        v.fill_box(-5, 10, 5, 12, 5);
        assert_eq!(first(&v, true), Some((251, 214)));
        let mut v = mode(0x16);
        let mut image = v.get_image(10, 10, 20, 13);
        image.pixels.fill(5);
        v.put_image(-5, 10, &image);
        assert_eq!(first(&v, true), Some((315, 9)));
        let mut v = mode(0x16);
        v.put_image(10, -2, &image);
        assert_eq!(v.memory()[2 * 0x10000 + 0xffff - 159 + 2], 5);
    }
}
