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
}

pub trait Host {
    /// Waits until there is input or the time is over.
    fn wait_us(&mut self, us: u32);
    fn present(&mut self, frame: &Frame);
    fn poll_input(&mut self) -> Option<InputEvent>;
}
