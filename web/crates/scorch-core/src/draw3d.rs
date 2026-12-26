//! `draw3d.c`.

use crate::state::Game;

/// `draw_raised_box` (4dab:000b): a filled box at (x,y) of size w x h, bevelled so it looks raised (light top-left,
/// dark bottom-right).
pub fn draw_raised_box(g: &mut Game, x: i16, y: i16, w: i16, h: i16, fill: i16) {
    let c = &g.gfxvars;
    let (white, light, dark, shadow) = (c.color_white, c.color_light_edge, c.color_dark_edge, c.color_shadow_edge);
    let three = c.box_edge_rows == 3;
    g.vline(x, y + 1, y + h - 1, white);
    g.vline(x + 1, y + 2, y + h - 2, white);
    g.hline(x, x + w, y, light);
    g.hline(x + 1, x + w - 1, y + 1, light);
    if three {
        g.hline(x + 2, x + w - 2, y + 2, light);
    }
    g.vline(x + w, y + 1, y + h - 1, dark);
    g.vline(x + w - 1, y + 2, y + h - 2, dark);
    g.hline(x, x + w, y + h, shadow);
    g.hline(x + 1, x + w - 1, y + h - 1, shadow);
    if three {
        g.hline(x + 2, x + w - 2, y + h - 2, shadow);
    }
    let edge = if three { 3 } else { 2 };
    g.fill_rect(x + 2, y + edge, x + w - 2, y + h - edge, fill);
}

/// `draw_sunken_frame` (4dab:0180): a one-pixel frame with corners (x1,y1)-(x2,y2), bevelled so it looks recessed
/// (dark top-left, light bottom-right).
pub fn draw_sunken_frame(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    g.vline(x1, y1, y2 - 1, g.gfxvars.color_dark_edge);
    g.hline(x1 + 1, x2, y1, g.gfxvars.color_shadow_edge);
    g.vline(x2, y1 + 1, y2, g.gfxvars.color_white);
    g.hline(x1, x2 - 1, y2, g.gfxvars.color_light_edge);
}

/// `draw_groove` (4dab:01df): a vertical double line (light then dark) at x, from y1 to y2.
pub fn draw_groove(g: &mut Game, x: i16, y1: i16, y2: i16) {
    g.vline(x, y1, y2, g.gfxvars.color_white);
    g.vline(x + 1, y1, y2, g.gfxvars.color_dark_edge);
}
