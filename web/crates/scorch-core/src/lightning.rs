//! `lightning.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;

pub struct State {
    pub bolt_x: i16,
    pub bolt_y: i16,
    pub bolt_flag38: bool,
    pub bolt_flag3a: bool,
    pub bolt_minx: i16,
    pub bolt_maxx: i16,
    pub bolt_maxy: i16,
    pub bolt_count: i16,
    pub bolt_tank_hit: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            bolt_x: 0,
            bolt_y: 0,
            bolt_flag38: false,
            bolt_flag3a: false,
            bolt_minx: 0,
            bolt_maxx: 0,
            bolt_maxy: 0,
            bolt_count: 0,
            bolt_tank_hit: false,
        }
    }
}

/// `lightning_step` (480f:000c): the per-pixel callback walked along the bolt. - off the sides: stop (or wrap the x
/// coordinate to the far edge); - over a tank colour (<0x50): if HOSTILE_ENVIRONMENT, deal 10 damage, then record
/// the end point and stop; - over dirt (>=0x69): grow the damage box, burn the pixel white, and with a 1-in-10
/// chance record the end point and stop; otherwise keep going; - over sky (0x50..0x68): paint a flicker colour and
/// stop. Returns 1 to continue the line, 0 to end it.
pub fn lightning_step(g: &mut Game, x: i16, y: i16) -> bool {
    todo!()
}

/// `thunder` (480f:0148): 2 to 5 short brightenings of the clouds with a click.
pub fn thunder(g: &mut Game) {
    todo!()
}

/// `lightning_strike` (480f:0219): draw the bolt, brighten the sky, remove it.
pub fn lightning_strike(g: &mut Game) {
    todo!()
}

/// `lightning_bolt` (480f:0390): a random piece towards the ground; calls itself at the end point, with up to about
/// 12 extra branches.
pub fn lightning_bolt(g: &mut Game, x: i16, y: i16) {
    todo!()
}
