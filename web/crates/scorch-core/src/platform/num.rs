//! Number conversions. This is the only file of the crate where `as` is allowed, so that each
//! conversion that can lose something has a name.
#![expect(clippy::as_conversions, reason = "the named conversions of the whole crate")]

/// C: `(int)` of a wider number: the low 16 bits.
#[must_use]
pub const fn low_word(v: i64) -> i16 {
    v as i16
}

/// C: `(long)` of a wider number: the low 32 bits.
#[must_use]
pub const fn low_long(v: i64) -> i32 {
    v as i32
}

/// C: `(unsigned)` of an `int`: the same bits.
#[must_use]
pub const fn unsigned(v: i16) -> u16 {
    v as u16
}

/// C: `(int)` of an `unsigned`: the same bits.
#[must_use]
pub const fn signed(v: u16) -> i16 {
    v as i16
}

/// The low 16 bits.
#[must_use]
pub const fn low16(v: u32) -> u16 {
    v as u16
}

/// The low 8 bits.
#[must_use]
pub const fn low_byte(v: u16) -> u8 {
    v as u8
}

/// The part of the clock that the game sees.
#[must_use]
pub const fn low_tick(v: u64) -> u16 {
    v as u16
}

/// The upper 16 bits.
#[must_use]
pub const fn high_word(v: u32) -> u16 {
    (v >> 16) as u16
}

/// C: `(unsigned long)` of a `long`: the same bits.
#[must_use]
pub const fn unsigned_long(v: i32) -> u32 {
    v as u32
}

/// C: `(long)` of an `unsigned long`: the same bits.
#[must_use]
pub const fn long_bits(v: u32) -> i32 {
    v as i32
}

pub(super) const fn high64(v: u128) -> u64 {
    (v >> 64) as u64
}

pub(super) const fn low64(v: u128) -> u64 {
    v as u64
}

pub(super) const fn wide(v: u64) -> u128 {
    v as u128
}

/// Two's complement: a magnitude with its sign as `i64`.
pub(super) const fn with_sign(magnitude: u64, negative: bool) -> i64 {
    let v = magnitude as i64;
    if negative { v.wrapping_neg() } else { v }
}

/// For exponents and shift counts, which are small. Negative numbers become 0.
pub(super) const fn count(v: i32) -> u32 {
    if v < 0 { 0 } else { v as u32 }
}

pub(super) const fn exponent(v: u32) -> i32 {
    v as i32
}

/// Place in an array. A negative number stops the program: the original would read foreign memory.
#[must_use]
#[track_caller]
pub fn index(i: i16) -> usize {
    usize::try_from(i).unwrap_or_else(|_| panic!("negative index {i}"))
}

/// A length or a count as `int`. It stops the program if the number is too big for one.
#[must_use]
#[track_caller]
pub fn int(n: usize) -> i16 {
    i16::try_from(n).unwrap_or_else(|_| panic!("{n} does not fit into an int"))
}

/// C: `(char)i`, but without a sign.
#[must_use]
pub const fn byte(v: i16) -> u8 {
    low_byte(unsigned(v))
}
