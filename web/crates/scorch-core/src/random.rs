//! random.c -- the R250 random-number module (3bf9).

use crate::platform::crt::CrtRand;
use crate::platform::num::unsigned;
use crate::platform::x87::X87;

const SIZE: usize = 250;

#[derive(Clone, Debug)]
pub struct Random {
    /// C: `g_rand_table`
    pub table: [u16; SIZE],
    /// C: `g_random_index`
    pub index: usize,
    /// C: `g_gauss_has_spare`, `g_gauss_spare`
    pub gauss_spare: Option<f64>,
}

impl Default for Random {
    fn default() -> Self {
        Self { table: [0; SIZE], index: 0, gauss_spare: None }
    }
}

impl Random {
    /// `random_init` (3bf9:0004): fills the table and makes 16 rows independent of each other.
    pub fn random_init(&mut self, crt: &mut CrtRand, seed: u16) {
        crt.srand(seed);
        self.index = 0;
        for v in &mut self.table {
            *v = crt.rand();
        }
        for v in &mut self.table {
            if crt.rand() > 0x4000 {
                *v |= 0x8000;
            }
        }
        let mut or_mask = 0x8000;
        let mut and_mask = 0xFFFF;
        for v in self.table.iter_mut().skip(3).step_by(11).take(16) {
            *v = *v & and_mask | or_mask;
            and_mask >>= 1;
            or_mask >>= 1;
        }
    }

    /// `random_raw` (3bf9:0099)
    pub fn random_raw(&mut self) -> u16 {
        let other = if self.index >= 147 { self.index - 147 } else { self.index + 103 };
        let r = self.table[self.index] ^ self.table[other];
        self.table[self.index] = r;
        self.index = if self.index >= 249 { 0 } else { self.index + 1 };
        r
    }

    /// `random_unit` (3bf9:00f7): 0.0 to 1.0
    pub fn random_unit(&mut self) -> X87 {
        X87::from(self.random_raw()) / X87::from(65535.0_f32)
    }

    /// `random_gauss` (3bf9:0275): normal distribution around 0.5, limited to 0 to 1.
    pub fn random_gauss(&mut self) -> X87 {
        let x = X87::from;
        if let Some(spare) = self.gauss_spare.take() {
            return x(spare);
        }
        let (v1, v2, s) = loop {
            let v1 = f64::from(self.random_unit() * x(2.0) - x(1.0));
            let v2 = f64::from(self.random_unit() * x(2.0) - x(1.0));
            let s = f64::from(x(v1) * x(v1) + x(v2) * x(v2));
            if s < 1.0 {
                break (v1, v2, s);
            }
        };
        let s = f64::from(x(-2.0) * X87::ln(s) / x(s));
        let s = f64::from(x(s).sqrt());
        let in_range = |v: f64| {
            let scaled = f64::from(x(f64::from(x(v) * x(s))) / x(8.0) + x(0.5));
            scaled.clamp(0.0, 1.0)
        };
        let result = in_range(v1);
        self.gauss_spare = Some(in_range(v2));
        x(result)
    }

    /// `random_direction` (3bf9:03f4): a vector of varying length.
    pub fn random_direction(&mut self) -> (f64, f64) {
        let x = X87::from;
        loop {
            let a = f64::from(self.random_unit() - x(0.5));
            let b = f64::from(self.random_unit() - x(0.5));
            let c = f64::from(self.random_unit() - x(0.5));
            let len2 = f64::from(x(a) * x(a) + x(b) * x(b) + x(c) * x(c));
            if len2 >= 0.001 {
                return (f64::from(x(a) / x(len2)), f64::from(x(b) / x(len2)));
            }
        }
    }

    /// `random_below` (3bf9:048b): 0 to n-1, and 0 for n = 0 without using up a random number.
    ///
    /// C divides `unsigned` by `int`, so a negative n counts as a large number.
    pub fn random_below(&mut self, n: i16) -> i16 {
        if n == 0 {
            return 0;
        }
        crate::platform::num::signed(self.random_raw() % unsigned(n))
    }
}

/// `pick_weighted` (3bf9:0165): an index with the probabilities `w`, which must add up to 1.
///
/// The original counts on after the last subtraction, so the result is one too high. Moron buys the wrong
/// items because of that.
pub fn pick_weighted(crt: &mut CrtRand, w: &[f64]) -> usize {
    let mut remaining = f64::from(X87::from(crt.rand()) / X87::from(32767.0_f32));
    let mut i = 0;
    while remaining > 0.0 && i < w.len() {
        remaining = f64::from(X87::from(remaining) - X87::from(w[i]));
        i += 1;
    }
    if i >= w.len() { w.len().saturating_sub(1) } else { i }
}

/// `normalize_weights` (3bf9:01d5): makes the sum 1. If there is no weight, the first one gets everything.
pub fn normalize_weights(w: &mut [f64]) {
    let mut sum = 0.0;
    for &v in w.iter() {
        sum = f64::from(X87::from(sum) + X87::from(v));
    }
    if sum > 0.0 {
        let factor = f64::from(X87::from(1.0) / X87::from(sum));
        for v in w {
            *v = f64::from(X87::from(*v) * X87::from(factor));
        }
    } else if let Some(first) = w.first_mut() {
        *first = 1.0;
    }
}
