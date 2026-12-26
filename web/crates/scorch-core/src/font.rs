//! The built-in font (`font.c`, segment 5589). The letters themselves are in `SCORCH.EXE`.

use crate::dbgprintf::debug_printf;
use crate::draw3d::draw_raised_box;
use crate::exe::addresses::font;
use crate::exe::{At, Exe, Text};
use crate::initgfx::set_draw_color;
use crate::platform::clock::Work;
use crate::platform::num::index;
use crate::platform::vga::Vga;
use crate::state::Game;

/// Lines of a character.
pub const HEIGHT: i16 = 12;

/// `init_font` (5589:0004) fills a table with 256 pointers; this is that table.
fn letter(c: u8) -> &'static At<Text> {
    match c {
        b' ' => &font::GLYPH_20,
        b'!' => &font::GLYPH_21,
        b'"' => &font::GLYPH_22,
        b'#' => &font::GLYPH_23,
        b'$' => &font::GLYPH_24,
        b'%' => &font::GLYPH_25,
        b'&' => &font::GLYPH_26,
        b'\'' => &font::GLYPH_27,
        b'(' => &font::GLYPH_28,
        b')' => &font::GLYPH_29,
        b'*' => &font::GLYPH_2A,
        b'+' => &font::GLYPH_2B,
        b',' => &font::GLYPH_2C,
        b'-' => &font::GLYPH_2D,
        b'.' => &font::GLYPH_2E,
        b'/' => &font::GLYPH_2F,
        b'0' => &font::GLYPH_0,
        b'1' => &font::GLYPH_1,
        b'2' => &font::GLYPH_2,
        b'3' => &font::GLYPH_3,
        b'4' => &font::GLYPH_4,
        b'5' => &font::GLYPH_5,
        b'6' => &font::GLYPH_6,
        b'7' => &font::GLYPH_7,
        b'8' => &font::GLYPH_8,
        b'9' => &font::GLYPH_9,
        b':' => &font::GLYPH_3A,
        b';' => &font::GLYPH_3B,
        b'<' => &font::GLYPH_3C,
        b'=' => &font::GLYPH_3D,
        b'>' => &font::GLYPH_3E,
        b'?' => &font::GLYPH_3F,
        b'@' => &font::GLYPH_40,
        b'A' => &font::GLYPH_A,
        b'B' => &font::GLYPH_B,
        b'C' => &font::GLYPH_C,
        b'D' => &font::GLYPH_D,
        b'E' => &font::GLYPH_E,
        b'F' => &font::GLYPH_F,
        b'G' => &font::GLYPH_G,
        b'H' => &font::GLYPH_H,
        b'I' => &font::GLYPH_I,
        b'J' => &font::GLYPH_J,
        b'K' => &font::GLYPH_K,
        b'L' => &font::GLYPH_L,
        b'M' => &font::GLYPH_M,
        b'N' => &font::GLYPH_N,
        b'O' => &font::GLYPH_O,
        b'P' => &font::GLYPH_P,
        b'Q' => &font::GLYPH_Q,
        b'R' => &font::GLYPH_R,
        b'S' => &font::GLYPH_S,
        b'T' => &font::GLYPH_T,
        b'U' => &font::GLYPH_U,
        b'V' => &font::GLYPH_V,
        b'W' => &font::GLYPH_W,
        b'X' => &font::GLYPH_X,
        b'Y' => &font::GLYPH_Y,
        b'Z' => &font::GLYPH_Z,
        b'[' => &font::GLYPH_5B,
        b'\\' => &font::GLYPH_5C,
        b']' => &font::GLYPH_5D,
        b'^' => &font::GLYPH_5E,
        b'_' => &font::GLYPH_5F,
        b'`' => &font::GLYPH_60,
        b'a' => &font::GLYPH_A_SMALL,
        b'b' => &font::GLYPH_B_SMALL,
        b'c' => &font::GLYPH_C_SMALL,
        b'd' => &font::GLYPH_D_SMALL,
        b'e' => &font::GLYPH_E_SMALL,
        b'f' => &font::GLYPH_F_SMALL,
        b'g' => &font::GLYPH_G_SMALL,
        b'h' => &font::GLYPH_H_SMALL,
        b'i' => &font::GLYPH_I_SMALL,
        b'j' => &font::GLYPH_J_SMALL,
        b'k' => &font::GLYPH_K_SMALL,
        b'l' => &font::GLYPH_L_SMALL,
        b'm' => &font::GLYPH_M_SMALL,
        b'n' => &font::GLYPH_N_SMALL,
        b'o' => &font::GLYPH_O_SMALL,
        b'p' => &font::GLYPH_P_SMALL,
        b'q' => &font::GLYPH_Q_SMALL,
        b'r' => &font::GLYPH_R_SMALL,
        b's' => &font::GLYPH_S_SMALL,
        b't' => &font::GLYPH_T_SMALL,
        b'u' => &font::GLYPH_U_SMALL,
        b'v' => &font::GLYPH_V_SMALL,
        b'w' => &font::GLYPH_W_SMALL,
        b'x' => &font::GLYPH_X_SMALL,
        b'y' => &font::GLYPH_Y_SMALL,
        b'z' => &font::GLYPH_Z_SMALL,
        b'{' => &font::GLYPH_7B,
        b'|' => &font::GLYPH_7C,
        b'}' => &font::GLYPH_7D,
        b'~' => &font::GLYPH_7E,
        0x80 => &font::GLYPH_80,
        0x81 => &font::GLYPH_81,
        0x82 => &font::GLYPH_82,
        0x83 => &font::GLYPH_83,
        0x84 => &font::GLYPH_84,
        0x85 => &font::GLYPH_85,
        0x86 => &font::GLYPH_86,
        0x87 => &font::GLYPH_87,
        0x88 => &font::GLYPH_88,
        0x89 => &font::GLYPH_89,
        0x8a => &font::GLYPH_8A,
        0x8b => &font::GLYPH_8B,
        0x8c => &font::GLYPH_8C,
        0x8d => &font::GLYPH_8D,
        0x8e => &font::GLYPH_8E,
        0x8f => &font::GLYPH_8F,
        0x90 => &font::GLYPH_90,
        0x91 => &font::GLYPH_91,
        0x92 => &font::GLYPH_92,
        0x93 => &font::GLYPH_93,
        0x94 => &font::GLYPH_94,
        0x95 => &font::GLYPH_95,
        0x96 => &font::GLYPH_96,
        0x97 => &font::GLYPH_97,
        0x98 => &font::GLYPH_98,
        0x99 => &font::GLYPH_99,
        0x9a => &font::GLYPH_9A,
        0x9b => &font::GLYPH_9B,
        0x9c => &font::GLYPH_9C,
        0x9d => &font::GLYPH_9D,
        0x9e => &font::GLYPH_9E,
        0x9f => &font::GLYPH_9F,
        0xa0 => &font::GLYPH_A0,
        0xa1 => &font::GLYPH_A1,
        0xa2 => &font::GLYPH_A2,
        0xa3 => &font::GLYPH_A3,
        0xa4 => &font::GLYPH_A4,
        0xa5 => &font::GLYPH_A5,
        0xa6 => &font::GLYPH_A6,
        0xa7 => &font::GLYPH_A7,
        0xa8 => &font::GLYPH_A8,
        0xab => &font::GLYPH_AB,
        0xac => &font::GLYPH_AC,
        0xad => &font::GLYPH_AD,
        0xe0 => &font::GLYPH_E0,
        0xe1 => &font::GLYPH_E1,
        0xe2 => &font::GLYPH_E2,
        0xe3 => &font::GLYPH_E3,
        0xe4 => &font::GLYPH_E4,
        0xe5 => &font::GLYPH_E5,
        0xe6 => &font::GLYPH_E6,
        0xe7 => &font::GLYPH_E7,
        0xe8 => &font::GLYPH_E8,
        0xe9 => &font::GLYPH_E9,
        0xea => &font::GLYPH_EA,
        0xeb => &font::GLYPH_EB,
        0xec => &font::GLYPH_EC,
        0xed => &font::GLYPH_ED,
        0xee => &font::GLYPH_EE,
        0xef => &font::GLYPH_EF,
        0xf1 => &font::GLYPH_F1,
        0xf2 => &font::GLYPH_F2,
        0xf3 => &font::GLYPH_F3,
        0xf8 => &font::GLYPH_F8,
        0xfc => &font::GLYPH_FC,
        0xfd => &font::GLYPH_FD,
        _ => &font::GLYPH_NONE,
    }
}

