//! Numbers with 128 bits of precision, only for the functions of the FPU (sine and so on), whose results
//! are then rounded to the 64 bits of [`X87`](super::x87::X87).

use super::num::{count, exponent, high64, low64, wide};

/// `m / 2^127 * 2^exp`; the top bit of `m` is set, or `m` is 0.
#[derive(Clone, Copy, Debug)]
pub(super) struct Wide {
    pub neg: bool,
    pub exp: i32,
    pub m: u128,
}

/// 1.0 as a fixed-point number with 127 fractional bits.
const ONE: u128 = 1 << 127;

const fn constant(m: u128, exp: i32) -> Wide {
    Wide { neg: false, exp, m }
}

pub(super) const PI: Wide = constant(0xC90F_DAA2_2168_C234_C4C6_628B_80DC_1CD1, 1);
const HALF_PI: Wide = constant(0xC90F_DAA2_2168_C234_C4C6_628B_80DC_1CD1, 0);
const LN_2: Wide = constant(0xB172_17F7_D1CF_79AB_C9E3_B398_03F2_F6AF, -1);
/// pi/2 in two parts: the first 64 bits, so that a small multiple is exact, and the next 128.
const HALF_PI_1: Wide = constant(0xC90F_DAA2_2168_C234 << 64, 0);
const HALF_PI_2: Wide = constant(0xC4C6_628B_80DC_1CD1_2902_4E08_8A67_CC74, -64);

/// The upper half of the 256-bit product.
fn mul_high(a: u128, b: u128) -> u128 {
    let (ah, al) = (wide(high64(a)), wide(low64(a)));
    let (bh, bl) = (wide(high64(b)), wide(low64(b)));
    let low = al * bl;
    let (m1, m2) = (ah * bl, al * bh);
    let carry = wide(high64(low)) + wide(low64(m1)) + wide(low64(m2));
    ah * bh + wide(high64(m1)) + wide(high64(m2)) + wide(high64(carry))
}

/// Product of two fixed-point numbers up to 1.0.
fn mul_fixed(a: u128, b: u128) -> u128 {
    // both are at most 2^127, so the product has room for the shift
    mul_high(a, b) << 1
}

impl Wide {
    pub(super) const ZERO: Self = Self { neg: false, exp: 0, m: 0 };
    const ONE: Self = Self { neg: false, exp: 0, m: ONE };

    fn normal(neg: bool, exp: i32, m: u128) -> Self {
        if m == 0 {
            return Self::ZERO;
        }
        let z = m.leading_zeros();
        Self { neg, exp: exp - exponent(z), m: m << z }
    }

    pub(super) fn abs(self) -> Self {
        Self { neg: false, ..self }
    }

    pub(super) fn negate(self) -> Self {
        Self { neg: !self.neg, ..self }
    }

    pub(super) fn add(self, o: Self) -> Self {
        if self.m == 0 {
            return o;
        }
        if o.m == 0 {
            return self;
        }
        let (a, b) = if (self.exp, self.m) >= (o.exp, o.m) { (self, o) } else { (o, self) };
        let shift = count(a.exp - b.exp) + 1;
        let small = b.m.checked_shr(shift).unwrap_or(0);
        let m = if a.neg == b.neg { (a.m >> 1) + small } else { (a.m >> 1) - small };
        Self::normal(a.neg, a.exp + 1, m)
    }

    pub(super) fn sub(self, o: Self) -> Self {
        self.add(o.negate())
    }

    pub(super) fn mul(self, o: Self) -> Self {
        Self::normal(self.neg != o.neg, self.exp + o.exp + 1, mul_high(self.m, o.m))
    }

