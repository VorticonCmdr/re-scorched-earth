//! Plays the scenes of `tools/oracle_scenes.py`: each call must have the same result, the same picture and the same time.

use crate::host::Quiet;
use crate::pictures::game;
use scorch_core::digits::long_to_string_commas;
use scorch_core::dissolve::{dissolve_all, dissolve_some};
use scorch_core::draw3d::{draw_groove, draw_raised_box, draw_sunken_frame};
use scorch_core::exitquote::print_exit_quote;
use scorch_core::font::{draw_big_text, draw_text, draw_title_text, font_has_char, set_hotkey_color, text_width};
use scorch_core::initgfx::{draw_line, set_draw_color};
use scorch_core::keytables::{key_to_scancode, scancode_to_char};
use scorch_core::platform::num::{low16, signed};
use scorch_core::platform::vga::Mode;
use scorch_core::pointer;
use scorch_core::scatter::{scatter_begin, scatter_next};
use scorch_core::state::Game;
use scorch_core::uidisc::{set_pixel_aspect, ui_draw_disc, ui_draw_ring};
use scorch_core::vgacolor::set_vga_color;
use std::error::Error;
use std::path::Path;

type Res<T> = Result<T, Box<dyn Error>>;

enum Arg {
    Int(i16),
    Text(Vec<u8>),
}

fn bytes(hex: &str) -> Res<Vec<u8>> {
    let mut out = Vec::new();
    for i in (0..hex.len()).step_by(2) {
        out.push(u8::from_str_radix(&hex[i..i + 2], 16)?);
    }
    Ok(out)
}

fn arg(word: &str) -> Res<Arg> {
    Ok(match word.strip_prefix('$') {
        Some(hex) => Arg::Text(bytes(hex)?),
        None => Arg::Int(word.parse()?),
    })
}

/// The variables that a scene sets.
fn set(g: &mut Game, name: &str, v: i16) -> Res<()> {
    let c = &mut g.gfxvars;
    match name {
        "g_color_cursor" => c.color_cursor = v,
        "g_color_text" => c.color_text = v,
        "g_color_disabled" => c.color_disabled = v,
        "g_color_white" => c.color_white = v,
        "g_color_panel" => c.color_panel = v,
        "g_color_grey45" => c.color_grey45 = v,
        "g_color_black" => c.color_black = v,
        "g_color_light_edge" => c.color_light_edge = v,
        "g_color_dark_edge" => c.color_dark_edge = v,
        "g_color_shadow_edge" => c.color_shadow_edge = v,
        "g_box_edge_rows" => c.box_edge_rows = v,
        "g_screen_right" => c.screen_right = v,
        "g_screen_bottom" => c.screen_bottom = v,
        "g_field_left" => c.field_left = v,
        "g_field_top" => c.field_top = v,
        "g_field_right" => c.field_right = v,
        "g_field_bottom" => c.field_bottom = v,
        "g_use_mouse" => c.use_mouse = v != 0,
        "g_pointer_on" => g.pointer.pointer_on = v != 0,
        "g_mark_hotkeys" => g.font.mark_hotkeys = v != 0,
        "g_hotkey_color" => g.font.hotkey_color = v,
        _ => return Err(format!("unknown variable {name}").into()),
    }
    Ok(())
}

