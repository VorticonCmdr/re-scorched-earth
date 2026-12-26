//! `pixellist.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::state::Game;
use crate::tankicon::Pixel;

/// `clear_pixel_list` (37d2:000b): restore the sky below the list
pub fn clear_pixel_list(g: &mut Game, x0: i16, y0: i16, list: &[Pixel]) {
    todo!()
}

/// `crumble_pixels` (37d2:004a): the pixels slide down into a heap
pub fn crumble_pixels(g: &mut Game, x0: i16, y0: i16, list: &[Pixel]) {
    todo!()
}

/// `scatter_pixels` (37d2:0392): the pixels fly apart; erase = only clear them
pub fn scatter_pixels(g: &mut Game, x0: i16, y0: i16, list: &[Pixel], erase: bool) {
    todo!()
}
