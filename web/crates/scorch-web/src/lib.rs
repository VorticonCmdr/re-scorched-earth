//! `scorch-core` in a web worker. The other side is `web/src/worker.ts`.
#![deny(unsafe_code)]

use scorch_core::exe::Exe;
use scorch_core::game::game_main;
use scorch_core::platform::files::Files;
use scorch_core::platform::host::{Frame, Host, InputEvent, TextCells};
use scorch_core::state::Game;
use wasm_bindgen::prelude::wasm_bindgen;

#[wasm_bindgen]
extern "C" {
    /// `WorkerHost` in `worker.ts`
    pub type JsHost;
    /// times are milliseconds
    #[wasm_bindgen(method)]
    fn sync(this: &JsHost, time: f64);
    #[wasm_bindgen(method)]
    fn present(this: &JsHost, width: u16, height: u16, pixels: &[u8], palette: &[u8]);
    #[wasm_bindgen(method, js_name = presentText)]
    fn present_text(this: &JsHost, cells: &[u8]);
    /// `event` in `shared.ts`
    #[wasm_bindgen(method, js_name = pollInput)]
    fn poll_input(this: &JsHost) -> Option<i32>;
    #[wasm_bindgen(method)]
    fn speaker(this: &JsHost, time: f64, divisor: u32);
    #[wasm_bindgen(method)]
    fn store(this: &JsHost, name: &str, data: &[u8]);
    #[wasm_bindgen(method)]
    fn remove(this: &JsHost, name: &str);
    #[wasm_bindgen(method, js_name = startTime)]
    fn start_time(this: &JsHost) -> u32;
    /// Throws an exception, which ends the program.
    #[wasm_bindgen(method)]
    fn exit(this: &JsHost, code: i16);
    /// The text of a panic, before the program stops.
    #[wasm_bindgen(js_namespace = globalThis, js_name = scorchPanic)]
    fn scorch_panic(text: &str);
}

struct Browser(JsHost);

/// Takes an event of `shared.ts` apart: 12 bits for x, 12 for y, 4 for buttons, 4 for its kind.
fn event(word: i32) -> Option<InputEvent> {
    let x = i16::try_from(word << 20 >> 20).ok()?;
    let y = i16::try_from(word << 8 >> 20).ok()?;
    let [low, flags, _, high] = word.to_le_bytes();
    Some(match high >> 4 {
        0 => InputEvent::Key { scan: low, extended: flags & 1 != 0, pressed: flags & 2 != 0 },
        1 => InputEvent::ReleaseKeys,
        2 => InputEvent::PointerAt { x, y },
        3 => InputEvent::PointerMoved { dx: x, dy: y },
        4 => InputEvent::PointerButtons(low),
        5 => InputEvent::Joystick { x, y, buttons: high & 15 },
        _ => return None,
    })
}

fn milliseconds(nanoseconds: u64) -> f64 {
    let whole = u32::try_from(nanoseconds / 1_000_000).unwrap_or(u32::MAX);
    f64::from(whole) + f64::from(u32::try_from(nanoseconds % 1_000_000).unwrap_or_default()) / 1e6
}

impl Host for Browser {
    fn sync(&mut self, nanoseconds: u64) {
        self.0.sync(milliseconds(nanoseconds));
    }

    fn present(&mut self, f: &Frame) {
        self.0.present(f.width, f.height, &f.pixels, &f.palette);
    }

    fn present_text(&mut self, cells: &TextCells) {
        self.0.present_text(&cells.iter().flat_map(|(c, a)| [*c, *a]).collect::<Vec<_>>());
    }

    fn poll_input(&mut self, _: u64) -> Option<InputEvent> {
        self.0.poll_input().and_then(event)
    }

    fn speaker(&mut self, nanoseconds: u64, divisor: u32) {
        self.0.speaker(milliseconds(nanoseconds), divisor);
    }

    fn store(&mut self, name: &str, data: Option<&[u8]>) {
        match data {
            Some(data) => self.0.store(name, data),
            None => self.0.remove(name),
        }
    }

    fn start_time(&mut self) -> u32 {
        self.0.start_time()
    }

    fn exit(&mut self, code: i16) -> ! {
        self.0.exit(code);
        unreachable!("exit has thrown an exception")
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

/// Returns only the text of an error: the program itself ends with `Host::exit`. `environment` has `NAME=value`.
#[wasm_bindgen]
#[must_use]
pub fn run(files: GameFiles, host: JsHost, args: Vec<String>, environment: Vec<String>, seed: Option<u16>) -> String {
    std::panic::set_hook(Box::new(|info| scorch_panic(&info.to_string())));
    let Some(file) = files.0.get("SCORCH.EXE") else {
        return "SCORCH.EXE is missing".into();
    };
    let exe = match Exe::load(file) {
        Ok(exe) => exe,
        Err(e) => return e.to_string(),
    };
    let mut g = Game::new(exe, files.0, Box::new(Browser(host)));
    g.machine.seed = seed;
    g.machine.environment =
        environment.iter().filter_map(|v| v.split_once('=')).map(|(name, value)| (name.into(), value.into())).collect();
    game_main(&mut g, &args.into_iter().map(String::into_bytes).collect::<Vec<_>>())
}
