//! Parts of Borland's C library.

use super::num::low16;

/// `srand` and `rand`.
#[derive(Clone, Debug)]
pub struct CrtRand {
    pub state: u32,
}

impl Default for CrtRand {
    fn default() -> Self {
        Self { state: 1 }
    }
}

impl CrtRand {
    pub fn srand(&mut self, seed: u16) {
        self.state = u32::from(seed);
    }

    /// 0 to 32767
    pub fn rand(&mut self) -> u16 {
        self.state = self.state.wrapping_mul(0x015A_4E35).wrapping_add(1);
        low16(self.state >> 16) & 0x7FFF
    }
}
