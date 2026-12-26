//! Plays the whole program without a browser: input and pictures at given times.
//!
//! A script is a list of steps with `;` between them. Each begins with the time in milliseconds, `+` for "after the last step":
//! `500 key 1c` presses and releases a key (hexadecimal scan code, `e0` before it for the grey keys), `down`/`up` only one of these,
//! `at 100 200` puts the pointer there, `buttons 1`, `shot name` writes the picture to `name.ppm`, and `end` ends the program.
use crate::pictures::game;
use scorch_core::game::game_main;
use scorch_core::platform::host::{Frame, Host, InputEvent, TextCells};
use scorch_core::state::Game;
use std::collections::VecDeque;
use std::error::Error;
use std::path::{Path, PathBuf};

type Res<T> = Result<T, Box<dyn Error>>;

enum Step {
    Input(InputEvent),
    Shot(String),
    End,
}

/// How long `key` holds a key, in milliseconds.
const PRESS: u64 = 40;

fn steps(script: &str) -> Res<VecDeque<(u64, Step)>> {
    let mut out = VecDeque::new();
    let mut now = 0;
    for step in script.split(';').map(str::trim).filter(|s| !s.is_empty()) {
        let words: Vec<&str> = step.split_whitespace().collect();
        let (time, what) = words.split_first().ok_or("empty step")?;
        now = match time.strip_prefix('+') {
            Some(more) => now + more.parse::<u64>()?,
            None => time.parse()?,
        };
        let mut add = |ms: u64, s: Step| out.push_back((ms * 1_000_000, s));
        let key = |code: &[&str], pressed| -> Res<Step> {
            let scan = u8::from_str_radix(code.last().ok_or("a key needs a code")?, 16)?;
            Ok(Step::Input(InputEvent::Key { scan, extended: code.len() > 1, pressed }))
        };
        match what {
            ["key", code @ ..] => {
                add(now, key(code, true)?);
                now += PRESS;
                add(now, key(code, false)?);
            }
            ["down", code @ ..] => add(now, key(code, true)?),
            ["up", code @ ..] => add(now, key(code, false)?),
            ["at", x, y] => add(now, Step::Input(InputEvent::PointerAt { x: x.parse()?, y: y.parse()? })),
            ["buttons", b] => add(now, Step::Input(InputEvent::PointerButtons(b.parse()?))),
            ["shot", name] => add(now, Step::Shot((*name).into())),
            ["end"] => add(now, Step::End),
            _ => return Err(format!("unknown step: {step}").into()),
        }
    }
    Ok(out)
}

struct Player {
    steps: VecDeque<(u64, Step)>,
    folder: PathBuf,
    picture: Vec<u8>,
}

impl Host for Player {
    fn sync(&mut self, now: u64) {
        while let Some((_, step)) = self.steps.pop_front_if(|(t, s)| *t <= now && !matches!(s, Step::Input(_))) {
            match step {
                Step::Shot(name) => write(&self.folder.join(name + ".ppm"), &self.picture),
                Step::End => std::process::exit(0),
                Step::Input(_) => {}
            }
        }
    }

    fn present(&mut self, f: &Frame) {
        self.picture = format!("P6 {} {} 63\n", f.width, f.height).into_bytes();
        let palette = f.palette.as_chunks::<3>().0;
        self.picture.extend(f.pixels.iter().filter_map(|p| palette.get(usize::from(*p))).flatten());
    }

    fn present_text(&mut self, cells: &TextCells) {
        self.picture = cells.chunks(80).flat_map(|line| line.iter().map(|c| c.0).chain(*b"\n")).collect();
    }

    fn poll_input(&mut self, now: u64) -> Option<InputEvent> {
        match self.steps.pop_front_if(|(t, s)| *t <= now && matches!(s, Step::Input(_)))? {
            (_, Step::Input(event)) => Some(event),
            (_, Step::Shot(_) | Step::End) => None,
        }
    }

    fn speaker(&mut self, _: u64, _: u32) {}

    fn store(&mut self, name: &str, data: Option<&[u8]>) {
        let path = self.folder.join(name);
        match data {
            Some(data) => write(&path, data),
            None => drop(std::fs::remove_file(path)),
        }
    }

    fn start_time(&mut self) -> u32 {
        802_267_200
    }

    fn exit(&mut self, code: i16) -> ! {
        write(&self.folder.join("exit.ppm"), &self.picture);
        println!("exit {code}");
        std::process::exit(code.into())
    }
}

fn write(path: &Path, data: &[u8]) {
    if let Err(e) = std::fs::write(path, data) {
        eprintln!("{}: {e}", path.display());
    }
}

/// `folder` gets the pictures and the files that the game writes. Such files from an earlier run are used again.
pub fn play(game_folder: &str, folder: &str, seed: &str, script: &str, args: &[&str]) -> Res<bool> {
    let (exe, mut files) = game(game_folder)?;
    std::fs::create_dir_all(folder)?;
    for f in std::fs::read_dir(folder)? {
        let path = f?.path();
        if path.extension().is_none_or(|e| e != "ppm") {
            files.insert(&path.file_name().unwrap_or_default().to_string_lossy(), std::fs::read(&path)?);
        }
    }
    let host = Player { steps: steps(script)?, folder: folder.into(), picture: Vec::new() };
    let mut g = Game::new(exe, files, Box::new(host));
    g.machine.seed = Some(seed.parse()?);
    game_main(&mut g, &args.iter().map(|a| a.as_bytes().to_vec()).collect::<Vec<_>>())
}
