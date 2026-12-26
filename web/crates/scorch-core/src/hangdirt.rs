//! Dirt that hangs in the air falls down (`hangdirt.c`, segment 2a1e).

use crate::dirtcolumns::redraw_shields;
use crate::environment::draw_dirt_pixel;
use crate::keyboard::kb_poll_scan;
use crate::sky::draw_sky_pixel;
use crate::state::Game;

/// `find_hanging_dirt` (2a1e:0007): in a cavern, the search starts below the ceiling.
pub fn find_hanging_dirt(g: &mut Game, x: i16, col: i16) -> bool {
    let mut y = g.gfxvars.field_top;
    if g.game.is_cavern {
        while g.get_pixel(x, y) < 0x69 {
            y += 1;
        }
        if y >= g.gfxvars.field_bottom {
            return false;
        }
    }
    find_dirt_gap(g, x, y, col)
}

/// `find_dirt_gap` (2a1e:0059): looks for dirt with sky below it, from row `start` down, and notes both in place `col`.
pub fn find_dirt_gap(g: &mut Game, x: i16, start: i16, col: i16) -> bool {
    let bottom = g.gfxvars.field_bottom;
    let mut top = start;
    while top < bottom {
        if Game::is_dirt(g.get_pixel(x, top)) {
            let mut end = top + 1;
            let mut below = 0;
            while end <= bottom {
                below = g.get_pixel(x, end);
                if !Game::is_dirt(below) {
                    break;
                }
                end += 1;
            }
            if end <= bottom && below >= 0x69 {
                let c = &mut g.dirtcolumns.dirt_columns;
                (c.top[col], c.gap[col]) = (top, end);
                return true;
            }
            top = end;
        }
        top += 1;
    }
    false
}

/// `drop_dirt` (2a1e:0107): all marked columns fall, one pixel each in turn.
pub fn drop_dirt(g: &mut Game) {
    let (field_left, field_right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let first = (g.game.dirt_min_x - 5).max(field_left);
    let last = (g.game.dirt_max_x + 5).min(field_right);
    let mut count = 0;
    for x in first..=last {
        if find_hanging_dirt(g, x, count) {
            g.dirtcolumns.dirt_columns.x[count] = x;
            count += 1;
        }
    }
    g.game.dirt_min_x = field_right * 2;
    g.game.dirt_max_x = 0;
    if count == 0 {
        return;
    }
    redraw_shields(g);
    while count > 0 {
        kb_poll_scan(g);
        let mut i = 0;
        while i < count {
            let c = &mut g.dirtcolumns.dirt_columns;
            let (x, top, mut gap) = (c.x[i], c.top[i], c.gap[i]);
            c.top[i] += 1;
            draw_sky_pixel(g, x, top);
            draw_dirt_pixel(g, x, gap);
            let below = loop {
                gap += 1;
                let color = g.get_pixel(x, gap);
                if !Game::is_dirt(color) {
                    break color;
                }
            };
            g.dirtcolumns.dirt_columns.gap[i] = gap;
            // the end of its fall, if there is no other gap below; the last column takes its place
            if (below <= 0x69 || gap > g.gfxvars.field_bottom) && !find_dirt_gap(g, x, gap, i) {
                count -= 1;
                let c = &mut g.dirtcolumns.dirt_columns;
                (c.top[i], c.gap[i], c.x[i]) = (c.top[count], c.gap[count], c.x[count]);
            } else {
                i += 1;
            }
        }
    }
}
