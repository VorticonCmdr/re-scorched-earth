//! `videomodes.c`.

use crate::exe::Exe;
use crate::exe::addresses::videomodes as at;
use crate::exe::{FarPtr, Value};
use crate::table::Table;

/// An entry of `g_video_modes`. The functions of its driver are methods of `Game` in `gfxvars.rs`.
#[derive(Clone, Debug, Default)]
pub struct GraphicsMode {
    pub name: &'static [u8],
    /// 0 until `fg_driver_init` has asked Fastgraph, except for 360x480
    pub width: i16,
    pub height: i16,
    pub colors: i16,
    /// height / width of a pixel
    pub aspect: f64,
    /// for Fastgraph; 0 = the game's own 360x480
    pub mode: i16,
}

impl GraphicsMode {
    fn table(exe: &'static Exe) -> Table<Self> {
        let int = |r: &[u8], i: usize| i16::from_le_bytes([r[i], r[i + 1]]);
        let mode = |r: &[u8; 0x44]| Self {
            name: exe.text_at(FarPtr::read(r)),
            width: int(r, 4),
            height: int(r, 6),
            colors: int(r, 8),
            aspect: f64::read(&r[0xa..]),
            mode: int(r, 0x42),
        };
        Table::from(exe.raw(&at::G_VIDEO_MODES).as_chunks().0.iter().map(mode).collect::<Vec<_>>())
    }
}

pub struct State {
    pub video_modes: Table<GraphicsMode>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { video_modes: GraphicsMode::table(exe) }
    }
}
