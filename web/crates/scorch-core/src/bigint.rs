//! Whole numbers of any length, for money and scores (`bigint.cpp`, segment 1af7).
//!
//! 16-bit words in two's complement, highest first. The number of words is part of saved games, so it follows the
//! original exactly. That includes its faults: a negative number whose lowest word is below 8000h can lose its sign.

use crate::platform::num::{high_word, long_bits, low16, signed, unsigned_long};
use std::cmp::Ordering;
use std::ops::{Add, Div, Mul, Neg, Rem, Sub};

/// `arbint` in the original.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BigInt {
    words: Vec<u16>,
}

impl Default for BigInt {
    /// `bigint_init` (1af7:0000)
    fn default() -> Self {
        Self { words: vec![0] }
    }
}

/// C: `SIGN`
const fn is_set(word: u16) -> bool {
    word & 0x8000 != 0
}

/// C: `FILL`
const fn fill(word: u16) -> u16 {
    if is_set(word) { 0xffff } else { 0 }
}

/// C: `HIGH`
fn carry_of(sum: u32) -> u32 {
    u32::from(high_word(sum) != 0)
}

impl From<i32> for BigInt {
    /// `bigint_from_long` (1af7:01bc), `bigint_set_long` (1af7:02c4)
    fn from(value: i32) -> Self {
        let bits = unsigned_long(value);
        let (high, low) = (high_word(bits), low16(bits));
        let short = if is_set(high) { high == 0xffff && is_set(low) } else { high == 0 && !is_set(low) };
        Self { words: if short { vec![low] } else { vec![high, low] } }
    }
}

impl BigInt {
    /// `bigint_from_digits` (1af7:0705): drops words that only repeat the sign.
    ///
    /// While it searches, the original puts 8000h (or 1) into the last word, to find an end. So FFFFh before a last
    /// word below 8000h is dropped too, and the number becomes positive.
    #[must_use]
    pub fn from_digits(mut words: Vec<u16>) -> Self {
        let first = words.first().copied().unwrap_or_default();
        let Some(last) = words.last_mut() else { return Self::default() };
        let saved = *last;
        let repeats = if is_set(first) {
            *last = 0x8000;
            |a: u16, b: u16| a == 0xffff && is_set(b)
        } else {
            if saved == 0 {
                *last = 1;
            }
            |a: u16, b: u16| a == 0 && !is_set(b)
        };
        let skip = words.windows(2).take_while(|w| matches!(w, [a, b] if repeats(*a, *b))).count();
        if let Some(last) = words.last_mut() {
            *last = saved;
        }
        words.drain(..skip);
        Self { words }
    }

    /// Takes the words as they are; for comparisons with the original.
    #[must_use]
    pub fn from_words(words: Vec<u16>) -> Self {
        if words.is_empty() { Self::default() } else { Self { words } }
    }

    /// Words, highest first, as in a saved game.
    #[must_use]
    pub fn words(&self) -> &[u16] {
        &self.words
    }

    fn word(&self, i: usize) -> u16 {
        self.words.get(i).copied().unwrap_or_default()
    }

    #[must_use]
    pub fn is_negative(&self) -> bool {
        is_set(self.word(0))
    }

    fn magnitude(&self) -> Self {
        if self.is_negative() { -self } else { self.clone() }
    }

    fn with_sign(self, negative: bool) -> Self {
        if negative { -&self } else { self }
    }

    /// `bigint_divmod` (1af7:1874): quotient and remainder. Division by 0 gives the dividend twice, without its sign.
    fn divmod(&self, b: &Self) -> (Self, Self) {
        let (r_negative, q_negative) = (self.is_negative(), self.is_negative() != b.is_negative());
        let (x, y) = (self.magnitude(), b.magnitude());
        if let [divisor] = y.words[..] {
            if divisor == 0 {
                return (x.clone(), x);
            }
            let (digits, rest) = divide_small(&x.words, divisor);
            let rest = long_bits(rest);
            return (
                Self::from_digits(digits).with_sign(q_negative),
                Self::from(if r_negative { -rest } else { rest }),
            );
        }
        let small = match x.words.len().cmp(&y.words.len()) {
            Ordering::Less => true,
            Ordering::Equal => match x.words.cmp(&y.words) {
                Ordering::Less => true,
                Ordering::Equal => return (Self::from(if q_negative { -1 } else { 1 }), Self::default()),
                Ordering::Greater => false,
            },
            Ordering::Greater => false,
        };
        if small {
            return (Self::from(0), x.with_sign(r_negative));
        }
        let (q, r) = divide_long(&x.words, &y.words);
        (Self::from_digits(q).with_sign(q_negative), Self::from_digits(r).with_sign(r_negative))
    }