/// Calls a function. `None`: it has no result in Rust, so AX of the original is not compared.
fn call(g: &mut Game, name: &str, args: &[Arg]) -> Res<Option<i16>> {
    use Arg::{Int as I, Text as T};
    let result = match (name, args) {
        ("x360_set_mode", []) => {
            g.machine.vga.set_mode(Mode::X360);
            None
        }
        ("x360_fill_box", &[I(x1), I(y1), I(x2), I(y2), I(c)]) => {
            g.fill_rect(x1, y1, x2, y2, c);
            None
        }
        ("set_draw_color", &[I(c)]) => {
            set_draw_color(g, c);
            None
        }
        ("set_hotkey_color", &[I(c)]) => {
            set_hotkey_color(g, c);
            None
        }
        ("draw_line", &[I(x1), I(y1), I(x2), I(y2)]) => {
            draw_line(g, x1, y1, x2, y2);
            None
        }
        ("draw_raised_box", &[I(x), I(y), I(w), I(h), I(c)]) => {
            draw_raised_box(g, x, y, w, h, c);
            None
        }
        ("draw_sunken_frame", &[I(x1), I(y1), I(x2), I(y2)]) => {
            draw_sunken_frame(g, x1, y1, x2, y2);
            None
        }
        ("draw_groove", &[I(x), I(y1), I(y2)]) => {
            draw_groove(g, x, y1, y2);
            None
        }
        ("ui_draw_disc", &[I(x), I(y), I(r), I(c)]) => {
            ui_draw_disc(g, x, y, r, c);
            None
        }
        ("ui_draw_ring", &[I(x), I(y), I(r), I(c)]) => {
            ui_draw_ring(g, x, y, r, c);
            None
        }
        ("draw_text", [I(x), I(y), T(_), T(text)]) => {
            draw_text(g, *x, *y, text);
            None
        }
        ("draw_big_text", [I(x), I(y), T(text)]) => {
            draw_big_text(g, *x, *y, text);
            None
        }
        ("draw_title_text", [I(x), I(y), T(text)]) => {
            draw_title_text(g, *x, *y, text);
            None
        }
        ("text_width", [T(text)]) => Some(text_width(g, text)),
        ("font_has_char", &[I(c)]) => Some(font_has_char(g, c).into()),
        ("set_vga_color", &[I(i), I(red), I(green), I(blue)]) => {
            set_vga_color(g, i, red, green, blue);
            None
        }
        ("key_to_scancode", &[I(c)]) => Some(key_to_scancode(g, c)),
        ("scancode_to_char", &[I(c), I(shift)]) => Some(scancode_to_char(g, c, shift)),
        ("scatter_begin", &[I(w), I(h), I(xmax), I(ymax)]) => Some(signed(low16(scatter_begin(g, w, h, xmax, ymax)))),
        ("pointer_set_colors", &[I(a), I(b), I(c), I(d), I(e), I(f)]) => {
            pointer::pointer_set_colors(g, a, b, c, d, e, f);
            None
        }
        ("pointer_set_shape", &[I(shape)]) => {
            pointer::pointer_set_shape(g, shape);
            None
        }
        ("pointer_set_pos", &[I(x), I(y)]) => {
            pointer::pointer_set_pos(g, x, y);
            None
        }
        ("pointer_is_visible", []) => Some(pointer::pointer_is_visible(g).into()),
        (_, []) => {
            match name {
                "pointer_show" => pointer::pointer_show(g),
                "pointer_hide" => pointer::pointer_hide(g),
                "pointer_update" => pointer::pointer_update(g),
                "pointer_track" => pointer::pointer_track(g),
                "pointer_reset_show" => pointer::pointer_reset_show(g),
                _ => return Err(format!("unknown function {name}").into()),
            }
            None
        }
        _ => return Err(format!("unknown function {name}, or wrong arguments").into()),
    };
    Ok(result)
}

fn hash(g: &Game) -> u32 {
    let step = |h: u32, b: &u8| h.wrapping_mul(16_777_619).wrapping_add(u32::from(*b));
    let palette = (0..=255).flat_map(|i| g.machine.vga.color(i));
    palette.fold(g.machine.vga.memory().iter().fold(0x811c_9dc5, step), |h, b| step(h, &b))
}

