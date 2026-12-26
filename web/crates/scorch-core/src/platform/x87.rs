//! The 80-bit numbers of the 387.
//!
//! The original keeps a value in 80 bits until C assigns it to a `double`. Here too: an expression is
//! calculated with [`X87`], and `f64::from(...)` stands where the C code stores.
//!
//! ```
//! use scorch_core::platform::x87::X87;
//! // C: double third = x / 3.0;
//! let x = 1.0_f64;
//! let third = f64::from(X87::from(x) / X87::from(3.0));
//! assert_eq!(third, 1.0 / 3.0);
//! ```

use super::num::{count, exponent, high64, low_long, low_word, low64, wide, with_sign};
use super::wide::{self, Wide};
use std::cmp::Ordering;
use std::ops::{Add, Div, Mul, Neg, Sub};

/// Exponent of infinity (`man` is the top bit only) and of "not a number" (anything else).
const SPECIAL: i32 = 0x4000;

/// `man / 2^63 * 2^exp`; the top bit of `man` is set, or the number is 0. Rounding is to nearest, ties to even.
#[derive(Clone, Copy, Debug)]
pub struct X87 {
    neg: bool,
    exp: i32,
    man: u64,
}

const TOP: u64 = 1 << 63;

/// A number on the stack of the coprocessor.
#[must_use]
pub fn x87(v: impl Into<X87>) -> X87 {
    v.into()
}

impl X87 {
    pub const ZERO: Self = Self { neg: false, exp: 0, man: 0 };
    const NAN: Self = Self { neg: true, exp: SPECIAL, man: 3 << 62 };

    const fn infinity(neg: bool) -> Self {
        Self { neg, exp: SPECIAL, man: TOP }
    }

    const fn is_special(self) -> bool {
        self.exp == SPECIAL
    }

    #[must_use]
    pub const fn is_nan(self) -> bool {
        self.is_special() && self.man != TOP
    }

    #[must_use]
    pub const fn is_infinite(self) -> bool {
        self.is_special() && self.man == TOP
    }

    /// Rounds `m / 2^127 * 2^exp` to 64 bits. `more`: there are further bits below `m`.
    fn round(neg: bool, exp: i32, m: u128, more: bool) -> Self {
        if m == 0 {
            return Self { neg, ..Self::ZERO };
        }
        let z = m.leading_zeros();
        let m = m << z;
        let mut exp = exp - exponent(z);
        let (mut man, rest) = (high64(m), low64(m));
        if rest > TOP || (rest == TOP && (more || man & 1 == 1)) {
            man = man.wrapping_add(1);
            if man == 0 {
                man = TOP;
                exp += 1;
            }
        }
        if exp >= SPECIAL {
            return Self::infinity(neg);
        }
        if exp < -0x3FFE {
            return Self { neg, ..Self::ZERO };
        }
        Self { neg, exp, man }
    }

    fn from_wide(w: Wide) -> Self {
        Self::round(w.neg, w.exp, w.m, true)
    }

    fn to_wide(self) -> Wide {
        Wide { neg: self.neg, exp: self.exp, m: wide(self.man) << 64 }
    }

    fn from_magnitude(neg: bool, magnitude: u64) -> Self {
        Self::round(neg, 127, wide(magnitude), false)
    }

    #[must_use]
    pub const fn abs(self) -> Self {
        Self { neg: false, ..self }
    }

    #[must_use]
    pub fn sqrt(self) -> Self {
        if self.man == 0 || self.is_nan() {
            return self;
        }
        if self.neg {
            return Self::NAN;
        }
        if self.is_infinite() {
            return self;
        }
        let n = if self.exp & 1 == 0 { wide(self.man) << 63 } else { wide(self.man) << 64 };
        let root = n.isqrt();
        // the root is not exact if there is a rest; it lies above the middle if the rest is above the root
        let rest = n - root * root;
        let below = if rest > root { 3 << 62 } else { u128::from(rest > 0) };
        Self::round(false, self.exp >> 1, root << 64 | below, false)
    }