    /// `bigint_to_int` (1af7:27d8): the nearest `int` for longer numbers.
    #[must_use]
    pub fn to_int(&self) -> i16 {
        match self.words[..] {
            [w] => signed(w),
            _ if self.is_negative() => i16::MIN,
            _ => i16::MAX,
        }
    }

    /// `bigint_to_long` (1af7:2827). A negative number of one word comes out as 32768 to 65535, as in the original.
    #[must_use]
    pub fn to_long(&self) -> i32 {
        match self.words[..] {
            [w] => i32::from(w),
            [high, low] => long_bits(u32::from(high) << 16 | u32::from(low)),
            _ if self.is_negative() => i32::MIN,
            _ => i32::MAX,
        }
    }
}

fn divide_small(words: &[u16], divisor: u16) -> (Vec<u16>, u32) {
    let (mut rest, divisor) = (0, u32::from(divisor));
    let digits = words
        .iter()
        .map(|w| {
            let value = u32::from(*w) + (rest << 16);
            rest = value % divisor;
            low16(value / divisor)
        })
        .collect();
    (digits, rest)
}

/// Knuth's algorithm D, as in the original, for a dividend that is not smaller than the divisor.
fn divide_long(x: &[u16], y: &[u16]) -> (Vec<u16>, Vec<u16>) {
    let strip = |w: &[u16]| w[w.iter().take_while(|d| **d == 0).count().min(w.len() - 1)..].to_vec();
    let (x, y) = (strip(x), strip(y));
    let (nx, ny) = (x.len(), y.len());
    let m = nx - ny;
    // scale both, so that the highest bit of the divisor is set
    let scale = 0x10000 / (u32::from(y[0]) + 1);
    let scaled = |source: &[u16]| {
        let mut carry = 0;
        let mut out: Vec<u16> = source
            .iter()
            .rev()
            .map(|w| {
                let value = u32::from(*w) * scale + carry;
                carry = value >> 16;
                low16(value)
            })
            .collect();
        out.push(low16(carry));
        out.reverse();
        out
    };
    let mut dx = scaled(&x);
    if scale == 1 {
        // The original copies m * ny words here instead of nx; what it leaves out is whatever the memory held. 0 here.
        dx.iter_mut().skip(1 + m * ny).for_each(|w| *w = 0);
    }
    let dy = scaled(&y).split_off(1);
    let at = |w: &[u16], i: usize| u32::from(w.get(i).copied().unwrap_or_default());
    let (y1, y2) = (at(&dy, 0), at(&dy, 1));
    let mut dq = Vec::with_capacity(m + 1);
    for pos in 0..=m {
        let (x0, x1, x2) = (at(&dx, pos), at(&dx, pos + 1), at(&dx, pos + 2));
        let mut guess = if x0 == y1 { 0xffff } else { (x0 << 16).wrapping_add(x1) / y1 };
        loop {
            let rest = (x0 << 16).wrapping_add(x1).wrapping_sub(guess.wrapping_mul(y1));
            if rest >> 16 != 0 || guess.wrapping_mul(y2) <= rest.wrapping_mul(0x10000).wrapping_add(x2) {
                break;
            }
            guess = guess.wrapping_sub(1);
        }
        let mut carry = 0;
        let mut product = vec![0; ny + 1];
        for j in (0..ny).rev() {
            let value = guess.wrapping_mul(at(&dy, j)).wrapping_add(carry);
            product[j + 1] = low16(value);
            carry = value >> 16;
        }
        product[0] = low16(carry);
        let mut borrow = 0;
        for k in (0..=ny).rev() {
            let value = at(&dx, pos + k).wrapping_sub(at(&product, k)).wrapping_sub(borrow);
            dx[pos + k] = low16(value);
            borrow = carry_of(value);
        }
        let mut digit = low16(guess);
        if borrow != 0 {
            // one too many: add it back
            let mut carry = 0;
            for j in (0..ny).rev() {
                let value = at(&dx, pos + 1 + j) + at(&dy, j) + carry;
                dx[pos + 1 + j] = low16(value);
                carry = value >> 16;
            }
            dx[pos] = dx[pos].wrapping_add(low16(carry));
            digit = digit.wrapping_sub(1);
        }
        dq.push(digit);
    }
    let rest = dx.split_off(m + 1);
    (dq, if scale == 1 { rest } else { divide_small(&rest, low16(scale)).0 })
}

impl Neg for &BigInt {
    type Output = BigInt;

    /// `bigint_negate` (1af7:08f4)
    fn neg(self) -> BigInt {
        let mut carry = 1;
        let mut out: Vec<u16> = self
            .words
            .iter()
            .rev()
            .map(|w| {
                let sum = u32::from(!*w) + carry;
                carry = carry_of(sum);
                low16(sum)
            })
            .collect();
        if self.is_negative() {
            out.push(if carry != 0 { 0xffff } else { 0 });
        }
        out.reverse();
        BigInt::from_digits(out)
    }
}

