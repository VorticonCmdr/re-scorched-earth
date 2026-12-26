//! Plasma textures for blasts (`plasma.cpp`, segment 3869).
//!
//! `make_plasma_disc` (3869:0008), `plasma_disc_pixel` (3869:01a0) and `draw_plasma_disc` (3869:01e5) have no caller.

use crate::exe::Exe;
use crate::platform::num::{index, low_byte, low_word, unsigned};
use crate::random::Random;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    /// size and number of values of the last texture
    pub pd_w: i16,
    pub pd_h: i16,
    pub pd_range: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { pd_w: 0, pd_h: 0, pd_range: 0 }
    }
}

/// `make_plasma_texture` (3869:0081): random corners, then subdivide. The result is empty if the texture is over 64K.
pub fn make_plasma_texture(g: &mut Game, w: i16, h: i16, range: i16) -> Table<u8> {
    if i32::from(w) * i32::from(h) > 0xffff {
        return Table::default();
    }
    (g.plasma.pd_w, g.plasma.pd_h, g.plasma.pd_range) = (w, h, range);
    let width = index(w);
    let mut t = Texture { texels: vec![0; width * index(h)], width, range, random: &mut g.random };
    for (x, y) in [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)] {
        let v = t.random.random_below(range);
        t.set((x, y), v);
    }
    t.plasma_subdivide((0, 0), (w - 1, h - 1));
    t.texels.into()
}

struct Texture<'a> {
    texels: Vec<u8>,
    width: usize,
    range: i16,
    random: &'a mut Random,
}

type Point = (i16, i16);

impl Texture<'_> {
    fn get(&self, (x, y): Point) -> i16 {
        self.texels[index(x) + index(y) * self.width].into()
    }

    fn set(&mut self, (x, y): Point, v: i16) {
        self.texels[index(x) + index(y) * self.width] = low_byte(unsigned(v));
    }

    /// `plasma_subdivide` (3869:0266): edge middles, centre, then the four quarters
    fn plasma_subdivide(&mut self, (x1, y1): Point, (x2, y2): Point) {
        if x2 - x1 < 2 && y2 - y1 < 2 {
            return;
        }
        let (mx, my) = ((x1 + x2) >> 1, (y1 + y2) >> 1);
        self.plasma_edge_middle((x1, y1), (mx, y1), (x2, y1));
        self.plasma_edge_middle((x2, y1), (x2, my), (x2, y2));
        self.plasma_edge_middle((x1, y2), (mx, y2), (x2, y2));
        self.plasma_edge_middle((x1, y1), (x1, my), (x1, y2));
        let corners = self.get((x1, y1)) + self.get((x2, y1)) + self.get((x2, y2)) + self.get((x1, y2));
        self.set((mx, my), (corners + 2) >> 2);
        self.plasma_subdivide((x1, y1), (mx, my));
        self.plasma_subdivide((mx, y1), (x2, my));
        self.plasma_subdivide((mx, my), (x2, y2));
        self.plasma_subdivide((x1, my), (mx, y2));
    }

    /// `plasma_edge_middle` (3869:03c1): average of the ends, plus or minus up to the length of the edge; points
    /// already set are left alone.
    fn plasma_edge_middle(&mut self, a: Point, middle: Point, b: Point) {
        if self.get(middle) != 0 {
            return;
        }
        let length = i32::from(a.0.abs_diff(b.0)) + i32::from(a.1.abs_diff(b.1));
        let change = i32::from(self.random.random_below(low_word((length * 2).into()))) - length;
        let average = (self.get(a) + self.get(b) + 1) >> 1;
        let v = (change + i32::from(average)).min(i32::from(self.range) - 1).max(0);
        self.set(middle, low_word(v.into()));
    }
}
