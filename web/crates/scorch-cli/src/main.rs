//! `scorch-cli vectors <folder>`: compares scorch-core with results of the original program, which
//! `tools/oracle_vectors.py` has written.
//! `scorch-cli pictures <folder> <game>`: the same for font and icons; checks all mountains.
//! `scorch-cli scenes <folder> <game> [scene ...]`: makes the calls of `tools/oracle_scenes.py`.
//! `scorch-cli gallery <game> <file>`: the picture of the test page as width, height and RGB from 0 to 63.
//! `scorch-cli speed`: how fast the 80-bit numbers are.
#![forbid(unsafe_code)]

mod host;
mod pictures;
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
        ["gallery", game, out] => pictures::gallery(game, out).map(|()| true),
        ["speed"] => {
            speed::print();
            Ok(true)
        }
        _ => {
            Err("usage: scorch-cli vectors <folder> | pictures <folder> <game> | scenes <folder> <game> [scene ...] | gallery <game> <file> | speed"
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
