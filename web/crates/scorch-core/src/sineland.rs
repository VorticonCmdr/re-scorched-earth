//! Land as a sum of sine waves (`sineland.cpp`, segment 2e50 from 0ee9 on). Nothing in the game uses it.

use crate::environment::{Land, LandGenerator};
use crate::exe::Exe;
use crate::exe::addresses::sineland as at;
use crate::platform::x87::{X87, x87};
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub wave_count: i16,
    pub wave_frequency: Table<f64>,
    pub wave_height: Table<f64>,
    pub wave_phase: Table<f64>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            wave_count: exe.get(&at::G_WAVE_COUNT),
            wave_frequency: Table::new(10),
            wave_height: Table::new(10),
            wave_phase: Table::new(10),
        }
    }
}

/// `sine_land_choose_waves` (2e50:0ee9): 2 to 5 waves, each lower and shorter than the one before
#[expect(clippy::approx_constant, reason = "the original has pi with these digits only")]
pub fn sine_land_choose_waves(g: &mut Game, width: i16, height: i16) {
    let (smallest, most, shortest) = (10, 5, 10_i16);
    let lowest = f64::from(x87(3.14159) / x87(width * 2));
    let highest = f64::from(x87(6.28318) / x87(shortest));
    loop {
        let mut frequency = f64::from(x87(lowest) * x87(4.0));
        let mut rest = height - 30;
        g.sineland.wave_count = 0;
        while rest > smallest && g.sineland.wave_count < most {
            let n = g.sineland.wave_count;
            let wave_height = f64::from(g.random.random_gauss() * x87(rest) * x87(0.5));
            g.sineland.wave_height[n] = wave_height;
            g.sineland.wave_frequency[n] = loop {
                let f = f64::from(g.random.random_gauss() * x87(frequency));
                if f >= lowest && f <= highest {
                    break f;
                }
            };
            g.sineland.wave_phase[n] = g.random.random_below(300).into();
            rest = (x87(rest) - x87(wave_height) * x87(2.0)).trunc_to_i16();
            frequency = (x87(frequency) * x87(4.0)).into();
            g.sineland.wave_count += 1;
        }
        if g.sineland.wave_count >= 2 {
            return;
        }
    }
}

/// `SineLand`
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct SineLand {
    pub land: Land,
}

impl LandGenerator for SineLand {
    const IS_FILE: bool = false;

    fn land(&mut self) -> &mut Land {
        &mut self.land
    }

    /// `land_draw_sines` (2e50:1037)
    fn draw(&mut self, g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
        sine_land_choose_waves(g, right - left + 1, bottom - top + 1);
        let sum = (1..g.sineland.wave_count)
            .fold(g.sineland.wave_height[0], |y, i| (x87(y) + x87(g.sineland.wave_height[i])).into());
        let range = (x87(bottom - top - 20) - x87(2.0) * x87(sum)).trunc_to_i16();
        let base = (x87(g.random.random_below(range)) + (x87(top) + x87(sum))).trunc_to_i16();
        let mut x = if self.land.direction == 1 { left } else { right };
        for n in 1..=right - left + 1 {
            let s = &g.sineland;
            let y = (0..s.wave_count).fold(f64::from(base), |y, j| {
                let angle = f64::from(x87(s.wave_frequency[j]) * (x87(s.wave_phase[j]) + x87(n)));
                (X87::sin(angle) * x87(s.wave_height[j]) + x87(y)).into()
            });
            self.land.draw_column(g, x, x87(y).trunc_to_i16());
            x += if self.land.direction == 1 { 1 } else { -1 };
        }
    }
}
