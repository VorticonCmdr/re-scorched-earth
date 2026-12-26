//! walkline.cpp -- lines and circles that call a function for each point (271b).

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::player::PlayerId;
use crate::state::Game;
/// What the function of a walk wants next. C: 1 and 0.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Walk {
    On,
    Stop,
}

/// `walk_line` (271b:0733): Bresenham from (x0, y0) to (x1, y1), both included.
///
/// 16-bit integers wrap in the original, and shots do fly that far, so they wrap here too.
pub fn walk_line(x0: i16, y0: i16, x1: i16, y1: i16, mut step: impl FnMut(i16, i16) -> Walk) {
    let (mut x, mut y) = (x0, y0);
    let mut dx = x1.wrapping_sub(x0);
    let mut dy = y1.wrapping_sub(y0);
    let sx = if dx < 0 { -1 } else { 1 };
    let sy = if dy < 0 { -1 } else { 1 };
    dx = dx.wrapping_abs();
    dy = dy.wrapping_abs();
    // the step along the longer side
    let (ax, ay) = if dx < dy {
        std::mem::swap(&mut dx, &mut dy);
        (0, sy)
    } else {
        (sx, 0)
    };
    let straight = dy.wrapping_add(dy);
    let mut d = straight.wrapping_sub(dx);
    let diagonal = d.wrapping_sub(dx);
    let mut i: i16 = 0;
    while i <= dx {
        if step(x, y) == Walk::Stop {
            return;
        }
        if d < 0 {
            x = x.wrapping_add(ax);
            y = y.wrapping_add(ay);
            d = d.wrapping_add(straight);
        } else {
            x = x.wrapping_add(sx);
            y = y.wrapping_add(sy);
            d = d.wrapping_add(diagonal);
        }
        i = i.wrapping_add(1);
    }
}

// --- not ported yet ---

pub struct State {
    pub ball_cx: i16,
    pub ball_cy: i16,
    pub ball_color: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { ball_cx: 0, ball_cy: 0, ball_color: 0 }
    }
}

/// `tank_dies` (271b:0005): run the death sequence for a destroyed tank -- draw its name label and award the kill,
/// then pick one of a dozen random death effects, and finally redraw the scoreboard bars.
pub fn tank_dies(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `death_siren` (271b:03b5): cycle the dying tank's eight colours 40 times with a rising 1000..4000 Hz tone (or a
/// short delay when sound is off).
pub fn death_siren(g: &mut Game, color: i16) {
    todo!()
}

/// `static_ball_pixel` (271b:0427): plot one crackle pixel (1 time in 4), following wrap-around walls, clipped to
/// the playing field.
pub fn static_ball_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `static_ball_mirror` (271b:04a3): walk_line callback -- plot the point in all four quadrants around the ball
/// centre.
pub fn static_ball_mirror(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `static_ball_erase_pixel` (271b:050e): walk-disc callback -- turn the ball's colour back into sky.
pub fn static_ball_erase_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `death_static_ball` (271b:0543): a crackling ball of radius 45..104 grows from the dead tank in colour-250,
/// drawing rings with static_ball_mirror, then does 20 damage to every living tank inside it, and finally erases
/// itself.
pub fn death_static_ball(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `tank_fly_apart` (271b:081b): death effect / Mass Kill -- grab the tank's pixels and scatter them off the field,
/// then free the buffer.
pub fn tank_fly_apart(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `tank_crumble` (271b:0884): like tank_fly_apart, but the pixels trickle down into a heap (unused in the shipped
/// game).
pub fn tank_crumble(g: &mut Game, p: PlayerId) {
    todo!()
}
