//! `initgfx.c`.

use crate::exe::Exe;
use crate::exe::addresses::gfxvars::G_JOYSTICK_SCALE_Y;
use crate::exe::addresses::initgfx as at;
use crate::fgdriver::fg_driver_init;
use crate::platform::num::int;
use crate::platform::vga::Mode;
use crate::platform::x87::x87;
use crate::state::Game;
use crate::uidisc::set_pixel_aspect;

pub struct State {
    pub gfx_ready: bool,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { gfx_ready: exe.get(&at::G_GFX_READY) != 0 }
    }
}

/// `init_graphics`: 0x3dcc:0x19 (double)
pub fn init_graphics(g: &mut Game) {
    if g.gfxvars.graphics_mode < 0 || g.gfxvars.graphics_mode >= int(g.videomodes.video_modes.len()) {
        g.gfxvars.graphics_mode = 0;
    }
    let number = g.videomodes.video_modes[g.gfxvars.graphics_mode].mode;
    if number == 0 {
        g.machine.vga.set_mode(Mode::X360);
    } else {
        fg_driver_init(g);
    }
    g.machine.text_mode = false;
    let m = g.videomodes.video_modes[g.gfxvars.graphics_mode].clone();
    set_pixel_aspect(g, m.aspect);
    let scale_y: f64 = g.exe.get(&G_JOYSTICK_SCALE_Y);
    let c = &mut g.gfxvars;
    c.screen_right = m.width - 1;
    c.screen_bottom = m.height - 1;
    c.box_edge_rows = if m.aspect < 0.8 { 3 } else { 2 };
    c.color_count = m.colors;
    (c.field_left, c.field_top) = (0, 0);
    (c.field_right, c.field_bottom) = (c.screen_right, c.screen_bottom);
    c.mouse_scale_x = (x87(c.cfg_mouse_rate) * x87(c.pixel_aspect)).into();
    c.joystick_scale_x = (x87(scale_y) * x87(c.pixel_aspect)).into();
    g.initgfx.gfx_ready = true;
}

/// `exit_graphics` (4ea1:0198): back to text mode, once.
pub fn exit_graphics(g: &mut Game) {
    if g.initgfx.gfx_ready {
        g.initgfx.gfx_ready = false;
        g.machine.set_text_mode();
    }
}

/// `draw_line` (4ea1:01b3): Bresenham line in the current draw colour.
pub fn draw_line(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let (mut x, mut y) = (x1, y1);
    let (sx, sy) = (if x2 < x1 { -1 } else { 1 }, if y2 < y1 { -1 } else { 1 });
    let (mut dx, mut dy) = ((x2 - x1).abs(), (y2 - y1).abs());
    let (mut mx, mut my) = (sx, 0);
    if dx < dy {
        (dx, dy) = (dy, dx);
        (mx, my) = (0, sy);
    }
    let mut err = dy + dy - dx;
    for _ in 0..=dx {
        g.put_pixel(x, y, g.gfxvars.draw_color);
        if err < 0 {
            x += mx;
            y += my;
            err += dy + dy;
        } else {
            x += sx;
            y += sy;
            err += dy + dy - dx - dx;
        }
    }
}

/// `set_draw_color` (4ea1:028f)
pub fn set_draw_color(g: &mut Game, color: i16) {
    g.gfxvars.draw_color = color;
}

// slow_hline (4ea1:029a), slow_vline (4ea1:02ba) and slow_fill_rect (4ea1:02da) are for drivers that no mode uses.
