//! Plays the scenes of `tools/oracle_scenes.py`: each call must have the same result, the same picture and the same time,
//! and at the end all variables must be equal. Each area of the game has its list of functions in a file of its own.

mod base;
mod computers;
mod economy;
mod land;
mod menus;
mod turns;
mod weapons;

use crate::host::{Script, Tones, Waiting};
use crate::pictures::game;
use crate::snapshot::Snapshot;
use scorch_core::dialog::DialogId;
use scorch_core::platform::host::InputEvent;
use scorch_core::platform::num::low16;
use scorch_core::player::PlayerId;
use scorch_core::savearea::{restore_screen_area, save_screen_area};
use scorch_core::state::{Game, Place};
use scorch_core::teams::TeamId;
use std::error::Error;
use std::path::Path;

type Res<T> = Result<T, Box<dyn Error>>;

#[derive(Clone, Debug)]
pub enum Arg {
    Int(i16),
    Text(Vec<u8>),
    /// a kind of shield
    Shield(i16),
    Player(PlayerId),
    Team(TeamId),
    Long(i32),
    Double(f64),
    Dialog(DialogId),
    /// a callback, by its name in C or in the scene
    Function(String),
    Ints(Vec<i16>),
    Texts(Vec<&'static [u8]>),
}

/// What a function has returned.
pub enum Answer {
    /// Not a function of this file.
    Unknown,
    /// No result in Rust, so AX of the original is not compared.
    Nothing,
    Value(i16),
}

pub trait IntoAnswer {
    fn answer(self) -> Answer;
}
impl IntoAnswer for () {
    fn answer(self) -> Answer {
        Answer::Nothing
    }
}
impl IntoAnswer for i16 {
    fn answer(self) -> Answer {
        Answer::Value(self)
    }
}
impl IntoAnswer for bool {
    fn answer(self) -> Answer {
        Answer::Value(self.into())
    }
}
impl IntoAnswer for Answer {
    fn answer(self) -> Answer {
        self
    }
}

/// Defines `call` of an area. Each line: name in C, arguments with their type, and the call in Rust.
///
/// ```text
/// calls! { g;
///     "draw_groove" (x: Int, y1: Int, y2: Int) => draw_groove(g, x, y1, y2);
/// }
/// ```
macro_rules! calls {
    ($g:ident; $($name:literal ($($a:ident: $t:ident),*) => $e:expr;)+) => {
        pub fn call($g: &mut scorch_core::state::Game, name: &str, args: &[$crate::scenes::Arg]) -> $crate::scenes::Answer {
            #[allow(unused_imports)]
            use $crate::scenes::{Answer, Arg, IntoAnswer};
            match (name, args) {
                $(($name, [$(Arg::$t($a)),*]) => {
                    $(let $a = $a.clone();)*
                    $e.answer()
                })+
                _ => Answer::Unknown,
            }
        }
    };
}
pub(crate) use calls;

type Call = fn(&mut Game, &str, &[Arg]) -> Answer;
/// One for each area.
const AREAS: [Call; 7] =
    [base::call, computers::call, economy::call, land::call, menus::call, turns::call, weapons::call];

pub fn bytes(hex: &str) -> Res<Vec<u8>> {
    let mut out = Vec::new();
    for i in (0..hex.len()).step_by(2) {
        out.push(u8::from_str_radix(&hex[i..i + 2], 16)?);
    }
    Ok(out)
}

fn arg(word: &str) -> Res<Arg> {
    Ok(match word.split_at(1) {
        ("$", hex) => Arg::Text(bytes(hex)?),
        ("p", number) => Arg::Player(PlayerId::new(number.parse()?)),
        ("s", number) => Arg::Shield(number.parse()?),
        ("m", number) => Arg::Team(TeamId::new(number.parse()?)),
        ("l", number) => Arg::Long(number.parse()?),
        ("d", hex) => Arg::Double(f64::from_bits(u64::from_str_radix(hex, 16)?)),
        ("w", number) => Arg::Dialog(DialogId::new(number.parse()?)),
        ("f", name) => Arg::Function(name.into()),
        ("i", list) => Arg::Ints(list.split(',').map(str::parse).collect::<Result<_, _>>()?),
        ("t", list) => Arg::Texts(list.split(',').map(|t| bytes(t).map(|t| &*t.leak())).collect::<Res<_>>()?),
        _ => Arg::Int(word.parse()?),
    })
}

fn hash(g: &Game) -> u32 {
    let step = |h: u32, b: &u8| h.wrapping_mul(16_777_619).wrapping_add(u32::from(*b));
    let palette = (0..=255).flat_map(|i| g.machine.vga.color(i));
    let h = palette.fold(g.machine.vga.memory().iter().fold(0x811c_9dc5, step), |h, b| step(h, &b));
    let index = u32::try_from(g.random.index).unwrap_or_default();
    low16(index).to_le_bytes().iter().fold(h, step)
}

/// Returns the first difference of a scene.
fn play(g: &mut Game, (waiting, tones): &(Waiting, Tones), folder: &Path, text: &str) -> Res<Option<String>> {
    let mut saved = None;
    let mut extended = false;
    for (number, line) in text.lines().enumerate() {
        let short: String = line.chars().take(200).collect();
        let differs = |what: &str| Ok(Some(format!("line {}: {short}\n    {what}", number + 1)));
        let (left, right) = line.split_once(" = ").unwrap_or((line, ""));
        let words: Vec<&str> = left.split(' ').collect();
        match words.as_slice() {
            ["load", file] => Snapshot::new(std::fs::read(folder.join(file))?).load(g),
            ["compare", file] => {
                let list = Snapshot::new(std::fs::read(folder.join(file))?).compare(g);
                if !list.is_empty() {
                    return differs(&list.join("\n    "));
                }
            }
            ["key", ns, code] => match code.parse()? {
                0xe0 => extended = true,
                code => {
                    let scan = code & 0x7f;
                    waiting
                        .borrow_mut()
                        .push_back((ns.parse()?, InputEvent::Key { scan, extended, pressed: code < 0x80 }));
                    extended = false;
                }
            },
            ["input", ns, buttons, dx, dy] => {
                let events = [
                    InputEvent::PointerMoved { dx: dx.parse()?, dy: dy.parse()? },
                    InputEvent::PointerButtons(buttons.parse()?),
                ];
                let ns = ns.parse()?;
                waiting.borrow_mut().extend(events.map(|e| (ns, e)));
            }
            ["tones", theirs @ ..] => {
                let ours: Vec<String> = tones.borrow().iter().map(|(t, d)| format!("{t},{d}")).collect();
                if ours != theirs {
                    return differs(&ours.join(" "));
                }
            }
            ["save", x1, y1, x2, y2] => {
                saved = Some(save_screen_area(g, x1.parse()?, y1.parse()?, x2.parse()?, y2.parse()?));
            }
            ["restore"] => {
                if let Some(area) = saved.take() {
                    restore_screen_area(g, area);
                }
            }
            ["mouse", x, y] => g.machine.pointer.moved = (x.parse()?, y.parse()?),
            // the memory at each shot of the call that follows
            ["shots", files @ ..] => {
                let mut files: std::collections::VecDeque<_> = files.iter().map(|f| folder.join(f)).collect();
                g.visitor = Some(Box::new(move |g, place| {
                    if place == Place::Shot {
                        let difference = shot_difference(g, files.pop_front());
                        if let Some(what) = difference {
                            println!("    shot, {} left: {what}", files.len());
                            std::process::exit(1);
                        }
                    }
                    false
                }));
            }
            ["call", name, args @ ..] => {
                let args = args.iter().map(|w| arg(w)).collect::<Res<Vec<_>>>()?;
                let [ax, time, picture] = right.split(' ').collect::<Vec<_>>()[..] else {
                    return Err(format!("3 results expected: {line}").into());
                };
                let start = g.machine.clock.nanoseconds();
                let answer = AREAS.iter().map(|call| call(g, name, &args)).find(|a| !matches!(a, Answer::Unknown));
                let spent = g.machine.clock.nanoseconds() - start;
                match answer {
                    None => return Err(format!("unknown function, or other arguments: {short}").into()),
                    Some(Answer::Value(r)) if r.to_string() != ax => return differs(&format!("result {r}")),
                    Some(_) => {}
                }
                if u32::from_str_radix(picture, 16)? != hash(g) {
                    return differs("another picture, or another number of random numbers");
                }
                if spent.to_string() != time {
                    return differs(&format!("time {spent}"));
                }
            }
            [] => {}
            [name, ..] => {
                let what = match *name {
                    "nearest" | "nth" => turns::check(g, &words, right)?,
                    name if computers::CHECKS.contains(&name) => computers::check(g, &words, right)?,
                    name if menus::CHECKS.contains(&name) => menus::check(g, &words, right)?,
                    name if economy::CHECKS.contains(&name) => economy::check(g, &words, right)?,
                    _ => match land::check(g, &words, right)? {
                        Some(what) => what,
                        None => base::check(g, &words, right)?,
                    },
                };
                if let Some(what) = what {
                    return differs(&what);
                }
            }
        }
    }
    Ok(None)
}

/// What is different from the original at a shot, whose memory is in this file. `None`: the original does not shoot again.
fn shot_difference(g: &Game, file: Option<std::path::PathBuf>) -> Option<String> {
    let Some(file) = file else { return Some("one more than in the original".into()) };
    let list = match std::fs::read(file) {
        Ok(bytes) => Snapshot::new(bytes).compare(g),
        Err(e) => vec![e.to_string()],
    };
    (!list.is_empty()).then(|| list.join("\n    "))
}

/// All scenes of a folder, or only those with the given names.
pub fn check(folder: &str, game_folder: &str, names: &[&str]) -> Res<bool> {
    let folder = Path::new(folder);
    let mut files: Vec<_> = std::fs::read_dir(folder)?.collect::<Result<_, _>>()?;
    files.sort_by_key(std::fs::DirEntry::file_name);
    let (mut good, mut count) = (true, 0);
    for f in files {
        let file = f.file_name().to_string_lossy().into_owned();
        let Some(scene) = file.strip_suffix(".txt").filter(|s| names.is_empty() || names.contains(s)) else { continue };
        let text = std::fs::read_to_string(f.path())?;
        let (exe, files) = game(game_folder)?;
        let host = Script::default();
        let lists = (host.waiting(), host.tones());
        let difference = play(&mut Game::new(exe, files, Box::new(host)), &lists, folder, &text)?;
        println!("scene {scene:16} {:5} lines, {}", text.lines().count(), difference.as_deref().unwrap_or("equal"));
        good &= difference.is_none();
        count += 1;
    }
    Ok(good && count > 0)
}