/// The picture of a character: a byte for the width, then 12 lines with a byte for each pixel.
pub struct Glyph<'a> {
    pub width: u8,
    cells: &'a [u8],
}

impl<'a> Glyph<'a> {
    #[must_use]
    pub fn new(exe: &'a Exe, c: u8) -> Self {
        match exe.raw(letter(c)) {
            [width, cells @ ..] => Self { width: *width, cells },
            [] => Self { width: 0, cells: &[] },
        }
    }

    /// The pixels that are set, line by line.
    pub fn pixels(&self) -> impl Iterator<Item = (i16, i16)> + 'a {
        let (cells, width) = (self.cells, i16::from(self.width));
        let places = (0..HEIGHT).flat_map(move |row| (0..width).map(move |col| (col, row)));
        places.zip(cells).filter(|(_, c)| **c != 0).map(|(place, _)| place)
    }

    /// `glyph_pixel` (5589:085c)
    #[must_use]
    pub fn pixel(&self, x: i16, y: i16) -> bool {
        let width = i16::from(self.width);
        (0..width).contains(&x)
            && (0..HEIGHT).contains(&y)
            && self.cells.get(index(width * y + x)).is_some_and(|c| *c != 0)
    }

    /// The loop over the pixels that `draw_text` (5589:0684) has twice.
    pub fn draw(&self, vga: &mut Vga, x: i16, y: i16, color: u8) {
        let mut cells = self.cells.iter();
        for row in 0..HEIGHT {
            for col in 0..i16::from(self.width) {
                if cells.next().is_some_and(|c| *c != 0) {
                    vga.put_pixel(x + col, y + row, color);
                }
            }
        }
    }
}

