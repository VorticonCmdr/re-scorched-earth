use scorch_core::bigint::BigInt;
use scorch_core::bigintio::{bigint_read, bigint_to_string, bigint_write};
use scorch_core::guidance::{Barrel, KeepAngle, NoPower, Physics, Shooter, solve_power};
use scorch_core::platform::crt::CrtRand;
use scorch_core::platform::x87::X87;
use scorch_core::projectiles::{Motion, StepRates};
use scorch_core::random::Random;
use scorch_core::walkline::{Walk, walk_line};
use std::error::Error;
use std::fmt::Debug;
use std::path::Path;
use std::str::{FromStr, SplitWhitespace};

type Res<T> = Result<T, Box<dyn Error>>;

/// The words of a line.
struct Words<'a>(SplitWhitespace<'a>);

impl<'a> Words<'a> {
    fn word(&mut self) -> Res<&'a str> {
        self.0.next().ok_or_else(|| "line too short".into())
    }
    fn int<T: FromStr<Err: Error + 'static>>(&mut self) -> Res<T> {
        Ok(self.word()?.parse()?)
    }
    fn double(&mut self) -> Res<f64> {
        Ok(f64::from_bits(u64::from_str_radix(self.word()?, 16)?))
    }
    fn doubles<const N: usize>(&mut self) -> Res<[f64; N]> {
        let mut v = [0.0; N];
        for x in &mut v {
            *x = self.double()?;
        }
        Ok(v)
    }
    fn extended(&mut self) -> Res<Ext> {
        extended(self.word()?)
    }
}

/// An 80-bit number, to compare. Zero has no sign here.
#[derive(PartialEq, Clone, Copy)]
struct Ext(u64, u16);

impl Debug for Ext {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "{:016x}:{:04x}", self.0, self.1)
    }
}

fn extended(s: &str) -> Res<Ext> {
    let (m, e) = s.split_once(':').ok_or("no 80-bit number")?;
    Ok(Ext(u64::from_str_radix(m, 16)?, u16::from_str_radix(e, 16)?))
}

fn ext(v: X87) -> Ext {
    match v.to_bits() {
        (0, _) => Ext(0, 0),
        (m, e) => Ext(m, e),
    }
}

/// Runs one file: `f` returns the texts of our results and those of the original.
fn file(folder: &str, name: &str, f: fn(&mut Words) -> Res<(String, String)>) -> Res<bool> {
    let text = std::fs::read_to_string(Path::new(folder).join(name).with_extension("txt"))?;
    let (mut count, mut wrong) = (0, 0);
    for line in text.lines() {
        let (ours, theirs) = f(&mut Words(line.split_whitespace())).map_err(|e| format!("{name}: {e}: {line}"))?;
        count += 1;
        if ours != theirs {
            wrong += 1;
            if wrong <= 3 {
                println!("  {name}: {line:.200}\n    ours     {ours:.200}\n    original {theirs:.200}");
            }
        }
    }
    println!("{name:12} {count:6} compared, {wrong:5} differ");
    Ok(wrong == 0)
}

fn pair(a: impl Debug, b: impl Debug) -> (String, String) {
    (format!("{a:?}"), format!("{b:?}"))
}

pub fn check(folder: &str) -> Res<bool> {
    let results = [
        file(folder, "arith", arith)?,
        file(folder, "functions", functions)?,
        file(folder, "random", random)?,
        file(folder, "bigint", bigint)?,
        file(folder, "walk_line", walk)?,
        file(folder, "solve_power", power)?,
        file(folder, "step_rates", step_rates)?,
        file(folder, "shot_step", shot_step)?,
        file(folder, "flights", flight)?,
    ];
    Ok(results.iter().all(|&ok| ok))
}

fn arith(w: &mut Words) -> Res<(String, String)> {
    let [a, b, c] = w.doubles()?;
    let c = X87::from(c);
    let q = X87::from(a) / X87::from(b);
    let inverse = if q == X87::ZERO { X87::ZERO } else { c / q };
    let ours = [ext(q + c), ext(q - c), ext(q * c), ext(inverse), ext(q.abs().sqrt())];
    let mut theirs = ours;
    for t in &mut theirs {
        *t = w.extended()?;
    }
    let stored = [q + c, q - c, q * c].map(|v| f64::from(v).abs().to_bits());
    Ok(pair((ours, stored), (theirs, w.doubles::<3>()?.map(|v| v.abs().to_bits()))))
}

fn functions(w: &mut Words) -> Res<(String, String)> {
    let [a, b] = w.doubles()?;
    let ours = [X87::sin(a), X87::cos(a), X87::tan(a), X87::atan(b), X87::atan2(b, a), X87::ln(b.abs())].map(ext);
    let mut theirs = ours;
    for t in &mut theirs {
        *t = w.extended()?;
    }
    Ok(pair(ours, theirs))
}