    /// The nearest multiple of pi/2, for arguments that can be reduced exactly.
    fn quarters(self) -> Option<u64> {
        if self.is_special() || self.exp > 40 {
            return None;
        }
        let q = self.abs() * Self::from(std::f64::consts::FRAC_2_PI) + Self::from(0.5);
        Some(q.trunc_magnitude())
    }

    fn sin_cos(self) -> Option<(Wide, Wide)> {
        self.quarters().map(|q| self.to_wide().sin_cos(q))
    }

    /// The arguments are `double` in the C library, so the caller rounds. The result has 80 bits.
    #[must_use]
    pub fn sin(x: f64) -> Self {
        Self::from(x).sin_cos().map_or(Self::NAN, |(s, _)| Self::from_wide(s))
    }

    #[must_use]
    pub fn cos(x: f64) -> Self {
        Self::from(x).sin_cos().map_or(Self::NAN, |(_, c)| Self::from_wide(c))
    }

    #[must_use]
    pub fn tan(x: f64) -> Self {
        Self::from(x).sin_cos().map_or(Self::NAN, |(s, c)| Self::from_wide(s.div(c)))
    }

    #[must_use]
    pub fn atan(x: f64) -> Self {
        let x = Self::from(x);
        if x.is_nan() {
            return x;
        }
        if x.is_infinite() {
            let half = Self::from_wide(wide::PI) * Self::from(0.5);
            return if x.neg { -half } else { half };
        }
        Self::from_wide(x.to_wide().atan(guess_atan))
    }

    #[must_use]
    pub fn atan2(y: f64, x: f64) -> Self {
        let (y, x) = (Self::from(y), Self::from(x));
        if y.is_special() || x.is_special() {
            return Self::NAN;
        }
        let r = if x.man == 0 {
            if y.man == 0 { Wide::ZERO } else { Wide { exp: wide::PI.exp - 1, ..wide::PI } }
        } else {
            let a = y.to_wide().abs().div(x.to_wide().abs()).atan(guess_atan);
            if x.neg { wide::PI.sub(a) } else { a }
        };
        Self::from_wide(Wide { neg: y.neg, ..r })
    }

    /// Natural logarithm.
    #[must_use]
    pub fn ln(x: f64) -> Self {
        let x = Self::from(x);
        if x.man == 0 {
            return Self::infinity(true);
        }
        if x.neg || x.is_nan() {
            return Self::NAN;
        }
        if x.is_infinite() {
            return x;
        }
        Self::from_wide(x.to_wide().ln())
    }

    /// The integer part without its sign; only for numbers below 2^64.
    fn trunc_magnitude(self) -> u64 {
        if self.man == 0 || self.exp < 0 { 0 } else { self.man >> count(63 - self.exp) }
    }

    /// C: `(long)` or `(int)` of a floating point value, before the upper part is dropped. The FPU cuts off
    /// the fraction. What does not fit gives the smallest number.
    #[must_use]
    pub fn trunc(self) -> i64 {
        if self.is_special() || self.exp >= 63 {
            return i64::MIN;
        }
        with_sign(self.trunc_magnitude(), self.neg)
    }

    /// C: `(int)` of a floating point value. Numbers that do not fit wrap, they are not limited as in Rust.
    #[must_use]
    pub fn trunc_to_i16(self) -> i16 {
        low_word(self.trunc())
    }

    /// C: `(long)` of a floating point value. Numbers that do not fit wrap.
    #[must_use]
    pub fn trunc_to_i32(self) -> i32 {
        low_long(self.trunc())
    }

    /// The ten bytes in memory, for tests: mantissa, then sign and exponent.
    #[must_use]
    pub fn to_bits(self) -> (u64, u16) {
        let sign = if self.neg { 0x8000 } else { 0 };
        if self.man == 0 {
            return (0, sign);
        }
        let e = u16::try_from(self.exp + 0x3FFF).unwrap_or(0x7FFF);
        (self.man, sign | e)
    }
}

