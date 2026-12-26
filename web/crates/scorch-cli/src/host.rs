use scorch_core::platform::host::{Frame, Host, InputEvent, TextCells};
use std::cell::RefCell;
use std::collections::VecDeque;
use std::rc::Rc;

/// Input with its time in nanoseconds, in this order.
pub type Waiting = Rc<RefCell<VecDeque<(u64, InputEvent)>>>;

/// Nobody looks; keys come from a list.
#[derive(Default)]
pub struct Script(Waiting);

impl Script {
    /// The list, to add to it while the game runs.
    pub fn waiting(&self) -> Waiting {
        Rc::clone(&self.0)
    }
}

impl Host for Script {
    fn sync(&mut self, _: u64) {}
    fn present(&mut self, _: &Frame) {}
    fn present_text(&mut self, _: &TextCells) {}
    fn poll_input(&mut self, now: u64) -> Option<InputEvent> {
        let mut list = self.0.borrow_mut();
        list.front().filter(|(t, _)| *t <= now)?;
        list.pop_front().map(|(_, event)| event)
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
