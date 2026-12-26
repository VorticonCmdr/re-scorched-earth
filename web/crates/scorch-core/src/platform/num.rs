//! Number conversions. This is the only file of the crate where `as` is allowed, so that each
//! conversion that can lose something has a name.
#![expect(clippy::as_conversions, reason = "the named conversions of the whole crate")]

/// C: `(int)` of a wider number: the low 16 bits.
#[must_use]
pub const fn low_word(v: i64) -> i16 {
    v as i16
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
