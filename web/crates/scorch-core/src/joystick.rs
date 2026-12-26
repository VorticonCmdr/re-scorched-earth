//! The joystick as a pointer (`joystick.c`, segment 31dd).

use crate::state::Game;

/// `joystick_to_step` (31dd:0005): a value of the game port as a step of -5, 0 or 5, compared with the rest position.
#[must_use]
pub fn joystick_to_step(g: &Game, x: i16, y: i16) -> (i16, i16) {
    let c = &g.gfxvars;
    let step = |d: i16| if d.abs() > c.joy_dead_zone { 5 * d.signum() } else { 0 };
    (step(x - c.joystick_rest_x), step(y - c.joystick_rest_y))
}