pub struct State {
    pub mark_hotkeys: bool,
    pub hotkey_color: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { mark_hotkeys: exe.get(&font::G_MARK_HOTKEYS) != 0, hotkey_color: 0 }
    }
}

/// `set_hotkey_color` (5589:0679)
pub fn set_hotkey_color(g: &mut Game, color: i16) {
    g.font.hotkey_color = color;
}

/// `draw_text` (5589:0684): text in the built-in font. ~ marks the hotkey, and @ draws the next character as a
/// key.
pub fn draw_text(g: &mut Game, x: i16, y: i16, text: &[u8]) {
    if text.len() >= 128 {
        debug_printf(g, g.exe.text(&font::LIT_00));
    }
    g.spend(Work::Text);
    let mut color = g.gfxvars.draw_color;
    let mut px = x;
    let mut chars = text.iter().copied();
    while let Some(c) = chars.next() {
        match c {
            b'~' => {
                if g.gfxvars.draw_color == 152 && g.font.mark_hotkeys {
                    color = g.font.hotkey_color;
                }
                continue;
            }
            b'@' => {
                g.spend(Work::Glyph);
                let glyph = Glyph::new(g.exe, chars.next().unwrap_or_default());
                draw_raised_box(g, px, y - 2, 14, 14, g.gfxvars.color_panel);
                let left = ((14 - i16::from(glyph.width)) >> 1) + px + 1;
                glyph.pixels().for_each(|(col, row)| g.put_pixel(left + col, y + row, color));
                px += 18;
            }
            _ => {
                g.spend(Work::Glyph);
                let glyph = Glyph::new(g.exe, c);
                glyph.pixels().for_each(|(col, row)| g.put_pixel(px + col, y + row, color));
                px += i16::from(glyph.width) + 1;
            }
        }
        if px > g.gfxvars.screen_right - 10 {
            return;
        }
        color = g.gfxvars.draw_color;
    }
}

/// `smooth_big_pixel` (5589:08a1): fills one quarter of an empty double pixel that lies in a corner of the
/// character
fn smooth_big_pixel(g: &mut Game, px: i16, py: i16, glyph: &Glyph<'_>, x: i16, y: i16) {
    let on = |dx: i16, dy: i16| glyph.pixel(x + dx, y + dy);
    let side = [on(0, -1), on(1, 0), on(0, 1), on(-1, 0)];
    if side.iter().filter(|s| **s).count() != 2 {
        return;
    }
    let color = g.gfxvars.draw_color;
    if side[0] && side[1] && !on(1, -1) {
        g.put_pixel(px + 1, py, color);
    } else if side[1] && side[2] && !on(1, 1) {
        g.put_pixel(px + 1, py + 1, color);
    } else if side[2] && side[3] && !on(-1, 1) {
        g.put_pixel(px, py + 1, color);
    } else if side[3] && side[0] && !on(-1, -1) {
        g.put_pixel(px, py, color);
    }
}

/// `font_has_char` (5589:0a1f)
#[must_use]
pub fn font_has_char(g: &Game, c: i16) -> bool {
    u8::try_from(c).is_ok_and(|c| Glyph::new(g.exe, c).width > 0)
}

/// `draw_big_text` (5589:0a51): double size
pub fn draw_big_text(g: &mut Game, x: i16, y: i16, s: &[u8]) {
    let mut left = x;
    for &c in s {
        let glyph = Glyph::new(g.exe, c);
        for row in 0..HEIGHT {
            for col in 0..glyph.width.into() {
                let (px, py) = (col * 2 + left, row * 2 + y);
                if glyph.pixel(col, row) {
                    for (dx, dy) in [(0, 0), (0, 1), (1, 0), (1, 1)] {
                        g.put_pixel(px + dx, py + dy, g.gfxvars.draw_color);
                    }
                } else {
                    smooth_big_pixel(g, px, py, &glyph, col, row);
                }
            }
        }
        left += (i16::from(glyph.width) + 1) * 2;
    }
}

/// `text_width` (5589:0b87)
#[must_use]
pub fn text_width(g: &Game, s: &[u8]) -> i16 {
    s.iter().filter(|c| **c != b'~').map(|c| i16::from(Glyph::new(g.exe, *c).width) + 1).sum()
}

/// `walk_text_pixels` (5589:0bd4)
pub fn walk_text_pixels(g: &mut Game, s: &[u8], mut plot: impl FnMut(&mut Game, i16, i16)) {
    let mut px = 0;
    for &c in s {
        let glyph = Glyph::new(g.exe, c);
        for (col, row) in glyph.pixels() {
            plot(g, px + col, row);
        }
        px += i16::from(glyph.width) + 1;
    }
}

/// `draw_title_text` (5589:0c6d)
pub fn draw_title_text(g: &mut Game, x: i16, y: i16, s: &[u8]) {
    let c = &g.gfxvars;
    let colors = [c.color_black, c.color_shadow_edge, c.color_disabled, c.color_grey45, c.color_white];
    for (d, color) in (0..).zip(colors) {
        set_draw_color(g, color);
        draw_big_text(g, x + d, y + d, s);
    }
}