/// An arc tangent with the precision of `f64`, to start with.
fn guess_atan(w: Wide) -> Wide {
    X87::from(f64::from(X87::from_wide(w)).atan()).to_wide()
}

impl Neg for X87 {
    type Output = Self;
    fn neg(self) -> Self {
        Self { neg: !self.neg, ..self }
    }
}

impl Add for X87 {
    type Output = Self;
    fn add(self, o: Self) -> Self {
        if self.is_special() || o.is_special() {
            return match (self.is_special(), o.is_special()) {
                (true, true) if self.is_nan() || o.is_nan() || self.neg != o.neg => Self::NAN,
                (true, _) => self,
                (false, _) => o,
            };
        }
        if o.man == 0 {
            return if self.man == 0 { Self { neg: self.neg && o.neg, ..Self::ZERO } } else { self };
        }
        if self.man == 0 {
            return o;
        }
        let (a, b) = if (self.exp, self.man) >= (o.exp, o.man) { (self, o) } else { (o, self) };
        let shift = count(a.exp - b.exp);
        let (big, all) = (wide(a.man) << 63, wide(b.man) << 63);
        // bits that fall off the end are kept as one bit at the bottom
        let small = all.checked_shr(shift).unwrap_or(0);
        let lost = small.checked_shl(shift).unwrap_or(0) != all;
        let small = small | u128::from(lost);
        let m = if a.neg == b.neg { big + small } else { big - small };
        if m == 0 {
            return Self::ZERO;
        }
        Self::round(a.neg, a.exp + 1, m, false)
    }
}

impl Sub for X87 {
    type Output = Self;
    fn sub(self, o: Self) -> Self {
        self + -o
    }
}

impl Mul for X87 {
    type Output = Self;
    fn mul(self, o: Self) -> Self {
        let neg = self.neg != o.neg;
        if self.is_special() || o.is_special() {
            let undefined = self.is_nan() || o.is_nan() || self.man == 0 || o.man == 0;
            return if undefined { Self::NAN } else { Self::infinity(neg) };
        }
        Self::round(neg, self.exp + o.exp + 1, wide(self.man) * wide(o.man), false)
    }
}

impl Div for X87 {
    type Output = Self;
    fn div(self, o: Self) -> Self {
        let neg = self.neg != o.neg;
        if self.is_nan() || o.is_nan() {
            return Self::NAN;
        }
        match (self.is_infinite(), o.is_infinite()) {
            (true, true) => return Self::NAN,
            (true, false) => return Self::infinity(neg),
            (false, true) => return Self { neg, ..Self::ZERO },
            (false, false) => {}
        }
        if o.man == 0 {
            return if self.man == 0 { Self::NAN } else { Self::infinity(neg) };
        }
        if self.man == 0 {
            return Self { neg, ..Self::ZERO };
        }
        let d = wide(o.man);
        let (n, exp) = if self.man >= o.man {
            (wide(self.man) << 63, self.exp - o.exp)
        } else {
            (wide(self.man) << 64, self.exp - o.exp - 1)
        };
        // the first 64 bits, then 64 more to round with
        let (q, r) = (n / d, n % d);
        let r = r << 64;
        Self::round(neg, exp, (q << 64) | (r / d), r % d != 0)
    }
}

impl PartialEq for X87 {
    fn eq(&self, o: &Self) -> bool {
        self.partial_cmp(o) == Some(Ordering::Equal)
    }
}

impl PartialOrd for X87 {
    fn partial_cmp(&self, o: &Self) -> Option<Ordering> {
        if self.is_nan() || o.is_nan() {
            return None;
        }
        let key = |v: &Self| if v.man == 0 { (i32::MIN, 0) } else { (v.exp, v.man) };
        let size = key(self).cmp(&key(o));
        Some(match (self.neg && self.man != 0, o.neg && o.man != 0) {
            (false, false) => size,
            (true, true) => size.reverse(),
            (false, true) => Ordering::Greater,
            (true, false) => Ordering::Less,
        })
    }
}

