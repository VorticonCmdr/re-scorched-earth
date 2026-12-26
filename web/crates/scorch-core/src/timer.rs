//! The fast timer (`timer.c`, segment 4b59).
//!
//! `timer_set_rate(200)` and `timer_isr` belong to the virtual clock (`platform/clock.rs`), which always runs at the
//! high rate. The timer needs no restoring at the end.

use crate::platform::clock::Work;
use crate::platform::num::low_tick;
use crate::state::Game;

/// C: `g_timer_ticks`, about 3,649 ticks in a second; starts again at 0 every 18 seconds
pub fn timer_ticks(g: &mut Game) -> u16 {
    g.spend(Work::ReadTicks);
    low_tick(g.machine.clock.ticks())
}
