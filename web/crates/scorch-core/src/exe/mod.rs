//! `SCORCH.EXE` as a source of data: loader, typed readers and the places of the built-in data.

use std::fmt;
use std::marker::PhantomData;

#[rustfmt::skip]
pub mod addresses;

/// Length of the only version that works. The page compares the SHA-256 too.
pub const FILE_LENGTH: usize = 415_456;
/// Start of the load image in the file.
const HEADER: usize = 0x6a00;
const RELOCATIONS: u16 = 6136;
/// Segment where the program is loaded, as in `docs/`.
const BASE: u16 = 0x1000;
/// Offset of DGROUP in the load image.
const DGROUP: usize = 0x4f380;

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

/// A number or pointer as it lies in memory.
pub trait Value: Sized {
    const SIZE: usize;
    /// `b` has `SIZE` bytes.
    fn read(b: &[u8]) -> Self;
}

/// The first `N` bytes; missing ones are 0.
fn first<const N: usize>(b: &[u8]) -> [u8; N] {
    let mut a = [0; N];
    a.iter_mut().zip(b).for_each(|(a, b)| *a = *b);
    a
}

macro_rules! numbers {
    ($($t:ty),*) => {$(
        impl Value for $t {
            const SIZE: usize = size_of::<$t>();
            fn read(b: &[u8]) -> Self {
                Self::from_le_bytes(first(b))
            }
        }
    )*};
}
numbers!(i16, u16, i32, u32, f32, f64);

impl Value for FarPtr {
    const SIZE: usize = 4;
    fn read(b: &[u8]) -> Self {
        let [a, b, c, d] = first(b);
        Self { offset: u16::from_le_bytes([a, b]), segment: u16::from_le_bytes([c, d]) }
    }
}

/// Places whose bytes make sense by themselves.
pub trait Raw {}
impl Raw for Text {}
impl Raw for Bytes {}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ExeError {
    /// not the length of version 1.5
    Length(usize),
    NoProgram,
    /// the header has other values than that of version 1.5
    Header,
}

impl fmt::Display for ExeError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Length(n) => write!(f, "SCORCH.EXE has {n} bytes, version 1.5 has {FILE_LENGTH}"),
            Self::NoProgram => f.write_str("SCORCH.EXE is not a DOS program"),
            Self::Header => f.write_str("SCORCH.EXE is not version 1.5"),
        }
    }
}

impl std::error::Error for ExeError {}

/// The load image with relocated segments.
pub struct Exe {
    image: Vec<u8>,
}

impl Exe {
    pub fn load(file: &[u8]) -> Result<Self, ExeError> {
        if file.len() != FILE_LENGTH {
            return Err(ExeError::Length(file.len()));
        }
        if !file.starts_with(b"MZ") {
            return Err(ExeError::NoProgram);
        }
        let word = |at: usize| u16::read(file.get(at..).unwrap_or_default());
        if word(6) != RELOCATIONS || usize::from(word(8)) * 16 != HEADER {
            return Err(ExeError::Header);
        }
        let mut image = file.get(HEADER..).unwrap_or_default().to_vec();
        let table = usize::from(word(0x18));
        for i in 0..usize::from(RELOCATIONS) {
            let place = FarPtr::read(file.get(table + 4 * i..).unwrap_or_default());
            let at = usize::from(place.segment) * 16 + usize::from(place.offset);
            let field = image.get_mut(at..at + 2).ok_or(ExeError::Header)?;
            let segment = u16::read(field).wrapping_add(BASE);
            field.copy_from_slice(&segment.to_le_bytes());
        }
        Ok(Self { image })
    }

    /// The address table belongs to this file, so every place in it exists.
    fn slice(&self, at: usize, length: usize) -> &[u8] {
        self.image.get(at..at + length).expect("the address table fits to the checked file")
    }

    /// The first (or only) value of a place.
    #[must_use]
    pub fn get<T: Value>(&self, at: &At<T>) -> T {
        T::read(self.slice(DGROUP + usize::from(at.offset), T::SIZE))
    }

    /// All values of a place.
    #[must_use]
    pub fn all<T: Value>(&self, at: &At<T>) -> Vec<T> {
        let bytes = self.slice(DGROUP + usize::from(at.offset), T::SIZE * usize::from(at.count));
        bytes.chunks_exact(T::SIZE).map(T::read).collect()
    }

    /// All bytes of a place.
    #[must_use]
    pub fn raw<T: Raw>(&self, at: &At<T>) -> &[u8] {
        self.slice(DGROUP + usize::from(at.offset), at.count.into())
    }

    /// A place with records of `int`, one number after the other.
    #[must_use]
    pub fn ints(&self, at: &At<Bytes>) -> Vec<i16> {
        self.raw(at).as_chunks::<2>().0.iter().map(|b| i16::from_le_bytes(*b)).collect()
    }

    /// A text without the zero at its end.
    #[must_use]
    pub fn text(&self, at: &At<Text>) -> &[u8] {
        until_zero(self.raw(at))
    }

    /// The text of a `char *` variable at the start of the program.
    #[must_use]
    pub fn pointed(&self, at: &At<FarPtr>) -> &[u8] {
        self.text_at(self.get(at))
    }

    /// The text that a pointer in the data points to.
    #[must_use]
    pub fn text_at(&self, p: FarPtr) -> &[u8] {
        until_zero(self.bytes_at(p))
    }

    /// Everything from the place that a pointer in the data points to.
    #[must_use]
    pub fn bytes_at(&self, p: FarPtr) -> &[u8] {
        let at = usize::from(p.segment.wrapping_sub(BASE)) * 16 + usize::from(p.offset);
        self.image.get(at..).unwrap_or_default()
    }
}

fn until_zero(b: &[u8]) -> &[u8] {
    b.split(|c| *c == 0).next().unwrap_or_default()
}

#[cfg(test)]
mod tests {
    use super::{Exe, ExeError, FILE_LENGTH, FarPtr, Value};

    #[test]
    fn other_files_are_refused() {
        assert_eq!(Exe::load(b"MZ").err(), Some(ExeError::Length(2)));
        assert_eq!(Exe::load(&vec![0; FILE_LENGTH]).err(), Some(ExeError::NoProgram));
        let mut f = vec![0; FILE_LENGTH];
        f[..2].copy_from_slice(b"MZ");
        assert_eq!(Exe::load(&f).err(), Some(ExeError::Header));
    }

    #[test]
    fn values() {
        assert_eq!(i16::read(&[0xfe, 0xff]), -2);
        assert_eq!(FarPtr::read(&[1, 2, 3, 4]), FarPtr { offset: 0x0201, segment: 0x0403 });
    }
}
