use scorch_core::platform::x87::X87;
use scorch_core::projectiles::{Motion, StepRates};
use std::hint::black_box;
use std::time::Instant;

fn time(name: &str, mut f: impl FnMut(f64) -> f64) {
    const N: u32 = 200_000;
    let start = Instant::now();
    let mut v = 0.7;
    for _ in 0..N {
        v = 0.7 + black_box(f(black_box(v))).abs().min(1.0) * 1e-3;
    }
    println!("{name:10} {:7.1} ns", start.elapsed().as_secs_f64() * 1e9 / f64::from(N));
}

pub fn print() {
    let x = X87::from;
    time("add", |v| f64::from(x(v) + x(1.1)));
    time("multiply", |v| f64::from(x(v) * x(1.1)));
    time("divide", |v| f64::from(x(v) / x(1.1)));
    time("sqrt", |v| f64::from(x(v).sqrt()));
    time("sin", |v| f64::from(X87::sin(v)));
    time("tan", |v| f64::from(X87::tan(v)));
    time("atan", |v| f64::from(X87::atan(v)));
    time("ln", |v| f64::from(X87::ln(v)));
    let rates = StepRates { gravity: 0.01, wind: 0.001, time: 0.0002 };
    let mut m = Motion { vx: 300.0, vy: 400.0, px: 100.0, py: 200.0 };
    time("shot step", |v| {
        m.vx = v;
        m.limit_speed();
        m.advance(&rates, 1.0, true);
        m.vy = 400.0;
        m.px
    });
}