    /// `o` must not be 0. Newton's method on the reciprocal, good to about 124 bits.
    pub(super) fn div(self, o: Self) -> Self {
        // 1/o = 2^(127 - exp) / m, and 2^128 / (m / 2^64) = 2^192 / m
        let first = u128::MAX / wide(high64(o.m));
        let mut r = Self::normal(false, 62 - o.exp, first);
        let d = o.abs();
        r = r.add(r.mul(Self::ONE.sub(d.mul(r))));
        r = r.add(r.mul(Self::ONE.sub(d.mul(r))));
        let q = self.mul(r);
        Self { neg: self.neg != o.neg, ..q }
    }

    /// The fixed-point value; only for numbers from 0 to 1.
    fn fixed(self) -> u128 {
        self.m.checked_shr(count(-self.exp)).unwrap_or(0)
    }

    /// Sine and cosine for at most pi/4.
    fn sin_cos_small(self) -> (Self, Self) {
        let z = self.mul(self).fixed();
        // 1 - z/(2*3) * (1 - z/(4*5) * (1 - ...)) and 1 - z/(1*2) * (1 - z/(3*4) * (...))
        let series = |first: u128| {
            let mut t = ONE;
            for k in (0..14).rev() {
                let n = 2 * k + first;
                t = ONE - mul_fixed(z, t) / (n * (n + 1));
            }
            t
        };
        (self.mul(Self::normal(false, 0, series(2))), Self::normal(false, 0, series(1)))
    }

    /// Sine and cosine. `quarter` is the nearest multiple of pi/2.
    pub(super) fn sin_cos(self, quarter: u64) -> (Self, Self) {
        let n = Self::normal(self.neg, 127, wide(quarter));
        let r = self.sub(n.mul(HALF_PI_1)).sub(n.mul(HALF_PI_2));
        let (s, c) = r.sin_cos_small();
        let odd = if self.neg { quarter.wrapping_neg() & 3 } else { quarter & 3 };
        match odd {
            0 => (s, c),
            1 => (c, s.negate()),
            2 => (s.negate(), c.negate()),
            _ => (c.negate(), s),
        }
    }

    /// Arc tangent. `guess` is good to about 50 bits.
    pub(super) fn atan(self, guess: impl Fn(Self) -> Self) -> Self {
        if self.m == 0 {
            return self;
        }
        let x = self.abs();
        let r = if x.exp >= 0 {
            // x >= 1
            HALF_PI.sub(Self::ONE.div(x).atan_small(guess))
        } else {
            x.atan_small(guess)
        };
        Self { neg: self.neg, ..r }
    }

    fn atan_small(self, guess: impl Fn(Self) -> Self) -> Self {
        let t = if self.exp < -40 { Self::ZERO } else { guess(self) };
        // up to 1, so the guess is up to pi/4
        let (s, c) = t.sin_cos_small();
        let d = self.mul(c).sub(s).div(c.add(self.mul(s)));
        // atan(d) = d - d^3/3 for the tiny rest
        let cube = d.mul(d).mul(d);
        let third = Self::normal(cube.neg, cube.exp, cube.m / 3);
        t.add(d.sub(third))
    }

    /// Natural logarithm of a number above 0.
    pub(super) fn ln(self) -> Self {
        // x = f * 2^k with f from about 0.7 to 1.4
        let above = self.m > 0xB504_F333_F9DE_6484 << 64;
        let k = if above { self.exp + 1 } else { self.exp };
        let f = Self { neg: false, exp: self.exp - k, m: self.m };
        let z = f.sub(Self::ONE).div(f.add(Self::ONE));
        let z2 = z.mul(z).fixed();
        let mut t = 0;
        for n in (0..26).rev() {
            t = ONE / (2 * n + 1) + mul_fixed(z2, t);
        }
        // t is 1 to 1.01: one bit more than `ONE`, which still fits
        let r = z.mul(Self::normal(false, 0, t));
        let r = Self { exp: if r.m == 0 { 0 } else { r.exp + 1 }, ..r };
        let whole = Self::normal(k < 0, 127, u128::from(k.unsigned_abs()));
        whole.mul(LN_2).add(r)
    }
}
