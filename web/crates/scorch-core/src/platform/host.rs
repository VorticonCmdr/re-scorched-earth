//! The connection to the outside. The browser has one implementation, the tests have another.

/// A finished picture.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Frame {
    pub width: u16,
    pub height: u16,
    pub pixels: Vec<u8>,
    /// 256 colours with red, green and blue from 0 to 63
    pub palette: [u8; 768],
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum InputEvent {
    /// `scan` is the code of a PC keyboard; `extended` keys send E0h before it
    Key { scan: u8, extended: bool, pressed: bool },
    /// All keys go up: the window lost the focus.
    ReleaseKeys,
    /// The system pointer is at this pixel of the picture.
    PointerAt { x: i16, y: i16 },
    /// Movement of a mouse that belongs to the game alone.
    PointerMoved { dx: i16, dy: i16 },
    /// Bit 0: left, bit 1: right, bit 2: middle.
    PointerButtons(u8),
    /// The values that a game port gives, and bits 0 and 1 for the buttons.
    Joystick { x: i16, y: i16, buttons: u8 },
}

/// The 80 x 25 characters of the text screen, each with its attribute.
pub type TextCells = [(u8, u8); 2000];

pub trait Host {
    /// The game has reached this time. Waits if that is ahead of the real time.
    fn sync(&mut self, nanoseconds: u64);
    fn present(&mut self, frame: &Frame);
    fn present_text(&mut self, cells: &TextCells);
    /// The next input that has happened up to this time.
    fn poll_input(&mut self, nanoseconds: u64) -> Option<InputEvent>;
    /// The speaker changes: input clocks (1,193,182 Hz) for one period of the tone, or 0 for silence.
    fn speaker(&mut self, nanoseconds: u64, divisor: u32);
    /// A file has changed, or is gone.
    fn store(&mut self, name: &str, data: Option<&[u8]>);
    /// Local time in seconds since 1970, at the start of the program.
    fn start_time(&mut self) -> u32;
    /// The program ends and does not come back.
    fn exit(&mut self, code: i16) -> !;
}
