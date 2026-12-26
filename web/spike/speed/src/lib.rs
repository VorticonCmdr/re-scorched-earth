//! Phase 0.5: runs one operation n times, for timing from JavaScript.
use scorch_core::platform::x87::X87;
use std::hint::black_box;
use wasm_bindgen::prelude::wasm_bindgen;

#[wasm_bindgen]
#[must_use]
pub fn repeat(what: &str, n: u32) -> f64 {
    let x = X87::from;
    let f: fn(f64) -> X87 = match what {
        "load" => X87::from,
        "add" => |v| X87::from(v) + X87::from(1.1),
        "mul" => |v| X87::from(v) * X87::from(1.1),
        "div" => |v| X87::from(v) / X87::from(1.1),
        "sqrt" => |v| X87::from(v).sqrt(),
        "sin" => X87::sin,
        "tan" => X87::tan,
        "atan" => X87::atan,
        "ln" => X87::ln,
        _ => |_| X87::ZERO,
    };
    let mut v = 0.7;
    for _ in 0..n {
        // includes storing the result as a double
        v = 0.7 + black_box(f64::from(f(black_box(v)))).abs().min(1.0) * 1e-3;
    }
    f64::from(x(v))
}
