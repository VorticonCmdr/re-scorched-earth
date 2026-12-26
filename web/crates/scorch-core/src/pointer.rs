//! `pointer.cpp`.

use crate::exe::Exe;
use crate::exe::addresses::gfxvars::G_JOYSTICK_SCALE_Y;
use crate::exe::addresses::pointer as at;
use crate::joystick::joystick_to_step;
use crate::platform::clock::Work;
use crate::platform::x87::x87;
use crate::speaker::beep;
use crate::state::Game;

/// A pixel of the arrow.
#[derive(Clone, Copy, Debug, Default)]
pub struct ShapePixel {
    pub x: i16,
    pub y: i16,
    pub color: i16,
}

const PIXELS: usize = 28;
/// The compiler makes `g_pointer_arrow` with code, because it takes the colours from variables. Its places are here in
/// the same order.
const ARROW: [(i16, i16); PIXELS] = [
    (0, 0),
    (0, 1),
    (0, 2),
    (0, 3),
    (0, 4),
    (3, 4),
    (4, 5),
    (5, 6),
    (1, 0),
    (2, 0),
    (3, 0),
    (4, 0),
    (1, 4),
    (2, 3),
    (3, 2),
    (4, 1),
    (4, 3),
    (5, 4),
    (6, 5),
    (1, 1),
    (1, 2),
    (1, 3),
    (2, 1),
    (2, 2),
    (3, 1),
    (3, 3),
    (4, 4),
    (5, 5),
];

/// The arrow, over the pixels that it hides.
fn draw(g: &mut Game) {
    for i in 0..PIXELS {
        let (p, x, y) = (g.pointer.shape[i], g.pointer.pointer_x, g.pointer.pointer_y);
        g.pointer.saved[i] = g.get_pixel(p.x + x, p.y + y);
        g.put_pixel(p.x + x, p.y + y, p.color);
    }
}

/// The screen without the arrow.
fn erase(g: &mut Game) {
    for i in 0..PIXELS {
        let p = g.pointer.shape[i];
        g.put_pixel(p.x + g.pointer.pointer_x, p.y + g.pointer.pointer_y, g.pointer.saved[i]);
    }
}

fn inside(g: &Game, x: i16, y: i16) -> (i16, i16) {
    let (p, c) = (&g.pointer, &g.gfxvars);
    (
        x.max(p.pointer_min_x).min(c.screen_right - p.pointer_width),
        y.max(p.pointer_min_y).min(c.screen_bottom - p.pointer_height),
    )
}

/// The new place of the pointer. If the page follows the system pointer, it knows the place itself.
fn moved(g: &mut Game) -> (i16, i16) {
    let ((dx, dy), scale_x, scale_y) = if g.gfxvars.use_joystick {
        g.spend(Work::PollPointer);
        let (x, y, _) = g.machine.pointer.joystick.unwrap_or_default();
        (joystick_to_step(g, x, y), g.gfxvars.joystick_scale_x, g.exe.get(&G_JOYSTICK_SCALE_Y))
    } else {
        let motion = mouse_get_motion(g);
        if let Some((x, y)) = g.machine.pointer.take_place(g.machine.clock.nanoseconds()) {
            return inside(g, x, y);
        }
        (motion, g.gfxvars.mouse_scale_x, g.gfxvars.cfg_mouse_rate)
    };
    let step = |from: i16, d: i16, scale: f64| (x87(d) * x87(scale) + x87(from)).trunc_to_i16();
    let (x, y) = (step(g.pointer.pointer_x, dx, scale_x), step(g.pointer.pointer_y, dy, scale_y));
    inside(g, x, y)
}

pub struct State {
    pub pointer_on: bool,
    pub pointer_show_count: i16,
    pub pointer_shape_id: i16,
    pub pointer_x: i16,
    pub pointer_y: i16,
    pub pointer_min_x: i16,
    pub pointer_min_y: i16,
    pub pointer_width: i16,
    pub pointer_height: i16,
    /// `g_pointer_arrow`, with the colours of the game
    pub arrow: [ShapePixel; PIXELS],
    /// `g_pointer_shape`: the shape that is drawn
    pub shape: [ShapePixel; PIXELS],
    /// `g_pointer_saved`: the screen below
    pub saved: [i16; PIXELS],
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            pointer_on: exe.get(&at::G_POINTER_ON) != 0,
            pointer_show_count: exe.get(&at::G_POINTER_SHOW_COUNT),
            pointer_shape_id: exe.get(&at::G_POINTER_SHAPE_ID),
            pointer_x: exe.get(&at::G_POINTER_X),
            pointer_y: exe.get(&at::G_POINTER_Y),
            pointer_min_x: 0,
            pointer_min_y: 0,
            pointer_width: 0,
            pointer_height: 0,
            arrow: ARROW.map(|(x, y)| ShapePixel { x, y, color: 0 }),
            shape: [ShapePixel::default(); PIXELS],
            saved: [0; PIXELS],
        }
    }
}

/// `pointer_set_colors` (54e7:0009)
pub fn pointer_set_colors(g: &mut Game, c0: i16, c1: i16, c2: i16, c3: i16, c4: i16, c5: i16) {
    for (i, p) in g.pointer.arrow.iter_mut().enumerate() {
        p.color = match i {
            0..5 => c0,
            5..8 => c1,
            8..12 => c2,
            12..16 => c3,
            16..19 => c4,
            _ => c5,
        };
    }
}

