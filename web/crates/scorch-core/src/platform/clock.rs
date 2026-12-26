//! The virtual clock. Every platform call costs time, so the game runs as fast as on a 486DX2-66, and a run
//! with the same input is always the same.
//!
//! The costs were fitted to rounds in DOSBox (26,800 cycles) with `tools/oracle_clock.py`. `tools/oracle.py` has
//! the same table.

/// Input clocks of the timer chip in a second.
const TIMER_CLOCK: u64 = 1_193_182;
/// One pass of the timer counter in 1/1000 input clocks: the divisor is 327 and mode 3 counts in steps of two.
const HALF_PERIOD: u64 = 163_500;
/// Ticks of the game's fast timer for one tick of the BIOS clock.
const TICKS_PER_BIOS_TICK: u64 = 201;

/// What costs time. Calculations that call no platform function have a variant too, if they take long.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Work {
    PutPixel,
    GetPixel,
    HLine {
        pixels: u32,
    },
    VLine {
        pixels: u32,
    },
    Fill {
        pixels: u32,
    },
    Image {
        pixels: u32,
    },
    PollKey,
    PollPointer,
    ReadTicks,
    PaletteEntries {
        count: u32,
    },
    /// one round of the floating point loop in `measure_mips`
    FloatBatch,
    /// one call of `update_projectiles`
    FlightStep,
    /// one call of `flight_check_pixel`
    FlightPixel,
    /// one call of `draw_sky_pixel`
    SkyPixel,
    /// one call of `draw_dirt_pixel`
    DirtPixel,
    /// one call of `disc_offset_to_screen`, with its share of the other disc functions
    DiscPoint,
    /// one call of `fread`; a scanned mountain has one for two pixels
    FileRead,
    /// one call of `draw_text`
    Text,
    /// one character that it draws
    Glyph,
}

impl Work {
    fn nanoseconds(self) -> u64 {
        let each = |call: u64, pixel: u64, n: u32| call + pixel * u64::from(n);
        match self {
            Self::PutPixel => 1480,
            Self::GetPixel => 2190,
            Self::HLine { pixels } => each(1200, 410, pixels),
            Self::VLine { pixels } => each(1100, 112, pixels),
            Self::Fill { pixels } => each(1300, 150, pixels),
            Self::Image { pixels } => each(1400, 112, pixels),
            Self::PollKey | Self::PollPointer => 9000,
            Self::ReadTicks => 1500,
            Self::PaletteEntries { count } => each(0, 4000, count),
            Self::FloatBatch => 30_170,
            Self::FlightStep => 13_280,
            Self::FlightPixel => 14_580,
            Self::SkyPixel => 2650,
            Self::DirtPixel => 2200,
            Self::DiscPoint => 2950,
            Self::FileRead => 7250,
            Self::Text => 11_660,
            Self::Glyph => 58_040,
        }
    }
}

/// Virtual time since the start of the program.
#[derive(Clone, Debug, Default)]
pub struct Clock {
    nanoseconds: u64,
}

impl Clock {
    pub fn charge(&mut self, work: Work) {
        self.nanoseconds += work.nanoseconds();
    }

    #[must_use]
    pub const fn nanoseconds(&self) -> u64 {
        self.nanoseconds
    }

    /// Goes on to a time, if it is not over yet.
    pub fn wait_until(&mut self, nanoseconds: u64) {
        self.nanoseconds = self.nanoseconds.max(nanoseconds);
    }

    /// Ticks of the game's timer, about 3,649 in a second. The game sees the low 16 bits.
    #[must_use]
    pub const fn ticks(&self) -> u64 {
        self.nanoseconds * TIMER_CLOCK / (HALF_PERIOD * 1_000_000) / 2
    }

    /// Borland's `delay`, which expects a timer at its normal speed. With the game's fast one it waits for a sum of
    /// counter value and time in which it takes each interrupt for 65,536 input clocks, so `delay(15)` is over
    /// after less than a millisecond.
    pub fn delay(&mut self, ms: u16) {
        const FIRST: u64 = 0xffff - 327;
        let clocks = self.nanoseconds * TIMER_CLOCK / 1_000_000;
        let (passes, within) = (clocks / HALF_PERIOD, clocks % HALF_PERIOD);
        let count = FIRST + 2 * (within / 1000);
        let target = count + u64::from(ms) * 2386;
        let (high, low) = (target >> 16, target & 0xffff);
        let mut end = if high == 0 { clocks } else { (passes + high) * HALF_PERIOD };
        if low > if high == 0 { count } else { FIRST } {
            end = end.max((passes + high) * HALF_PERIOD + HALF_PERIOD.min(low.saturating_sub(FIRST) / 2 * 1000));
        }
        self.wait_until((end * 1_000_000).div_ceil(TIMER_CLOCK));
    }

    /// Ticks of the BIOS clock, 18.2 in a second.
    #[must_use]
    pub const fn bios_ticks(&self) -> u64 {
        self.ticks() / TICKS_PER_BIOS_TICK
    }
}

#[cfg(test)]
mod tests {
    use super::{Clock, Work};

    #[test]
    fn ticks_of_ten_seconds() {
        let mut c = Clock::default();
        c.wait_until(10_000_000_000);
        assert_eq!(c.ticks(), 36_488);
        assert_eq!(c.bios_ticks(), 181);
        c.wait_until(5);
        assert_eq!(c.nanoseconds(), 10_000_000_000);
        c.charge(Work::HLine { pixels: 10 });
        assert_eq!(c.nanoseconds(), 10_000_005_300);
    }
}