fn random(w: &mut Words) -> Res<(String, String)> {
    let (mut crt, mut r) = (CrtRand::default(), Random::default());
    r.random_init(&mut crt, w.int()?);
    let (mut ours, mut theirs) = (Vec::new(), Vec::new());
    for word in w.0.by_ref() {
        theirs.push(word.to_owned());
        ours.push(match word.split_at(1) {
            ("b", rest) => {
                let n = rest.split('=').next().unwrap_or("").parse()?;
                format!("b{n}={}", r.random_below(n))
            }
            ("u", _) => format!("u{:?}", ext(r.random_unit())),
            ("g", _) => format!("g{:?}", ext(r.random_gauss())),
            _ => return Err("unknown entry".into()),
        });
    }
    Ok((ours.join(" "), theirs.join(" ")))
}

fn bigint(w: &mut Words) -> Res<(String, String)> {
    let hex = |b: &BigInt| b.words().iter().map(|d| format!("{d:04x}")).collect::<String>();
    let mut number = || -> Res<BigInt> {
        let text = w.0.next().ok_or("too short")?;
        let words = (0..text.len()).step_by(4).map(|i| u16::from_str_radix(&text[i..i + 4], 16));
        Ok(BigInt::from_words(words.collect::<Result<_, _>>()?))
    };
    let (a, b) = (number()?, number()?);
    let theirs: Vec<&str> = w.0.by_ref().collect();
    let mut ours = vec![hex(&(&a + &b)), hex(&(&a - &b)), hex(&(&a * &b)), hex(&(&a / &b)), hex(&(&a % &b)), hex(&-&a)];
    ours.extend([u8::from(a < b), u8::from(a > b)].map(|v| v.to_string()));
    ours.extend([a.to_int().to_string(), a.to_long().to_string(), bigint_to_string(&a)]);
    let mut saved = Vec::new();
    bigint_write(&a, &mut saved);
    if bigint_read(&mut &saved[..]) != Some(BigInt::from_digits(a.words().to_vec())) {
        return Err("a saved number is read back wrongly".into());
    }
    for (o, t) in ours.iter_mut().zip(&theirs) {
        if *t == "-" {
            "-".clone_into(o); // undefined in the original
        }
    }
    Ok((ours.join(" "), theirs.join(" ")))
}

fn walk(w: &mut Words) -> Res<(String, String)> {
    let (x0, y0, x1, y1) = (w.int()?, w.int()?, w.int()?, w.int()?);
    let limit: u32 = w.int()?;
    let (mut n, mut sum) = (0, 0u32);
    walk_line(x0, y0, x1, y1, |x, y| {
        n += 1;
        for v in [x, y] {
            sum = sum.wrapping_mul(31).wrapping_add(u32::from(scorch_core::platform::num::unsigned(v)));
        }
        if n == limit { Walk::Stop } else { Walk::On }
    });
    Ok(pair((n, sum), (w.int::<u32>()?, w.int::<u32>()?)))
}

fn power(w: &mut Words) -> Res<(String, String)> {
    let barrel = Barrel { length: w.int()?, base: (w.int()?, w.int()?) };
    let (x, y) = (w.int()?, w.int()?);
    let mut angle = w.int()?;
    let shooter = Shooter { x, y, barrel, facing: w.int()?, health: w.int()? };
    let (tx, ty) = (w.int()?, w.int()?);
    let keep = if w.int::<u8>()? == 1 { KeepAngle::Yes } else { KeepAngle::No };
    let physics = Physics { wind: w.int()?, gravity: w.double()?, pixel_aspect: w.double()? };
    let ours = match solve_power(&shooter, &mut angle, &physics, tx, ty, keep) {
        Ok(p) => p,
        Err(NoPower::OutOfReach) => -1,
        Err(NoPower::WrongAngle) => -2,
    };
    Ok(pair((ours, angle), (w.int::<i16>()?, w.int::<i16>()?)))
}

fn step_rates(w: &mut Words) -> Res<(String, String)> {
    let (delay, speed, shots, wind) = (w.int()?, w.int()?, w.int()?, w.int()?);
    let fast = w.int::<u8>()? == 1;
    let r = StepRates::new(StepRates::fineness(delay, speed, shots), w.double()?, wind, fast);
    let [gravity, wind, time] = w.doubles()?;
    Ok(pair(r, StepRates { gravity, wind, time }))
}

fn motion(w: &mut Words) -> Res<Motion> {
    let [vx, vy, px, py] = w.doubles()?;
    Ok(Motion { vx, vy, px, py })
}

fn shot_step(w: &mut Words) -> Res<(String, String)> {
    let mut m = motion(w)?;
    let [gravity, wind, time, drag] = w.doubles()?;
    m.limit_speed();
    m.advance(&StepRates { gravity, wind, time }, drag, w.int::<u8>()? == 1);
    Ok(pair(m, motion(w)?))
}

fn flight(w: &mut Words) -> Res<(String, String)> {
    let mut m = motion(w)?;
    let [gravity, wind, time, drag] = w.doubles()?;
    let in_air = w.int::<u8>()? == 1;
    for _ in 0..w.int::<u32>()? {
        m.limit_speed();
        m.advance(&StepRates { gravity, wind, time }, drag, in_air);
    }
    Ok(pair(m, motion(w)?))
}
