//! Mountains from the `.MTN` files (`ranges.cpp`, segment 3c44).

#![expect(unused_variables, reason = "not ported yet")]

pub use crate::environment::ScannedMountain;
use crate::exe::addresses::ranges as at;
use crate::exe::addresses::ranges::G_MOUNTAIN_FILES;
use crate::exe::{Exe, FarPtr, Value};
use crate::platform::files::Files;
use crate::state::Game;

const HEADER: usize = 24;
pub const COLORS: usize = 16;

/// `MountainHeader`, with the fields that the game reads.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MountainHeader {
    /// columns
    pub width: i16,
    /// lines at the bottom that may be cut off
    pub base: i16,
    pub height: i16,
    pub colors: i16,
    /// the colour to use for dirt
    pub dirt_color: i16,
    pub dirt_mask: i16,
}

impl MountainHeader {
    /// `None` if the file has no mountain.
    #[must_use]
    pub fn read(file: &[u8]) -> Option<Self> {
        let head = file.get(..HEADER)?;
        let word = |at: usize| head.get(at..).map(i16::read);
        head.starts_with(b"MT\xbe\xef").then_some(())?;
        Some(Self {
            width: word(6)?,
            base: word(8)?,
            height: word(10)?,
            colors: word(12)?,
            dirt_color: word(16)?,
            dirt_mask: word(18)?,
        })
    }
}

/// A decoded file.
pub struct Mountain {
    pub header: MountainHeader,
    /// red, green and blue from 0 to 255
    pub palette: Vec<[u8; 3]>,
    /// from left to right, each from the bottom up
    pub columns: Vec<Vec<u8>>,
    /// bytes that are left after the last column
    pub rest: usize,
}

impl Mountain {
    #[must_use]
    pub fn decode(file: &[u8]) -> Option<Self> {
        let header = MountainHeader::read(file)?;
        let (palette, mut data) = file.get(HEADER..)?.split_at_checked(usize::try_from(header.colors).ok()? * 3)?;
        let palette = palette.as_chunks().0.to_vec();
        let mut columns = Vec::new();
        for _ in 0..header.width {
            let (count, rest) = data.split_at_checked(2)?;
            let count = usize::from(u16::read(count));
            let (pixels, rest) = rest.split_at_checked(count.div_ceil(2))?;
            columns.push(pixels.iter().flat_map(|b| [b & 15, b >> 4]).take(count).collect());
            data = rest;
        }
        Some(Self { header, palette, columns, rest: data.len() })
    }
}

/// The loop of `mountain_find_file` (3c44:0676): only the files that came with the game count, by name and size.
#[must_use]
pub fn valid_files<'a>(exe: &Exe, files: &'a Files) -> Vec<&'a str> {
    let known: Vec<(&[u8], i32)> = exe
        .raw(&G_MOUNTAIN_FILES)
        .as_chunks::<8>()
        .0
        .iter()
        .map(|[name @ .., a, b, c, d]| (exe.text_at(FarPtr::read(name)), i32::from_le_bytes([*a, *b, *c, *d])))
        .collect();
    files
        .iter()
        .filter(|(name, data)| {
            known
                .iter()
                .any(|(n, size)| n.eq_ignore_ascii_case(name.as_bytes()) && usize::try_from(*size) == Ok(data.len()))
                && MountainHeader::read(data).is_some()
        })
        .map(|(name, _)| name)
        .collect()
}

// --- not ported yet ---

pub struct State {
    pub mountain_count: i16,
    pub mountain_name: Vec<u8>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { mountain_count: exe.get(&at::G_MOUNTAIN_COUNT), mountain_name: Vec::new() }
    }
}

// class: CXXMethodDecl mountain_draw 3c44:0004 [('left', 'int'), ('bottom', 'int'), ('right', 'int'), ('top', 'int')] -> void

// class: CXXMethodDecl mountain_set_file 3c44:056a [('name', 'char *')] -> void

// class: CXXMethodDecl mountain_choose_random 3c44:05d6 [] -> void

// class: CXXDestructorDecl mountain_destruct 3c44:061e [] -> void

/// `mountain_find_file` (3c44:0676): the name of valid file n; with n = -1 it only counts them
pub fn mountain_find_file(g: &mut Game, n: i16) -> Vec<u8> {
    todo!()
}

/// `mountain_count` (3c44:07ec)
pub fn mountain_count(g: &mut Game) -> i16 {
    todo!()
}

#[cfg(test)]
mod tests {
    use super::Mountain;

    /// Two columns with 3 and 0 pixels, one colour, one byte too many.
    #[test]
    fn small_mountain() {
        let mut f = b"MT\xbe\xef\0\x01".to_vec();
        for v in [2_i16, 0, 3, 1, 0, 0, 0, 0, 0] {
            f.extend(v.to_le_bytes());
        }
        f.extend([10, 20, 30, 3, 0, 0x21, 0xf3, 0, 0, 99]);
        let m = Mountain::decode(&f).expect("a mountain");
        assert_eq!(m.columns, [vec![1, 2, 3], vec![]]);
        assert_eq!((m.palette, m.rest), (vec![[10, 20, 30]], 1));
        assert!(Mountain::decode(&f[..f.len() - 4]).is_none());
    }
}
