//! A round between computer players, from the start of the program, with the same steps as `play_round` in
//! `tools/oracle.py`. `tools/oracle_replay.py` writes the memory of the original for it.

use crate::host::Script;
use crate::pictures::game;
use crate::snapshot::Snapshot;
use scorch_core::choices::PlayMode;
use scorch_core::game::game_main;
use scorch_core::platform::host::InputEvent;
use scorch_core::platform::num::int;
use scorch_core::player::player_set_name;
use scorch_core::state::{Game, Place};
use std::error::Error;
use std::path::PathBuf;

type Res<T> = Result<T, Box<dyn Error>>;

/// Compares with a file of the original; ends the program at the first difference.
fn compare(g: &Game, folder: Option<&PathBuf>, name: &str) {
    let Some(folder) = folder else { return };
    let list = match std::fs::read(folder.join(name)) {
        Ok(bytes) => Snapshot::new(bytes).compare(g),
        Err(e) => vec![format!("the original has no {name}: {e}")],
    };
    if !list.is_empty() {
        println!("port: first difference at {name}\n    {}", list.join("\n    "));
        std::process::exit(1);
    }
}

/// Does not return if everything is right: the end of the round ends the program.
pub fn play(game_folder: &str, seed: &str, types: &str, mode: &str, folder: Option<&str>, args: &[&str]) -> Res<bool> {
    let types: Vec<i16> = types.bytes().map(|c| i16::from(c) - 0x30).collect();
    if !(2..=10).contains(&types.len()) || types.iter().any(|t| !(1..=7).contains(t)) {
        return Err("types: 2 to 10 digits from 1 to 7".into());
    }
    let mode = match mode {
        "0" => PlayMode::Sequential,
        "1" => PlayMode::Simultaneous,
        "2" => PlayMode::Synchronous,
        _ => return Err("mode: 0, 1 or 2".into()),
    };
    let folder = folder.map(PathBuf::from);
    let mut shots = 0;
    let (exe, mut files) = game(game_folder)?;
    if let Some(config) = folder.as_ref().and_then(|f| std::fs::read(f.join("SCORCH.CFG")).ok()) {
        files.insert("SCORCH.CFG", config);
    }
    let host = Script::default();
    if let Some(input) = folder.as_ref().and_then(|f| std::fs::read_to_string(f.join("input.txt")).ok()) {
        for line in input.lines() {
            let numbers = line.split(' ').map(str::parse::<i32>).collect::<Result<Vec<_>, _>>()?;
            let (time, events) = match numbers[..] {
                [time, code] => {
                    let code = u8::try_from(code)?;
                    (time, vec![InputEvent::Key { scan: code & 0x7f, extended: false, pressed: code & 0x80 == 0 }])
                }
                [time, buttons, dx, dy] => (
                    time,
                    vec![
                        InputEvent::PointerMoved { dx: dx.try_into()?, dy: dy.try_into()? },
                        InputEvent::PointerButtons(buttons.try_into()?),
                    ],
                ),
                _ => return Err(format!("input.txt: {line}").into()),
            };
            let time = u64::try_from(time)? * 1_000_000;
            host.waiting().borrow_mut().extend(events.into_iter().map(|e| (time, e)));
        }
    }
    let mut g = Game::new(exe, files, Box::new(host));
    g.machine.seed = Some(seed.parse()?);
    g.visitor = Some(Box::new(move |g, place| {
        match place {
            Place::MainMenu => {
                g.game.cfg_maxplayers = int(types.len());
                g.game.cfg_fast_computers = true;
                g.game.cfg_play_mode = mode;
            }
            Place::PlayerSetup => {
                let p = g.game.current_player;
                let i = g[p].index;
                let kind = usize::try_from(i).ok().and_then(|i| types.get(i));
                g[p].computer_type = kind.copied().unwrap_or_default();
                g[p].tank_type = i % 6;
                player_set_name(g, p, format!("Player {}", i + 1).as_bytes());
            }
            Place::Shot => {
                // a round that never ends: the original has stopped here
                if let Some(folder) = folder.as_ref().filter(|f| !f.join("over.bin").exists())
                    && shots > 0
                    && !folder.join(format!("shot_{shots}.bin")).exists()
                {
                    println!("port: {shots} shots, not the end of the round, equal");
                    std::process::exit(0);
                }
                compare(g, folder.as_ref(), &format!("shot_{shots}.bin"));
                shots += 1;
            }
            Place::RoundOver => {
                compare(g, folder.as_ref(), "over.bin");
                let result = if folder.is_some() { ", equal" } else { "" };
                println!("port: {shots} shots, {} ns{result}", g.machine.clock.nanoseconds());
                std::process::exit(0);
            }
        }
        true
    }));
    game_main(&mut g, &args.iter().map(|a| a.as_bytes().to_vec()).collect::<Vec<_>>())
}
