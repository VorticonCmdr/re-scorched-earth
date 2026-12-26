use crate::host::Script;
use scorch_core::drawicon::{Icon, Paint, SHADES, draw_icon};
use scorch_core::exe::Exe;
use scorch_core::fgdriver::fg_makepcx;
use scorch_core::font::Glyph;
use scorch_core::platform::files::Files;
use scorch_core::platform::vga::{Mode, Vga};
use scorch_core::play::PICTURE;
use scorch_core::ranges::{Mountain, valid_files};
use scorch_core::state::Game;
use std::error::Error;
use std::path::Path;

type Res<T> = Result<T, Box<dyn Error>>;

pub fn game(folder: &str) -> Res<(Exe, Files)> {
    let mut files = Files::default();
    for f in std::fs::read_dir(folder)? {
        let f = f?;
        files.insert(&f.file_name().to_string_lossy(), std::fs::read(f.path())?);
    }
    Ok((Exe::load(files.get("SCORCH.EXE").ok_or("no SCORCH.EXE")?)?, files))
}

/// Each line: function, number, colour, and the 24x24 pixels from (4, 4) that the original has drawn.
pub fn check(folder: &str, game_folder: &str) -> Res<bool> {
    let (exe, files) = game(game_folder)?;
    let (mut count, mut wrong) = (0, 0);
    for line in std::fs::read_to_string(Path::new(folder).join("pictures.txt"))?.lines() {
        let [name, number, color, theirs] = line.split(' ').collect::<Vec<_>>()[..] else {
            return Err("pictures.txt: 4 words expected".into());
        };
        let (number, color): (u8, u8) = (number.parse()?, color.parse()?);
        let mut vga = Vga::default();
        for (x, y) in (0..32).flat_map(|y| (0..32).map(move |x| (x, y))) {
            vga.put_pixel(x, y, 1);
        }
        let mut icon = |icon, paint| draw_icon(&exe, icon, 8, 8, paint, |x, y, c| vga.put_pixel(x, y, c));
        match name {
            "glyph" => Glyph::new(&exe, number).draw(&mut vga, 8, 8, color),
            "item" => icon(Icon::Item(number.into()), Paint::Flat(color)),
            "shaded" => icon(Icon::Item(number.into()), Paint::Shades(SHADES)),
            "erase" => icon(Icon::Item(number.into()), Paint::Erase { background: color }),
            "small" => icon(Icon::Small(number.into()), Paint::Flat(color)),
            _ => return Err(format!("unknown function {name}").into()),
        }
        let ours: String = (4..28)
            .flat_map(|y| (4..28).map(move |x| (x, y)))
            .map(|(x, y)| format!("{:02x}", vga.get_pixel(x, y)))
            .collect();
        count += 1;
        if ours != theirs {
            wrong += 1;
            println!("  {name} {number} differs");
        }
    }
    println!("pictures     {count:6} compared, {wrong:5} differ");
    let names = valid_files(&exe, &files);
    let good = names.iter().filter(|n| files.get(n).and_then(Mountain::decode).is_some_and(|m| m.rest == 0)).count();
    println!("mountains    {:6} found,    {good:5} decoded to the last byte", names.len());
    let mut same = true;
    for (name, number, height) in
        [("320x200", 0x13, 200), ("320x240", 0x16, 240), ("320x400", 0x15, 400), ("320x480", 0x17, 480)]
    {
        let data = std::fs::read(Path::new(folder).join(format!("pcx_{name}.bin")))?;
        let equal = picture_file(game_folder, number, (320, height), &data)?;
        println!("scorch.pcx   {name} {}", if equal { "equal" } else { "differs" });
        same &= equal;
    }
    Ok(wrong == 0 && count > 0 && good == 10 && same)
}

/// Whether F10 writes the same file as the original. `data` has the pixels, the colours and that file.
fn picture_file(game_folder: &str, mode: i16, (width, height): (u16, u16), data: &[u8]) -> Res<bool> {
    let (exe, files) = game(game_folder)?;
    let mut g = Game::new(exe, files, Box::new(Script::default()));
    let vga = &mut g.machine.vga;
    vga.set_mode(Mode::fastgraph(mode).ok_or("no such mode")?);
    let (pixels, rest) =
        data.split_at_checked(usize::from(width) * usize::from(height)).ok_or("the file is too short")?;
    let (colors, theirs) = rest.split_at_checked(768).ok_or("the file is too short")?;
    for (row, y) in pixels.chunks(width.into()).zip(0..) {
        for (color, x) in row.iter().zip(0..) {
            vga.put_pixel(x, y, *color);
        }
    }
    for (color, i) in colors.as_chunks().0.iter().zip(0..=255) {
        vga.set_color(i, *color);
    }
    fg_makepcx(&mut g, &PICTURE);
    Ok(g.machine.files.get("SCORCH.PCX") == Some(theirs))
}
