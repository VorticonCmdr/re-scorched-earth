//! The keyboard as the BIOS sees it: shift keys and the buffer that `kbhit` and `getch` read.

use std::collections::VecDeque;

const RIGHT_SHIFT: u8 = 1;
const LEFT_SHIFT: u8 = 2;
const CTRL: u8 = 4;
const ALT: u8 = 8;
const CAPS_LOCK: u8 = 0x40;

#[derive(Clone, Debug, Default)]
pub struct Bios {
    /// 40:17
    pub shift: u8,
    keys: VecDeque<(u8, u8)>,
    /// the second half of a key that has no character
    rest: Option<u8>,
}

/// Characters of a US keyboard, by scan code.
const PLAIN: &[u8; 58] = b"\0\x1b1234567890-=\x08\tqwertyuiop[]\r\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
const SHIFTED: &[u8; 58] = b"\0\x1b!@#$%^&*()_+\x08\0QWERTYUIOP{}\r\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";

/// Character and scan code of a key, as INT 16h gives them. `None` for keys that are not in the buffer.
fn translate(scan: u8, shift: u8) -> Option<(u8, u8)> {
    let shifted = shift & (LEFT_SHIFT | RIGHT_SHIFT) != 0;
    let plain = PLAIN.get(usize::from(scan)).copied().unwrap_or_default();
    if shift & ALT != 0 {
        return match scan {
            0x02..=0x0d => Some((0, scan + 0x76)),
            0x3b..=0x44 => Some((0, scan + 0x2d)),
            0x39 => Some((b' ', scan)),
            _ => plain.is_ascii_lowercase().then_some((0, scan)),
        };
    }
    if shift & CTRL != 0 {
        return match scan {
            0x3b..=0x44 => Some((0, scan + 0x23)),
            0x4b => Some((0, 0x73)),
            0x4d => Some((0, 0x74)),
            0x4f => Some((0, 0x75)),
            0x51 => Some((0, 0x76)),
            0x47 => Some((0, 0x77)),
            0x49 => Some((0, 0x84)),
            0x03 => Some((0, 3)),
            0x01 => Some((0x1b, scan)),
            0x0e => Some((0x7f, scan)),
            0x1a => Some((0x1b, scan)),
            0x1b => Some((0x1d, scan)),
            0x2b => Some((0x1c, scan)),
            0x1c => Some((b'\n', scan)),
            0x39 => Some((b' ', scan)),
            _ => plain.is_ascii_lowercase().then_some((plain & 0x1f, scan)),
        };
    }
    match scan {
        0x1d | 0x2a | 0x36 | 0x38 | 0x3a | 0x45 | 0x46 => None,
        0x3b..=0x44 if shifted => Some((0, scan + 0x19)),
        0x47..=0x53 => match (scan, shifted) {
            (0x4a, _) => Some((b'-', scan)),
            (0x4e, _) => Some((b'+', scan)),
            (_, true) => b"789-456+1230.".get(usize::from(scan - 0x47)).map(|c| (*c, scan)),
            (0x4c, _) => None,
            _ => Some((0, scan)),
        },
        0x3b..=0x44 => Some((0, scan)),
        _ => {
            let capital = shifted != (shift & CAPS_LOCK != 0 && plain.is_ascii_lowercase());
            let c = if capital { SHIFTED.get(usize::from(scan)).copied()? } else { plain };
            (c != 0 || scan == 0x0f).then_some((c, scan))
        }
    }
}

impl Bios {
    /// Interrupt 9 of the BIOS
    pub fn interrupt(&mut self, code: u8) {
        let bit = match code & 0x7f {
            0x36 => RIGHT_SHIFT,
            0x2a => LEFT_SHIFT,
            0x1d => CTRL,
            0x38 => ALT,
            _ => 0,
        };
        if code >= 0x80 {
            self.shift &= !bit;
            return;
        }
        self.shift |= bit;
        if code == 0x3a {
            self.shift ^= CAPS_LOCK;
        }
        if let Some(key) = translate(code, self.shift).filter(|_| self.keys.len() < 15) {
            self.keys.push_back(key);
        }
    }

    /// Makes the read and the write pointer of the buffer (40:1A, 40:1C) equal.
    pub fn clear(&mut self) {
        self.keys.clear();
    }

    /// C: `kbhit`
    #[must_use]
    pub fn kbhit(&self) -> bool {
        self.rest.is_some() || !self.keys.is_empty()
    }

    /// C: `getch`; 0 for a key without a character, then its scan code. `None`: the caller has to wait.
    pub fn getch(&mut self) -> Option<u8> {
        if let Some(scan) = self.rest.take() {
            return Some(scan);
        }
        let (c, scan) = self.keys.pop_front()?;
        if c == 0 {
            self.rest = Some(scan);
        }
        Some(c)
    }
}

#[cfg(test)]
mod tests {
    use super::Bios;

    #[test]
    fn keys() {
        let mut b = Bios::default();
        for code in [0x1e, 0x9e, 0x2a, 0x1e, 0xaa, 0x48, 0x1d, 0x10] {
            b.interrupt(code);
        }
        let keys: Vec<u8> = std::iter::from_fn(|| b.getch()).collect();
        assert_eq!(keys, [b'a', b'A', 0, 0x48, 0x11]);
        assert!(!b.kbhit());
    }
}
