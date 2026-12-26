//! `retreat.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::dialog::DialogId;
use crate::dialog::Outcome;
use crate::exe::Exe;
use crate::player::PlayerId;
use crate::state::Game;

pub struct State {
    pub retreat_answer: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { retreat_answer: 0 }
    }
}

/// `retreat_answer_button` (3ef5:0006)
pub fn retreat_answer_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `retreat_dialog` (3ef5:0031)
pub fn retreat_dialog(g: &mut Game) {
    todo!()
}

/// `retreat_plot_pixel` (3ef5:01f0): only over sky
pub fn retreat_plot_pixel(g: &mut Game, x: i16, y: i16, color: i16) {
    todo!()
}

/// `retreat_erase_pixel` (3ef5:024c)
pub fn retreat_erase_pixel(g: &mut Game, x: i16, y: i16, color: i16) {
    todo!()
}

/// `player_retreat` (3ef5:029a): a white flag, then the player flies off and the tank explodes. Original bug: the
/// bars of player 3 are erased, whoever retreats, because the loop variable is used instead of the player's index.
pub fn player_retreat(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `retreat_draw_sprite` (3ef5:067b): frame is not used
pub fn retreat_draw_sprite(
    g: &mut Game,
    x: i16,
    y: i16,
    color: i16,
    frame: i16,
    plot: impl FnMut(&mut Game, i16, i16, i16),
) {
    todo!()
}

/// `retreat_erase_trail` (3ef5:06d4): pixels that the figure at (+dx,+dy) leaves
pub fn retreat_erase_trail(g: &mut Game, x: i16, y: i16, dx: i16, dy: i16, plot: impl FnMut(&mut Game, i16, i16, i16)) {
    todo!()
}

/// `erase_player_bar` (3ef5:0742): and repair the frame next to living players
pub fn erase_player_bar(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, i: i16) {
    todo!()
}
