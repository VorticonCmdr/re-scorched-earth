//! `scorch-core` in a web worker. The other side is `web/src/worker.ts`.
#![deny(unsafe_code)]

use scorch_core::exe::Exe;
use scorch_core::gallery;
use scorch_core::platform::files::Files;
use scorch_core::platform::host::{Frame, Host, InputEvent};
use wasm_bindgen::prelude::wasm_bindgen;

#[wasm_bindgen]
extern "C" {
    /// `WorkerHost` in `worker.ts`
    pub type JsHost;
    #[wasm_bindgen(method, js_name = waitUs)]
    fn wait_us(this: &JsHost, us: u32);
    #[wasm_bindgen(method)]
    fn present(this: &JsHost, width: u16, height: u16, pixels: &[u8], palette: &[u8]);
    /// -1, or bits 0 to 7 = scan code, 8 = extended, 9 = pressed
    #[wasm_bindgen(method, js_name = pollInput)]
    fn poll_input(this: &JsHost) -> i32;
    /// The text of a panic, before the program stops.
    #[wasm_bindgen(js_namespace = globalThis, js_name = scorchPanic)]
    fn scorch_panic(text: &str);
}

struct Browser(JsHost);

impl Host for Browser {
    fn wait_us(&mut self, us: u32) {
        self.0.wait_us(us);
    }

    fn present(&mut self, f: &Frame) {
        self.0.present(f.width, f.height, &f.pixels, &f.palette);
    }

    fn poll_input(&mut self) -> Option<InputEvent> {
        let word = u32::try_from(self.0.poll_input()).ok()?;
        let [scan, flags, ..] = word.to_le_bytes();
        Some(InputEvent::Key { scan, extended: flags & 1 != 0, pressed: flags & 2 != 0 })
    }
}

/// The files of the game, before it starts.
#[wasm_bindgen]
#[derive(Default)]
pub struct GameFiles(Files);

#[wasm_bindgen]
impl GameFiles {
    #[wasm_bindgen(constructor)]
    #[must_use]
    pub fn new() -> Self {
        Self::default()
    }

    pub fn add(&mut self, name: &str, data: Vec<u8>) {
        self.0.insert(name, data);
    }
}

/// Does not return if everything is right. The result is the text of the error.
#[wasm_bindgen]
#[must_use]
pub fn run(files: GameFiles, host: JsHost) -> String {
    std::panic::set_hook(Box::new(|info| scorch_panic(&info.to_string())));
    let Some(file) = files.0.get("SCORCH.EXE") else {
        return "SCORCH.EXE is missing".into();
    };
    match Exe::load(file) {
        Ok(exe) => gallery::run(&exe, &files.0, &mut Browser(host)),
        Err(e) => e.to_string(),
    }
}
