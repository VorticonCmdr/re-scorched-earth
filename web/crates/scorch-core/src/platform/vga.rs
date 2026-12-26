//! Video memory and palette of the 360x480 mode, with the addressing of the original (`x360mode.asm`, segment
//! 4d6e): 4 planes of 64 KB, 90 bytes a line. Coordinates outside of the screen land somewhere in this memory.

use super::host::Frame;
use super::num::unsigned;

const PLANE: usize = 0x10000;
const ROW_BYTES: u16 = 90;
pub const WIDTH: u16 = 360;
pub const HEIGHT: u16 = 480;

pub struct Vga {
    /// the 4 planes, one after the other
    planes: Vec<u8>,
    /// 256 colours with red, green and blue from 0 to 63
    dac: [u8; 768],
}

impl Default for Vga {
    fn default() -> Self {
        Self { planes: vec![0; 4 * PLANE], dac: [0; 768] }
    }
}

/// Index in `planes`. The 16-bit registers of the original wrap.
fn address(x: i16, y: i16) -> usize {
    let x = unsigned(x);
    let offset = unsigned(y).wrapping_mul(ROW_BYTES).wrapping_add(x >> 2);
    usize::from(x & 3) * PLANE + usize::from(offset)
}

impl Vga {
    /// `x360_put_pixel` (4d6e:004a)
    pub fn put_pixel(&mut self, x: i16, y: i16, color: u8) {
        if let Some(p) = self.planes.get_mut(address(x, y)) {
            *p = color;
        }
    }

    /// `x360_get_pixel` (4d6e:007d)
    #[must_use]
    pub fn get_pixel(&self, x: i16, y: i16) -> u8 {
        self.planes.get(address(x, y)).copied().unwrap_or_default()
    }

    pub fn set_color(&mut self, index: u8, rgb: [u8; 3]) {
        let at = usize::from(index) * 3;
        for (d, c) in self.dac.iter_mut().skip(at).zip(rgb) {
            *d = c & 63;
        }
    }

    /// What the monitor shows.
    #[must_use]
    pub fn frame(&self) -> Frame {
        let mut pixels = Vec::with_capacity(usize::from(WIDTH) * usize::from(HEIGHT));
        for y in 0..usize::from(HEIGHT) {
            for x in 0..usize::from(WIDTH) {
                let at = (x & 3) * PLANE + y * usize::from(ROW_BYTES) + (x >> 2);
                pixels.push(self.planes.get(at).copied().unwrap_or_default());
            }
        }
        Frame { width: WIDTH, height: HEIGHT, pixels, palette: self.dac }
    }
}

#[cfg(test)]
mod tests {
    use super::Vga;

    #[test]
    fn coordinates_wrap_as_in_video_memory() {
        let mut v = Vga::default();
        v.put_pixel(360, 7, 9);
        assert_eq!(v.get_pixel(0, 8), 9);
        v.put_pixel(5, -1, 3);
        assert_eq!(v.get_pixel(5, -1), 3);
        assert!(v.frame().pixels.iter().filter(|p| **p != 0).eq([9_u8].iter()));
    }
}
