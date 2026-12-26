//! The built-in data of `SCORCH.EXE`: where it lies. The values are read from the player's file at the start.

use std::marker::PhantomData;

#[rustfmt::skip]
pub mod addresses;

/// A place in DGROUP with `count` elements of type `T`.
pub struct At<T> {
    /// offset in DGROUP, as in `docs/`
    pub offset: u16,
    pub count: u16,
    kind: PhantomData<fn() -> T>,
}

impl<T> At<T> {
    #[must_use]
    pub const fn new(offset: u16, count: u16) -> Self {
        Self { offset, count, kind: PhantomData }
    }
}

/// Characters of the DOS character set, up to a zero.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Text;

/// Records and other raw bytes; the module that uses them knows what they mean.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Bytes;

/// A far pointer, segment and offset, with the segments of `docs/`: the program is loaded at 1000h.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct FarPtr {
    pub segment: u16,
    pub offset: u16,
}
