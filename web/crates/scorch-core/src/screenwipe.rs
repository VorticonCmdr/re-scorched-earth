//! Seven ways to fill a rectangle with the colour of the panels (`screenwipe.c`, segment 2917). The game uses only the second.

use crate::dissolve::dissolve_all;
use crate::exe::Exe;
use crate::exe::addresses::screenwipe::G_WIPE_BLOCK_SIZE;
use crate::initgfx::{draw_line, set_draw_color};
use crate::scatter::{scatter_begin, scatter_next};
use crate::state::Game;

pub struct State {
    pub wipe_x1: i16,
    pub wipe_y1: i16,
    pub wipe_x2: i16,
    pub wipe_y2: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { wipe_x1: 0, wipe_y1: 0, wipe_x2: 0, wipe_y2: 0 }
    }
}

/// `screen_wipe` (2917:000b): the corners can come in any order.
pub fn screen_wipe(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    wipe_blocks_random(g, x1.min(x2), y1.min(y2), x1.max(x2), y1.max(y2));
}

fn hline(g: &mut Game, x1: i16, x2: i16, y: i16) {
    g.hline(x1, x2, y, g.gfxvars.color_panel);
}

/// How many blocks a length needs
fn blocks(g: &Game, length: i16) -> i16 {
    let size = g.exe.get(&G_WIPE_BLOCK_SIZE);
    (length + size - 1) / size
}

/// Block (`bx`, `by`) of a rectangle
fn clear_block(g: &mut Game, (x1, y1, x2, y2): (i16, i16, i16, i16), bx: i16, by: i16) {
    let size = g.exe.get(&G_WIPE_BLOCK_SIZE);
    let (right, bottom) = (((bx + 1) * size + x1).min(x2), ((by + 1) * size + y1).min(y2));
    g.fill_rect(size * bx + x1, size * by + y1, right, bottom, g.gfxvars.color_panel);
}

/// `wipe_blocks_ordered` (2917:00ca)
pub fn wipe_blocks_ordered(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let (w, h) = (blocks(g, x2 - x1 + 1), blocks(g, y2 - y1 + 1));
    scatter_begin(g, 0, 0, w, h);
    while let Some((bx, by)) = scatter_next(g) {
        clear_block(g, (x1, y1, x2, y2), bx, by);
    }
}

/// `wipe_blocks_random` (2917:0201)
pub fn wipe_blocks_random(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let (w, h) = (blocks(g, x2 - x1 + 1), blocks(g, y2 - y1 + 1));
    let s = &mut g.screenwipe;
    (s.wipe_x1, s.wipe_y1, s.wipe_x2, s.wipe_y2) = (x1, y1, x2, y2);
    // C: wipe_clear_block (2917:019a)
    dissolve_all(g, w, h, |g, bx, by| clear_block(g, (x1, y1, x2, y2), bx, by));
}

/// `wipe_radial` (2917:026b): a line turns around the centre.
pub fn wipe_radial(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let (cx, cy) = (((x2 - x1 + 1) >> 1) + x1, ((y2 - y1 + 1) >> 1) + y1);
    set_draw_color(g, g.gfxvars.color_panel);
    let ends = (x1..=x2).map(|x| (x, y1));
    let ends = ends.chain((y1..=y2).map(|y| (x2, y)));
    let ends = ends.chain((x1..=x2).rev().map(|x| (x, y2)));
    let ends = ends.chain((y1..=y2).rev().map(|y| (x1, y)));
    for (x, y) in ends {
        draw_line(g, cx, cy, x, y);
    }
}

/// `wipe_from_centre` (2917:0319): four lines move to the centre, three times.
pub fn wipe_from_centre(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let (cx, cy) = (((x2 - x1 + 1) >> 1) + x1, ((y2 - y1 + 1) >> 1) + y1);
    let n = (cx - x1).max(cy - y1) + 2;
    let color = g.gfxvars.color_panel;
    for pass in 0..3 {
        for d in (0..=n + pass).rev().step_by(3) {
            if cx + d <= x2 {
                g.vline(cx + d, y1, y2, color);
            }
            if cx - d >= x1 {
                g.vline(cx - d, y1, y2, color);
            }
            if cy + d <= y2 {
                hline(g, x1, x2, cy + d);
            }
            if cy - d >= y1 {
                hline(g, x1, x2, cy - d);
            }
            g.delay(1);
        }
    }
}

/// `wipe_blinds` (2917:041d)
pub fn wipe_blinds(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    for i in 0..20 {
        g.delay(10);
        for y in (y1 + i..=y2).step_by(20) {
            hline(g, x1, x2, y);
        }
    }
}

/// `wipe_columns` (2917:046c): columns fall and rise in turn.
pub fn wipe_columns(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    for i in 0..=y2 - y1 {
        for (n, x) in (x1..x2).step_by(20).enumerate() {
            hline(g, x, (x + 20).min(x2), if n % 2 == 0 { y1 + i } else { y2 - i });
        }
    }
}

/// `wipe_clear_frame` (2917:04f1): the area between two rectangles
fn wipe_clear_frame(g: &mut Game, (x1, y1, x2, y2): (i16, i16, i16, i16), inner: (i16, i16, i16, i16)) {
    for y in y1..=y2 {
        if (inner.1..=inner.3).contains(&y) {
            hline(g, x1, inner.0, y);
            hline(g, inner.2, x2, y);
        } else {
            hline(g, x1, x2, y);
        }
    }
}

/// `wipe_shrinking_frames` (2917:054a)
pub fn wipe_shrinking_frames(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    const STEP: i16 = 5;
    let mut outer = (x1, y1, x2, y2);
    loop {
        let (left, top, right, bottom) = outer;
        let inner = (left + STEP, top + STEP, right - STEP, bottom - STEP);
        wipe_clear_frame(g, outer, inner);
        if inner.0 > inner.2 || inner.1 > inner.3 {
            return;
        }
        outer = inner;
    }
}