/// `pointer_enable` (54e7:0097): hide it before switching off (beeps if not)
pub fn pointer_enable(g: &mut Game, on: bool) {
    if g.pointer.pointer_show_count != 0 {
        beep(g, 200, 40);
    }
    g.pointer.pointer_on = on;
}

/// `pointer_init` (54e7:00bf): 0 if the chosen device is missing
pub fn pointer_init(g: &mut Game) -> bool {
    g.pointer.pointer_x = g.gfxvars.screen_right >> 1;
    g.pointer.pointer_y = g.gfxvars.screen_bottom >> 1;
    pointer_set_shape(g, 0);
    let c = &g.gfxvars;
    if (c.use_joystick && !c.joystick_present) || (c.use_mouse && !c.mouse_present) {
        return false;
    }
    if c.use_joystick || c.use_mouse {
        g.pointer.pointer_on = true;
    }
    true
}

/// `pointer_is_visible` (54e7:0117)
pub fn pointer_is_visible(g: &mut Game) -> bool {
    g.pointer.pointer_on && g.pointer.pointer_show_count >= 1
}

/// `pointer_reset_show` (54e7:0133)
pub fn pointer_reset_show(g: &mut Game) {
    if g.pointer.pointer_on {
        g.pointer.pointer_show_count = 0;
    }
}

/// `pointer_show` (54e7:0147): calls nest with pointer_hide
pub fn pointer_show(g: &mut Game) {
    if g.pointer.pointer_on {
        g.pointer.pointer_show_count += 1;
        if g.pointer.pointer_show_count == 1 {
            draw(g);
        }
    }
}

/// `pointer_hide` (54e7:01c5)
pub fn pointer_hide(g: &mut Game) {
    if g.pointer.pointer_on {
        g.pointer.pointer_show_count -= 1;
        if g.pointer.pointer_show_count == 0 {
            erase(g);
        }
    }
}

/// `pointer_update` (54e7:0213): move it with the device and redraw
pub fn pointer_update(g: &mut Game) {
    if !g.pointer.pointer_on || g.pointer.pointer_show_count <= 0 {
        return;
    }
    let (x, y) = moved(g);
    if (x, y) != (g.pointer.pointer_x, g.pointer.pointer_y) {
        erase(g);
        (g.pointer.pointer_x, g.pointer.pointer_y) = (x, y);
        draw(g);
    }
}

/// `pointer_track` (54e7:03f9): the same without drawing. The goto is a guess: the end of the two branches is not
/// shared here, as it is in pointer_update.
pub fn pointer_track(g: &mut Game) {
    if g.pointer.pointer_on {
        (g.pointer.pointer_x, g.pointer.pointer_y) = moved(g);
    }
}

/// `pointer_get` (54e7:0533): buttons and, unless x is 0, the position
pub fn pointer_get(g: &mut Game) -> (i16, i16, i16) {
    let (x, y) = (g.pointer.pointer_x, g.pointer.pointer_y);
    if !g.pointer.pointer_on {
        return (0, x, y);
    }
    if g.gfxvars.use_joystick {
        g.spend(Work::PollPointer);
        return (g.machine.pointer.joystick.map_or(0, |(_, _, buttons)| buttons.into()), x, y);
    }
    (mouse_get_buttons(g), x, y)
}

/// `pointer_set_pos` (54e7:0575)
pub fn pointer_set_pos(g: &mut Game, x: i16, y: i16) {
    if g.pointer.pointer_on {
        pointer_hide(g);
        (g.pointer.pointer_x, g.pointer.pointer_y) = inside(g, x, y);
        pointer_show(g);
    }
}

/// `pointer_exit` (54e7:05e5)
pub fn pointer_exit(g: &mut Game) {
    g.pointer.pointer_on = false;
}

/// `mouse_get_buttons` (54e7:061c)
pub fn mouse_get_buttons(g: &mut Game) -> i16 {
    g.spend(Work::PollPointer);
    g.machine.pointer.take_buttons(g.machine.clock.nanoseconds()).into()
}

/// `mouse_get_motion` (54e7:066b): movement since the last call
pub fn mouse_get_motion(g: &mut Game) -> (i16, i16) {
    g.spend(Work::PollPointer);
    std::mem::take(&mut g.machine.pointer.moved)
}

// mouse_get_type (54e7:069c): 4 = PS/2. The page has the other kind.

/// `pointer_set_shape` (54e7:06c0): 0, the arrow, is the only shape
pub fn pointer_set_shape(g: &mut Game, shape: i16) {
    if shape == g.pointer.pointer_shape_id {
        return;
    }
    pointer_hide(g);
    g.pointer.pointer_shape_id = shape;
    if shape == 0 {
        let p = &mut g.pointer;
        (p.pointer_min_x, p.pointer_min_y, p.pointer_width, p.pointer_height) = (0, 0, 5, 5);
        p.shape = p.arrow;
    }
    pointer_show(g);
}

/// `detect_pointers` (54e7:074d)
pub fn detect_pointers(g: &mut Game) {
    g.spend(Work::PollPointer); // mouse_detect (54e7:063e): the page always has a pointer
    let stick = g.machine.pointer.joystick;
    let c = &mut g.gfxvars;
    c.joystick_present = stick.is_some();
    if let Some((x, y, _)) = stick {
        (c.joystick_rest_x, c.joystick_rest_y) = (x, y);
    }
    c.mouse_present = true;
}