/// Returns the first difference of a scene.
fn play(g: &mut Game, text: &str) -> Res<Option<String>> {
    for (number, line) in text.lines().enumerate() {
        let differs = |what: &str| Ok(Some(format!("line {}: {line}\n    {what}", number + 1)));
        let (left, right) = line.split_once(" = ").unwrap_or((line, ""));
        let words: Vec<&str> = left.split(' ').collect();
        match words.as_slice() {
            ["clock", ns] => g.machine.clock.wait_until(ns.parse()?),
            ["palette", hex] => {
                for (i, rgb) in (0..=255).zip(bytes(hex)?.as_chunks::<3>().0) {
                    g.machine.vga.set_color(i, *rgb);
                }
            }
            ["set", name, v] => set(g, name, v.parse()?)?,
            ["double", "cfg_mouse_rate", v] => g.gfxvars.cfg_mouse_rate = f64::from_bits(u64::from_str_radix(v, 16)?),
            ["double", "g_mouse_scale_x", v] => g.gfxvars.mouse_scale_x = f64::from_bits(u64::from_str_radix(v, 16)?),
            ["double", "pixel_aspect", v] => set_pixel_aspect(g, f64::from_bits(u64::from_str_radix(v, 16)?)),
            ["mouse", x, y] => g.machine.pointer.moved = (x.parse()?, y.parse()?),
            ["text", "long_to_string_commas", v] => {
                let ours = long_to_string_commas(v.parse()?);
                if ours != bytes(right.trim_start_matches('$'))? {
                    return differs(&String::from_utf8_lossy(&ours));
                }
            }
            ["points", points @ ..] => {
                for p in points {
                    let ours = scatter_next(g).map_or("end".into(), |(x, y)| format!("{x},{y}"));
                    if ours != *p {
                        return differs(&format!("{ours} instead of {p}"));
                    }
                }
            }
            [name @ ("dissolve_all" | "dissolve_some"), size @ ..] => {
                let size = size.iter().map(|w| w.parse()).collect::<Result<Vec<i16>, _>>()?;
                let mut places = Vec::new();
                let mut plot = |_: &mut Game, x: i16, y: i16| places.push(format!("{x},{y}"));
                match (*name, size.as_slice()) {
                    ("dissolve_all", &[w, h]) => dissolve_all(g, w, h, &mut plot),
                    (_, &[w, h, count]) => dissolve_some(g, w, h, count, &mut plot),
                    _ => return Err("wrong arguments".into()),
                }
                if places.join(" ") != right {
                    return differs("other places");
                }
            }
            ["exit_quote", seed] => {
                g.random.random_init(&mut g.machine.rand, seed.parse()?);
                g.machine.set_text_mode();
                print_exit_quote(g);
                let ours = g.machine.text.clone();
                g.machine.set_text_mode();
                g.machine.print(&bytes(right.trim_start_matches('$'))?);
                if ours != g.machine.text {
                    return differs("another text");
                }
            }
            ["call", name, args @ ..] => {
                let args = args.iter().map(|w| arg(w)).collect::<Res<Vec<_>>>()?;
                let [ax, time, picture] = right.split(' ').collect::<Vec<_>>()[..] else {
                    return Err(format!("3 results expected: {line}").into());
                };
                let start = g.machine.clock.nanoseconds();
                let result = call(g, name, &args)?;
                let spent = g.machine.clock.nanoseconds() - start;
                if let Some(r) = result.filter(|r| r.to_string() != ax) {
                    return differs(&format!("result {r}"));
                }
                if spent.to_string() != time {
                    return differs(&format!("time {spent}"));
                }
                if u32::from_str_radix(picture, 16)? != hash(g) {
                    return differs("another picture");
                }
            }
            _ => return Err(format!("unknown line: {line}").into()),
        }
    }
    Ok(None)
}

pub fn check(folder: &str, game_folder: &str) -> Res<bool> {
    let mut files: Vec<_> = std::fs::read_dir(Path::new(folder))?.collect::<Result<_, _>>()?;
    files.sort_by_key(std::fs::DirEntry::file_name);
    let mut good = true;
    for f in files {
        let name = f.file_name().to_string_lossy().into_owned();
        if let Some(scene) = name.strip_prefix("scenes_").and_then(|n| n.strip_suffix(".txt")) {
            let text = std::fs::read_to_string(f.path())?;
            let (exe, files) = game(game_folder)?;
            let difference = play(&mut Game::new(exe, files, Box::new(Quiet)), &text)?;
            println!("scene {scene:12} {:5} lines, {}", text.lines().count(), difference.as_deref().unwrap_or("equal"));
            good &= difference.is_none();
        }
    }
    Ok(good)
}
