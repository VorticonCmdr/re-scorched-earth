use scorch_core::platform::host::{Frame, Host, InputEvent, TextCells};

/// Nobody looks and nobody types: only the results count.
pub struct Quiet;

impl Host for Quiet {
    fn sync(&mut self, _: u64) {}
    fn present(&mut self, _: &Frame) {}
    fn present_text(&mut self, _: &TextCells) {}
    fn poll_input(&mut self, _: u64) -> Option<InputEvent> {
        None
    }
    fn speaker(&mut self, _: u64, _: u32) {}
    fn store(&mut self, _: &str, _: Option<&[u8]>) {}
    /// 1995-06-04 12:00:00, as in `tools/oracle.py`
    fn start_time(&mut self) -> u32 {
        802_267_200
    }
    fn exit(&mut self, code: i16) -> ! {
        std::process::exit(code.into())
    }
}
