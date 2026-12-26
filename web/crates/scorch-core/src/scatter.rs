//! `scatter.c`.

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub scat_x0: i16,
    pub scat_y0: i16,
    pub scat_xmax: i16,
    pub scat_ymax: i16,
    pub scat_index: u32,
    pub scat_interleave: u32,
    pub scat_end: u32,
    pub scat_totbits: i16,
    pub scat_xsmaller: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            scat_x0: 0,
            scat_y0: 0,
            scat_xmax: 0,
            scat_ymax: 0,
            scat_index: 0,
            scat_interleave: 0,
            scat_end: 0,
            scat_totbits: 0,
            scat_xsmaller: false,
        }
    }
}

/// `scatter_bit_width` (2676:0003): number of bits needed to hold x (signed).
fn scatter_bit_width(x: i16) -> i16 {
    std::iter::successors(Some(x), |x| Some(x >> 1)).take(17).take_while(|x| *x != 0).fold(0, |n, _| n + 1)
}

/// `scatter_begin` (2676:0025): set the grid, compute the X/Y bit interleave mask (wider axis gets bits first, ties
/// broken by g_scat_xsmaller), reset the index to 0 and the end to 2^totbits. Returns the end (number of index
/// states).
pub fn scatter_begin(g: &mut Game, width: i16, height: i16, xmax: i16, ymax: i16) -> u32 {
    let s = &mut g.scatter;
    (s.scat_x0, s.scat_y0, s.scat_xmax, s.scat_ymax) = (width, height, xmax, ymax);
    let (mut xbits, mut ybits) = (scatter_bit_width(xmax), scatter_bit_width(ymax));
    s.scat_totbits = xbits + ybits;
    s.scat_xsmaller = xbits < ybits;
    s.scat_index = 0;
    s.scat_end = 1 << s.scat_totbits;
    s.scat_interleave = 0;
    let mut bit = 1;
    while xbits != 0 || ybits != 0 {
        if xbits > ybits || (xbits == ybits && s.scat_xsmaller) {
            xbits -= 1;
            bit <<= 1;
        }
        if ybits > 0 && (ybits > xbits || (xbits == ybits && !s.scat_xsmaller)) {
            ybits -= 1;
            s.scat_interleave |= bit;
            bit <<= 1;
        }
    }
    s.scat_end
}

/// `scatter_set_range` (2676:0119): seek the iterator to (start, end).
pub fn scatter_set_range(g: &mut Game, start: u32, end: u32) {
    g.scatter.scat_index = start;
    g.scatter.scat_end = end;
}

/// `scatter_get_position` (2676:0143): the current raw index.
pub fn scatter_get_position(g: &mut Game) -> u32 {
    g.scatter.scat_index
}

/// `scatter_next`: advance to the next in-range cell. Returns 1 when the index has reached the end, else writes the
/// cell into *px,*py (offset by the origin) and returns 0. * WIP (30/224 under -N -v, down from a stale 35): body
/// byte-exact -- the deinterleave loop, index++, the xsmaller fold, and BOTH `if (x>=max) continue;` guards (jl-
/// proceed / jmp-trampoline, non-inverted) match the shipped code. SOLE residual is BLOCK ORDERING at the loop
/// tail: ORIG: guard2 jl 0x21c ; 0x21c jmp OUTPUT(0x221) ; 0x21e TRAMPOLINE(jmp top) ; 0x221 OUTPUT ; return 0 --
/// output OUT OF LINE after trampoline MINE: guard2 jl 0x21c ; 0x21c OUTPUT inline ; return 0 ; TRAMPOLINE at END
/// i.e. the 1995 build emits the shared continue-trampoline BEFORE the output and jumps the proceed-path over it to
/// the output; BC4 4.0 lays the output inline and puts the trampoline last. Length-neutral; the 30 diffs are all
/// the shifted output-block offset. No source lever found yet (positive `&&`/nested-if would invert the guards,
/// which is wrong; `continue`/`for(;;)` already correct) -- a genuine BC4 basic-block-ordering detail. NOT fixed by
/// the lightning else-> fall-through trick (that removed a dead jump; here both blocks exist, only the order
/// differs).
pub fn scatter_next(g: &mut Game) -> Option<(i16, i16)> {
    let s = &mut g.scatter;
    loop {
        if s.scat_index == s.scat_end {
            return None;
        }
        let (mut interleave, mut place) = (s.scat_interleave, s.scat_index);
        let (mut a, mut b) = (0, 0);
        for _ in 0..s.scat_totbits {
            let bit = i16::from(place & 1 != 0);
            if interleave & 1 != 0 {
                a = a << 1 | bit;
            } else {
                b = b << 1 | bit;
            }
            interleave >>= 1;
            place >>= 1;
        }
        s.scat_index += 1;
        if s.scat_xsmaller {
            a ^= b;
        } else {
            b ^= a;
        }
        if b < s.scat_xmax && a < s.scat_ymax {
            return Some((b + s.scat_x0, a + s.scat_y0));
        }
    }
}
