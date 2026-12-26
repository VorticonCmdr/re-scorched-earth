//! A picture that appears or vanishes pixel by pixel (`dissolve.c`, segment 265a): a shift register visits each place once.

use crate::exe::addresses::dissolve::G_LFSR_TAPS;
use crate::platform::num::{low16, signed, unsigned};
use crate::state::Game;
use crate::table::Table;

/// `dissolve_bit_width` (265a:0005): number of bits needed to hold x.
fn dissolve_bit_width(x: i16) -> u32 {
    u16::BITS - unsigned(x).leading_zeros()
}

/// The places of the grid without (0, 0), in the order of the register.
fn places(g: &Game, width: i16, height: i16) -> impl Iterator<Item = (i16, i16)> + use<> {
    let (xbits, ybits) = (dissolve_bit_width(width), dissolve_bit_width(height));
    let taps = Table::from(g.exe.all(&G_LFSR_TAPS))[signed(low16(xbits + ybits))];
    let step = move |v: u32| if v & 1 != 0 { v >> 1 ^ taps } else { v >> 1 };
    std::iter::successors(Some(1), move |v| Some(step(*v)))
        .map(move |v: u32| (signed(low16(v >> ybits)), signed(low16(v & ((1 << ybits) - 1)))))
        .filter(move |(x, y)| *x < width && *y < height)
}

/// `dissolve_all` (265a:0027): each place of the grid once, (0, 0) at the end.
pub fn dissolve_all(g: &mut Game, width: i16, height: i16, mut plot: impl FnMut(&mut Game, i16, i16)) {
    let count = i32::from(width) * i32::from(height) - 1;
    for (x, y) in places(g, width, height).take(usize::try_from(count).unwrap_or_default()) {
        plot(g, x, y);
    }
    plot(g, 0, 0);
}

/// `dissolve_some` (265a:00fb): stops after `count` places, and never reaches (0, 0).
pub fn dissolve_some(g: &mut Game, width: i16, height: i16, count: i16, mut plot: impl FnMut(&mut Game, i16, i16)) {
    // the original looks at `count` after each state of the register, and the first one is always a place of the grid
    for (x, y) in places(g, width, height).take(usize::try_from(count.max(1)).unwrap_or_default()) {
        plot(g, x, y);
    }
}
