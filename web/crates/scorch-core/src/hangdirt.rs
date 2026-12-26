//! `hangdirt.c`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::state::Game;

/// `find_hanging_dirt` (2a1e:0007): in a cavern, walk down column x from the field top past the sky ceiling to the
/// first dirt pixel; if that is above the field bottom, scan the column for a dirt run with sky below.
pub fn find_hanging_dirt(g: &mut Game, x: i16, col: i16) -> bool {
    todo!()
}

/// `find_dirt_gap` (2a1e:0059): 0xce18
pub fn find_dirt_gap(g: &mut Game, x: i16, start: i16, col: i16) -> bool {
    todo!()
}

/// `drop_dirt` (2a1e:0107): make the marked columns fall. Expand the dirt bounds by 5 (clamped to the field), find
/// every hanging-dirt column into the arrays, then repeatedly settle each: erase the old run, walk the gap down,
/// and when a column stops hanging compact it out of the arrays.
pub fn drop_dirt(g: &mut Game) {
    todo!()
}
