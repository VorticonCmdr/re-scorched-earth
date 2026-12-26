//! Which columns of dirt have to fall (`dirtcolumns.cpp`, segment 262c).

use crate::choices::Walls;
use crate::drawtank::draw_all_tanks;
use crate::exe::Exe;
use crate::exe::addresses::dirtcolumns as at;
use crate::hangdirt::drop_dirt;
use crate::keyboard::kb_poll_scan;
use crate::platform::num::{index, unsigned};
use crate::player::next_player;
use crate::shield::shield_prepare_dirt_fall;
use crate::speaker::speaker_off;
use crate::state::Game;
use crate::table::Table;
use crate::uidisc::offset_to_screen;
use crate::vgacolor::set_vga_color;

pub struct State {
    /// The arrays are not there yet.
    pub dirt_alloc_flag: bool,
    pub dirt_columns: DirtColumns,
}

/// `g_dirt_columns`: the columns that fall, one place in all three for each
#[derive(Default)]
pub struct DirtColumns {
    /// upper end of the dirt
    pub top: Table<i16>,
    /// first row of the gap below it
    pub gap: Table<i16>,
    pub x: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { dirt_alloc_flag: exe.get(&at::G_DIRT_ALLOC_FLAG) != 0, dirt_columns: DirtColumns::default() }
    }
}

/// `alloc_dirt_columns` (262c:000c): room for the whole width of the screen
fn alloc_dirt_columns(g: &mut Game) {
    g.dirtcolumns.dirt_alloc_flag = false;
    let columns = || Table::new(index(g.gfxvars.screen_right));
    g.dirtcolumns.dirt_columns = DirtColumns { top: columns(), gap: columns(), x: columns() };
}

/// `mark_dirt_radius` (262c:0078): the dirt in the columns of a circle can fall. With wrap-around walls that is the whole
/// field if the circle goes over the edge.
pub fn mark_dirt_radius(g: &mut Game, x: i16, radius: i16) {
    let (right, _) = offset_to_screen(g, x, 0, radius, 0);
    let (left, _) = offset_to_screen(g, x, 0, -radius, 0);
    mark_dirt_columns(g, left - 1, right + 1);
    let (field_left, field_right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    if g.game.wall_type == Walls::Wrap && (left < field_left || right > field_right) {
        mark_dirt_columns(g, field_left, field_right);
    }
}

/// `mark_dirt_columns` (262c:0104): the dirt in the columns `a` to `b` can fall.
pub fn mark_dirt_columns(g: &mut Game, a: i16, b: i16) {
    if b < g.gfxvars.field_left || a > g.gfxvars.field_right {
        return;
    }
    g.game.dirt_min_x = g.game.dirt_min_x.min(a);
    g.game.dirt_max_x = g.game.dirt_max_x.max(b);
}

/// `earth_disrupter_hit` (262c:013e): the dirt flickers, then all marked columns fall. As for each weapon, the caller passes
/// a place, but the original ignores it.
pub fn earth_disrupter_hit(g: &mut Game, _x: i16, _y: i16) {
    if g.dirtcolumns.dirt_alloc_flag {
        alloc_dirt_columns(g);
    }
    let (red, green, blue) = (g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue);
    for _ in 0..100 {
        if g.gfxvars.cfg_sound {
            let pitch = g.random.random_below(100);
            g.machine.sound(unsigned(pitch * 100 + 1000));
        }
        let v = g.random.random_below(101);
        let mixed = |c: i16| c * v / 100 + (100 - v) * 63 / 100;
        set_vga_color(g, 0x50, mixed(red), mixed(green), mixed(blue));
        g.delay(2);
        if g.gfxvars.cfg_sound {
            speaker_off(g);
        }
        kb_poll_scan(g);
    }
    set_vga_color(g, 0x50, red, green, blue);
    redraw_shields(g);
    drop_dirt(g);
    draw_all_tanks(g);
}

/// `settle_dirt` (262c:0238): the marked columns fall, always with 100 in `cfg_suspend_dirt_inv`, else with that probability.
pub fn settle_dirt(g: &mut Game) {
    draw_all_tanks(g);
    let chance = g.game.cfg_suspend_dirt_inv;
    if chance == 0 {
        return;
    }
    if g.dirtcolumns.dirt_alloc_flag {
        alloc_dirt_columns(g);
    }
    if g.game.dirt_min_x > g.game.dirt_max_x {
        return;
    }
    if chance == 100 || (!g.game.dirt_settling && g.random.random_below(100) < chance) {
        g.game.dirt_settling = true;
        redraw_shields(g);
        drop_dirt(g);
        draw_all_tanks(g);
    }
}

/// `redraw_shields` (262c:029f): all living players prepare their shield for falling dirt.
pub fn redraw_shields(g: &mut Game) {
    let mut cursor = 0;
    while let Some(p) = next_player(g, &mut cursor) {
        if g[p].alive {
            shield_prepare_dirt_fall(g, p);
        }
    }
}
