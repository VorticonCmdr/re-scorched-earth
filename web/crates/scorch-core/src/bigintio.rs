//! Big numbers as text and in saved games (`bigintio.cpp`, segment 1aa8).

use crate::bigint::BigInt;
use crate::platform::num::low16;
use std::fmt::Write;

const BASE: u32 = 10000;

/// `bigint_to_string` (1aa8:003b): with commas, or as `1.2e30` if it is long.
#[must_use]
pub fn bigint_to_string(a: &BigInt) -> String {
    let (mut out, x) = if a.is_negative() { ("-".to_owned(), -a) } else { (String::new(), a.clone()) };
    let mut digits = x.words().to_vec();
    let mut groups = Vec::new(); // of four decimal digits, lowest first
    loop {
        let mut rest = 0;
        for d in &mut digits {
            let value = u32::from(*d) + (rest << 16);
            *d = low16(value / BASE);
            rest = value % BASE;
        }
        groups.push(rest);
        if digits.iter().all(|d| *d == 0) {
            break;
        }
    }
    let top = groups.pop().unwrap_or_default();
    let mut text = top.to_string();
    // Writing to a String cannot fail.
    if groups.len() > 1 {
        let exponent = groups.len() * 4 + text.len() - 1;
        // after a single digit the original goes on with this same group, so "2" is always shown as 2.0
        let _ = write!(text, "{top:04}");
        let mut c = text.chars();
        let (first, second) = (c.next().unwrap_or('0'), c.next().unwrap_or('0'));
        let _ = write!(out, "{first}.{second}e{exponent}");
        return out;
    }
    for g in groups.iter().rev() {
        let _ = write!(text, "{g:04}");
    }
    for (i, c) in text.chars().enumerate() {
        if i > 0 && (text.len() - i).is_multiple_of(3) {
            out.push(',');
        }
        out.push(c);
    }
    out
}

/// `bigint_write` (1aa8:039d): the number of words and the words, highest first.
pub fn bigint_write(a: &BigInt, file: &mut Vec<u8>) {
    file.extend(u16::try_from(a.words().len()).unwrap_or(u16::MAX).to_le_bytes());
    file.extend(a.words().iter().flat_map(|w| w.to_le_bytes()));
}

/// `bigint_read` (1aa8:0413): `None` if the file ends too early.
pub fn bigint_read(file: &mut &[u8]) -> Option<BigInt> {
    let mut word = || {
        let (bytes, rest) = file.split_first_chunk()?;
        *file = rest;
        Some(u16::from_le_bytes(*bytes))
    };
    let count = word()?;
    let words = (0..usize::from(count)).map(|_| word()).collect::<Option<Vec<_>>>()?;
    Some(BigInt::from_digits(words))
}
