//! `scorch-cli vectors <folder>`: compares scorch-core with results of the original program, which
//! `tools/oracle_vectors.py` has written.
//! `scorch-cli pictures <folder> <game>`: the same for font and icons; checks all mountains.
//! `scorch-cli scenes <folder> <game> [scene ...]`: makes the calls of `tools/oracle_scenes.py`.
//! `scorch-cli play <game> <folder> <seed> <script> [argument ...]`: the program with input and pictures at given times, see `play.rs`.
//! `scorch-cli round <game> <seed> <types> [mode [folder [argument ...]]]`: a round between computer players, compared with the files of
//! `tools/oracle_replay.py` in the folder.
//! `scorch-cli speed`: how fast the 80-bit numbers are.
#![forbid(unsafe_code)]

mod host;
mod pictures;
mod play;
mod round;
mod scenes;
mod snapshot;
mod speed;
mod vectors;

use std::process::ExitCode;

fn main() -> ExitCode {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let words: Vec<&str> = args.iter().map(String::as_str).collect();
    let result = match words.as_slice() {
        ["vectors", folder] => vectors::check(folder),
        ["pictures", folder, game] => pictures::check(folder, game),
        ["scenes", folder, game, names @ ..] => scenes::check(folder, game, names),
        ["play", game, folder, seed, script, args @ ..] => play::play(game, folder, seed, script, args),
        ["round", game, seed, types] => round::play(game, seed, types, "0", None, &[]),
        ["round", game, seed, types, mode] => round::play(game, seed, types, mode, None, &[]),
        ["round", game, seed, types, mode, folder, args @ ..] => {
            round::play(game, seed, types, mode, Some(folder), args)
        },
        ["speed"] => {
            speed::print();
            Ok(true)
        }
        _ => {
            Err("usage: scorch-cli vectors <folder> | pictures <folder> <game> | scenes <folder> <game> [scene ...] | play <game> <folder> <seed> <script> [argument ...] | round <game> <seed> <types> [mode [folder [argument ...]]] | speed"
                .into())
        }
    };
    match result {
        Ok(true) => ExitCode::SUCCESS,
        Ok(false) => ExitCode::FAILURE,
        Err(e) => {
            eprintln!("{e}");
            ExitCode::FAILURE
        }
    }
}