/// Fills the words that are left at the front.
fn extend(low_first: &mut Vec<u16>, size: usize, word: u16) {
    low_first.resize(size, word);
    low_first.reverse();
}

impl Add for &BigInt {
    type Output = BigInt;

    /// `bigint_add` (1af7:0b3a)
    fn add(self, b: &BigInt) -> BigInt {
        match (self.is_negative(), b.is_negative()) {
            (true, true) => return -&(&-self + &-b),
            (true, false) => return b - &-self,
            (false, true) => return self - &-b,
            (false, false) => {}
        }
        let (long, short) = if self.words.len() >= b.words.len() { (self, b) } else { (b, self) };
        let mut carry = 0;
        let mut out = Vec::with_capacity(long.words.len() + 1);
        let mut short_words = short.words.iter().rev();
        for w in long.words.iter().rev() {
            let sum = u32::from(*w) + short_words.next().map_or(0, |s| u32::from(*s)) + carry;
            out.push(low16(sum));
            carry = carry_of(sum);
        }
        let top = out.last().copied().unwrap_or_default();
        let word = if long.words.len() > short.words.len() || carry != 0 { fill(top) } else { 0 };
        extend(&mut out, long.words.len() + 1, word);
        BigInt::from_digits(out)
    }
}

impl Sub for &BigInt {
    type Output = BigInt;

    /// `bigint_sub` (1af7:1008): a + ~b + 1. A shorter `b` counts as positive.
    fn sub(self, b: &BigInt) -> BigInt {
        let (na, nb) = (self.words.len(), b.words.len());
        let mut carry = 1;
        let mut out = Vec::with_capacity(na.max(nb) + 1);
        for (w, s) in self.words.iter().rev().zip(b.words.iter().rev()) {
            let sum = u32::from(*w) + u32::from(!*s) + carry;
            out.push(low16(sum));
            carry = carry_of(sum);
        }
        for w in self.words.iter().rev().skip(nb) {
            let sum = u32::from(*w) + 0xffff + carry;
            out.push(low16(sum));
            carry = carry_of(sum);
        }
        for s in b.words.iter().rev().skip(na) {
            let sum = u32::from(!*s) + carry;
            out.push(low16(sum));
            carry = carry_of(sum);
        }
        let word = fill(out.last().copied().unwrap_or_default());
        extend(&mut out, na.max(nb) + 1, word);
        BigInt::from_digits(out)
    }
}

impl Mul for &BigInt {
    type Output = BigInt;

    /// `bigint_mul` (1af7:13cc)
    fn mul(self, b: &BigInt) -> BigInt {
        let (x, y) = (self.magnitude(), b.magnitude());
        let (nx, ny) = (x.words.len(), y.words.len());
        let mut p = vec![0_u16; nx + ny + 1];
        for j in (0..ny).rev() {
            let factor = u32::from(y.words[j]);
            if factor == 0 {
                p[j] = 0;
                continue;
            }
            let mut carry = 0;
            for i in (0..nx).rev() {
                let sum = factor * u32::from(x.words[i]) + u32::from(p[i + j + 2]) + carry;
                p[i + j + 2] = low16(sum);
                carry = sum >> 16;
            }
            p[j + 1] = low16(carry);
        }
        BigInt::from_digits(p).with_sign(self.is_negative() != b.is_negative())
    }
}

impl Rem for &BigInt {
    type Output = BigInt;

    /// `bigint_mod` (1af7:2430)
    fn rem(self, b: &BigInt) -> BigInt {
        self.divmod(b).1
    }
}

impl Div for &BigInt {
    type Output = BigInt;

    /// `bigint_div` (1af7:2526)
    fn div(self, b: &BigInt) -> BigInt {
        self.divmod(b).0
    }
}

impl Ord for BigInt {
    /// `bigint_less` (1af7:25c9), `bigint_greater` (1af7:26d0)
    fn cmp(&self, b: &Self) -> Ordering {
        match (self.is_negative(), b.is_negative()) {
            (true, false) => Ordering::Less,
            (false, true) => Ordering::Greater,
            (false, false) => self.words.len().cmp(&b.words.len()).then_with(|| self.words.cmp(&b.words)),
            // For equal lengths the original calls the higher words the smaller number. That is wrong for negative
            // numbers, and it stays.
            (true, true) => b.words.len().cmp(&self.words.len()).then_with(|| b.words.cmp(&self.words)),
        }
    }
}

impl PartialOrd for BigInt {
    fn partial_cmp(&self, b: &Self) -> Option<Ordering> {
        Some(self.cmp(b))
    }
}