impl From<f64> for X87 {
    fn from(v: f64) -> Self {
        let bits = v.to_bits();
        let neg = bits >> 63 == 1;
        let fraction = bits & 0x000F_FFFF_FFFF_FFFF;
        let e = exponent(count_bits(bits >> 52 & 0x7FF));
        match (e, fraction) {
            (0, 0) => Self { neg, ..Self::ZERO },
            (0, f) => Self::round(neg, 127 - 1074, wide(f), false),
            (0x7FF, 0) => Self::infinity(neg),
            (0x7FF, _) => Self::NAN,
            (e, f) => Self { neg, exp: e - 1023, man: TOP | f << 11 },
        }
    }
}

/// The 11 bits of an exponent.
fn count_bits(v: u64) -> u32 {
    u32::try_from(v).unwrap_or(0)
}

impl From<f32> for X87 {
    fn from(v: f32) -> Self {
        Self::from(f64::from(v))
    }
}

impl From<i16> for X87 {
    fn from(v: i16) -> Self {
        Self::from_magnitude(v < 0, u64::from(v.unsigned_abs()))
    }
}

impl From<u16> for X87 {
    fn from(v: u16) -> Self {
        Self::from_magnitude(false, u64::from(v))
    }
}

impl From<i32> for X87 {
    fn from(v: i32) -> Self {
        Self::from_magnitude(v < 0, u64::from(v.unsigned_abs()))
    }
}

/// Where C stores a `double`.
impl From<X87> for f64 {
    fn from(v: X87) -> Self {
        let sign = if v.neg { TOP } else { 0 };
        if v.is_special() {
            return if v.is_nan() { Self::NAN } else { Self::from_bits(sign | 0x7FF << 52) };
        }
        if v.man == 0 {
            return Self::from_bits(sign);
        }
        // numbers below 2^-1022 have fewer bits
        let shift = 11 + count(-1022 - v.exp);
        let (mut m, lost) = match v.man.checked_shr(shift) {
            Some(m) => (m, v.man - (m << shift)),
            None => return Self::from_bits(sign),
        };
        let half = 1 << (shift - 1);
        if lost > half || (lost == half && m & 1 == 1) {
            m += 1;
        }
        // a carry goes into the exponent by itself, because the top bit of m is added to it
        let e = u64::from(count(v.exp + 1022));
        if e >= 0x7FE + u64::from(m >> 53 == 0) {
            return Self::from_bits(sign | 0x7FF << 52);
        }
        Self::from_bits(sign | ((e << 52) + m))
    }
}

#[cfg(test)]
mod tests {
    use super::X87;

    fn x(v: f64) -> X87 {
        X87::from(v)
    }

    #[test]
    fn a_third_has_64_bits() {
        assert_eq!((x(1.0) / x(3.0)).to_bits(), (0xAAAA_AAAA_AAAA_AAAB, 0x3FFD));
    }

    #[test]
    fn doubles_survive() {
        for v in [0.0, -0.0, 1.0, -2.5, 0.1, 1e300, 5e-324, 2.2250738585072014e-308, f64::MAX, f64::INFINITY] {
            assert_eq!(f64::from(x(v)).to_bits(), v.to_bits(), "{v}");
            assert_eq!(f64::from(x(-v)).to_bits(), (-v).to_bits(), "-{v}");
        }
    }

    #[test]
    fn int_wraps() {
        assert_eq!(x(40000.7).trunc_to_i16(), -25536);
        assert_eq!(x(-1.9).trunc_to_i16(), -1);
        assert_eq!(x(1e30).trunc_to_i16(), 0);
    }

    #[test]
    fn order() {
        assert!(x(-1.0) < x(0.0) && x(0.0) < x(1e-300) && x(-2.0) < x(-1.0));
        assert!(x(0.0) == x(-0.0));
        assert!(x(f64::NAN).partial_cmp(&x(1.0)).is_none());
    }
}
