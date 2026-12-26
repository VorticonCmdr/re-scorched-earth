//! Functions of `tools/scenes/base.py`.

use super::{Res, bytes, calls};
use scorch_core::digits::long_to_string_commas;
use scorch_core::dissolve::{dissolve_all, dissolve_some};
use scorch_core::draw3d::{draw_groove, draw_raised_box, draw_sunken_frame};
use scorch_core::exitquote::print_exit_quote;
use scorch_core::font::{draw_big_text, draw_text, draw_title_text, font_has_char, set_hotkey_color, text_width};
use scorch_core::initgfx::{draw_line, set_draw_color};
use scorch_core::keytables::{key_to_scancode, scancode_to_char};
use scorch_core::palette::{palette_buffer_set, palette_read, palette_rotate, palette_write};
use scorch_core::platform::num::{low16, signed, unsigned};
use scorch_core::pointer;
use scorch_core::scatter::{scatter_begin, scatter_next};
use scorch_core::speaker::{beep, speaker_off, speaker_tone_on};
use scorch_core::state::Game;
use scorch_core::uidisc::{set_pixel_aspect, ui_draw_disc, ui_draw_ring};
use scorch_core::vgacolor::set_vga_color;

calls! { g;
    "x360_fill_box" (x1: Int, y1: Int, x2: Int, y2: Int, c: Int) => g.fill_rect(x1, y1, x2, y2, c);
    "set_draw_color" (c: Int) => set_draw_color(g, c);
    "set_hotkey_color" (c: Int) => set_hotkey_color(g, c);
    "palette_read" (start: Int, count: Int) => palette_read(g, start, count);
    "palette_rotate" (start: Int, count: Int) => palette_rotate(g, start, count);
    "palette_write" (start: Int, count: Int) => palette_write(g, start, count);
    "palette_buffer_set" (i: Int, red: Int, green: Int, blue: Int) => palette_buffer_set(g, i, red, green, blue);
    "beep" (hz: Int, ms: Int) => beep(g, unsigned(hz), unsigned(ms));
    "speaker_tone_on" (hz: Int) => speaker_tone_on(g, unsigned(hz));
    "speaker_off" () => speaker_off(g);
    "draw_line" (x1: Int, y1: Int, x2: Int, y2: Int) => draw_line(g, x1, y1, x2, y2);
    "draw_raised_box" (x: Int, y: Int, w: Int, h: Int, c: Int) => draw_raised_box(g, x, y, w, h, c);
    "draw_sunken_frame" (x1: Int, y1: Int, x2: Int, y2: Int) => draw_sunken_frame(g, x1, y1, x2, y2);
    "draw_groove" (x: Int, y1: Int, y2: Int) => draw_groove(g, x, y1, y2);
    "ui_draw_disc" (x: Int, y: Int, r: Int, c: Int) => ui_draw_disc(g, x, y, r, c);
    "ui_draw_ring" (x: Int, y: Int, r: Int, c: Int) => ui_draw_ring(g, x, y, r, c);
    "draw_text" (x: Int, y: Int, _format: Text, text: Text) => draw_text(g, x, y, &text);
    "draw_big_text" (x: Int, y: Int, text: Text) => draw_big_text(g, x, y, &text);
    "draw_title_text" (x: Int, y: Int, text: Text) => draw_title_text(g, x, y, &text);
    "text_width" (text: Text) => text_width(g, &text);
    "font_has_char" (c: Int) => font_has_char(g, c);
    "set_vga_color" (i: Int, red: Int, green: Int, blue: Int) => set_vga_color(g, i, red, green, blue);
    "set_pixel_aspect" (a: Double) => set_pixel_aspect(g, a);
    "key_to_scancode" (c: Int) => key_to_scancode(g, c);
    "scancode_to_char" (c: Int, shift: Int) => scancode_to_char(g, c, shift);
    "scatter_begin" (w: Int, h: Int, xmax: Int, ymax: Int) => signed(low16(scatter_begin(g, w, h, xmax, ymax)));
    "pointer_set_colors" (a: Int, b: Int, c: Int, d: Int, e: Int, f: Int) => pointer::pointer_set_colors(g, a, b, c, d, e, f);
    "pointer_set_shape" (shape: Int) => pointer::pointer_set_shape(g, shape);
    "pointer_set_pos" (x: Int, y: Int) => pointer::pointer_set_pos(g, x, y);
    "pointer_is_visible" () => pointer::pointer_is_visible(g);
    "pointer_show" () => pointer::pointer_show(g);
    "pointer_hide" () => pointer::pointer_hide(g);
    "pointer_update" () => pointer::pointer_update(g);
    "pointer_track" () => pointer::pointer_track(g);
    "pointer_reset_show" () => pointer::pointer_reset_show(g);
}

/// Checks that are not a call with a simple result. Returns what is different.
pub fn check(g: &mut Game, words: &[&str], right: &str) -> Res<Option<String>> {
    match words {
        ["text", "long_to_string_commas", v] => {
            let ours = long_to_string_commas(v.parse()?);
            if ours != bytes(right.trim_start_matches('$'))? {
                return Ok(Some(String::from_utf8_lossy(&ours).into_owned()));
            }
        }
        ["points", points @ ..] => {
            for p in points {
                let ours = scatter_next(g).map_or("end".into(), |(x, y)| format!("{x},{y}"));
                if ours != *p {
                    return Ok(Some(format!("{ours} instead of {p}")));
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
                return Ok(Some("other places".into()));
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
                return Ok(Some("another text".into()));
            }
        }
        _ => return Err(format!("unknown line: {}", words.join(" ")).into()),
    }
    Ok(None)
}
