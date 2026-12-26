//! Napalm, Hot Napalm and Liquid Dirt (`liquid.c`, segment 36e6): a liquid that flows down drop by drop.

use crate::dirtcolumns::{mark_dirt_columns, settle_dirt};
use crate::drawtank::hit_tank;
use crate::environment::draw_dirt_pixel;
use crate::exe::Exe;
use crate::exe::addresses::liquid as at;
use crate::flame::{FLAME, FLAME_COLORS, click, draw_flame, flicker, set_flame_palette};
use crate::keyboard::kb_poll_scan;
use crate::palette::palette_rotate;
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::table::Table;
use crate::tracer::distance_to;
use crate::vgacolor::set_vga_color;
use std::cmp::Reverse;

/// `liquid_color` of the two liquids
const LIQUID_DIRT: i16 = 0x50;
const NAPALM: i16 = 0xfe;
/// The drops have the numbers 1 to 100.
const DROPS: i16 = 101;
const FREE: i16 = -1;

/// A drop. `next`: 0 = last, -1 = free.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Drop {
    pub x: i16,
    pub y: i16,
    pub next: i16,
}

pub struct State {
    pub flicker_green: i16,
    pub flicker_blue: i16,
    pub liquid_color: i16,
    pub liquid_points: Table<(i16, i16)>,
    pub drops: Table<Drop>,
    pub liquid_free: i16,
    pub drop_next: i16,
    pub drop_wrapped: bool,
    pub liquid_point_count: i16,
    pub liquid_head: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            flicker_green: exe.get(&at::G_FLICKER_GREEN),
            flicker_blue: exe.get(&at::G_FLICKER_BLUE),
            liquid_color: 0,
            liquid_points: Table::new(20),
            drops: Table::new(101),
            liquid_free: 0,
            drop_next: 0,
            drop_wrapped: false,
            liquid_point_count: 0,
            liquid_head: 0,
        }
    }
}

/// `liquid_alloc_drop` (36e6:000b): a free drop. The first round just takes the next number; after that it looks for one.
fn liquid_alloc_drop(g: &mut Game) -> Option<i16> {
    let l = &mut g.liquid;
    if l.liquid_free == 0 {
        return None;
    }
    let after = |d: i16| if d + 1 >= DROPS { 1 } else { d + 1 };
    if l.drop_wrapped {
        while l.drops[l.drop_next].next != FREE {
            l.drop_next = after(l.drop_next);
        }
        l.liquid_free -= 1;
        return Some(l.drop_next);
    }
    let d = l.drop_next;
    l.drop_next = after(d);
    l.drop_wrapped = l.drop_next == 1;
    l.liquid_free -= 1;
    Some(d)
}

/// `liquid_add_drop` (36e6:007a): `true` if there is no free drop
fn liquid_add_drop(g: &mut Game, x: i16, y: i16) -> bool {
    let Some(d) = liquid_alloc_drop(g) else { return true };
    let l = &mut g.liquid;
    (l.drops[d].x, l.drops[d].y) = (x, y);
    if l.liquid_head == 0 || liquid_comes_before(&l.drops, d, l.liquid_head) {
        l.drops[d].next = l.liquid_head;
        l.liquid_head = d;
        return false;
    }
    let mut q = l.liquid_head;
    while l.drops[q].next != 0 {
        let next = l.drops[q].next;
        if next == q {
            return true;
        }
        if liquid_comes_before(&l.drops, d, next) {
            break;
        }
        q = next;
    }
    l.drops[d].next = l.drops[q].next;
    l.drops[q].next = d;
    false
}

/// `napalm_flicker` (36e6:013e)
fn napalm_flicker(g: &mut Game) {
    g.liquid.flicker_green += g.random.random_below(18) + 2;
    if g.liquid.flicker_green >= 40 {
        g.liquid.flicker_green -= 40;
    }
    g.liquid.flicker_blue += g.random.random_below(8) + 2;
    if g.liquid.flicker_blue >= 10 {
        g.liquid.flicker_blue -= 10;
    }
    set_vga_color(g, g.liquid.liquid_color, 63, g.liquid.flicker_green + 10, g.liquid.flicker_blue + 10);
}

/// The part of the screen that has changed
struct Area {
    x1: i16,
    y1: i16,
    x2: i16,
    y2: i16,
}

impl Area {
    fn include(&mut self, x1: i16, y1: i16, x2: i16, y2: i16) {
        self.x1 = self.x1.min(x1);
        self.y1 = self.y1.min(y1);
        self.x2 = self.x2.max(x2);
        self.y2 = self.y2.max(y2);
    }
}

/// `napalm_hit` (36e6:01a0)
pub fn napalm_hit(g: &mut Game, hit_x: i16, _hit_y: i16) {
    // C: `size`, negative for Liquid Dirt
    let size = g.weapon_radius();
    if size < 0 {
        g.liquid.liquid_color = LIQUID_DIRT;
    } else {
        g.liquid.liquid_color = NAPALM;
        set_vga_color(g, NAPALM, 60, 20, 20);
    }
    let size = size.abs().min(20);
    if !g.in_columns(hit_x) {
        return;
    }
    if g.game.impact_x == 0 {
        let me = &g[g.game.current_player];
        (g.game.impact_x, g.game.impact_y) = (me.barrel_x, me.barrel_y);
    }
    let (x, y) = (g.game.impact_x, g.game.impact_y);
    let mut area = Area { x1: x, y1: y, x2: x, y2: y };
    let l = &mut g.liquid;
    l.liquid_free = 99;
    l.drop_next = 2;
    l.drop_wrapped = false;
    l.liquid_head = 1;
    l.liquid_points[0] = (x, y);
    l.drops[1] = Drop { x, y, next: 0 };
    draw_drop(g, x, y);
    g.liquid.liquid_point_count = 1;
    flow(g, size, &mut area);
    if g.liquid.liquid_color == NAPALM {
        burn(g, size, area);
    }
}

fn draw_drop(g: &mut Game, x: i16, y: i16) {
    if g.liquid.liquid_color == LIQUID_DIRT {
        draw_dirt_pixel(g, x, y);
    } else {
        g.put_pixel(x, y, g.liquid.liquid_color);
    }
}

/// The liquid grows until it has `size` points, or no place, or no drops any more.
fn flow(g: &mut Game, size: i16, area: &mut Area) {
    let mut full = false;
    let mut steps = 0;
    let mut count = 0;
    while g.liquid.liquid_point_count < size && !full {
        steps += 1;
        full = steps > 1000;
        // `liquid_first_drop` (36e6:0757)
        let d = g.liquid.liquid_head;
        if d == 0 {
            break;
        }
        let Drop { x, y, .. } = g.liquid.drops[d];
        if let Some((new_x, new_y)) = next_drop(g, x, y) {
            draw_drop(g, new_x, new_y);
            area.include(new_x, new_y, new_x, new_y);
            // after 1000 steps it still goes on while there are drops
            full = liquid_add_drop(g, new_x, new_y);
            count += 1;
            if count >= 20 {
                count = 0;
                let l = &mut g.liquid;
                l.liquid_points[l.liquid_point_count] = (new_x, new_y);
                l.liquid_point_count += 1;
            }
        }
        if count & 1 != 0 && g.liquid.liquid_color != LIQUID_DIRT {
            napalm_flicker(g);
        }
        if liquid_flow_dir(g, x, y) == Flow::Nowhere {
            let above = g.get_pixel(x, y - 1);
            if y <= g.gfxvars.field_top || above < 0x69 || above == g.liquid.liquid_color {
                let l = &mut g.liquid;
                let next = l.drops[d].next;
                if l.liquid_head == d {
                    l.liquid_head = next;
                } else {
                    let head = l.liquid_head;
                    l.drops[head].next = next;
                }
                l.drops[d].next = FREE;
                l.liquid_free += 1;
            }
        }
    }
}

/// Where the liquid goes on from a drop; up if it can go nowhere else
fn next_drop(g: &mut Game, x: i16, y: i16) -> Option<(i16, i16)> {
    let place = match liquid_flow_dir(g, x, y) {
        Flow::Nowhere => {
            let above = g.get_pixel(x, y - 1);
            let free = y > g.gfxvars.field_top && above != g.liquid.liquid_color && above >= 0x69;
            return (free && x != 0).then_some((x, y - 1));
        }
        Flow::Down => (x, y + 1),
        Flow::Left => (edge(g, x - 1), y),
        Flow::Right => (edge(g, x + 1), y),
    };
    (place.0 != 0).then_some(place)
}

fn edge(g: &Game, x: i16) -> i16 {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    match x {
        _ if g.in_columns(x) => x,
        _ if (x < left) != g.game.walls_wrap => left,
        _ => right,
    }
}

/// Napalm burns: a flame and damage at each point, and then everything becomes sky.
fn burn(g: &mut Game, size: i16, mut area: Area) {
    set_flame_palette(g);
    let (range, strongest) = if size > 15 { (40.0, 50.0) } else { (25.0, 30.0) };
    for i in 0..g.liquid.liquid_point_count {
        let (x, y) = g.liquid.liquid_points[i];
        draw_flame(g, x, y);
        area.include(x - 45, y - 30, x + 45, y + 20);
        palette_rotate(g, FLAME, FLAME_COLORS);
        kb_poll_scan(g);
        click(g);
        for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
            if !g[p].alive {
                continue;
            }
            let distance = distance_to(g, x, y, p);
            if distance < range {
                hit_tank(g, p, (x87(strongest) - x87(distance)).trunc_to_i16(), true);
            }
        }
    }
    flicker(g);
    for y in area.y1..=area.y2 {
        // the original also works out where a column is behind a wall that wraps, but does not use it
        for x in area.x1..=area.x2 {
            if g.get_pixel(x, y) >= FLAME {
                draw_sky_pixel(g, x, y);
            }
        }
    }
    mark_dirt_columns(g, area.x1, area.x2);
    settle_dirt(g);
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Flow {
    Down,
    Left,
    Right,
    Nowhere,
}

/// `liquid_flow_dir` (36e6:076c): if both sides are free, the wind decides
fn liquid_flow_dir(g: &mut Game, x: i16, y: i16) -> Flow {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let liquid = g.liquid.liquid_color;
    let free = |c: i16| c != liquid && c >= 0x69;
    if y < g.gfxvars.field_bottom && free(g.get_pixel(x, y + 1)) {
        return Flow::Down;
    }
    let wrap = g.game.walls_wrap;
    let left_x = if wrap && x - 1 < left { right } else { x - 1 };
    let to_left = free(g.get_pixel(left_x, y)) && left_x >= left;
    let right_x = if wrap && x + 1 > right { left } else { x + 1 };
    let to_right = free(g.get_pixel(right_x, y)) && right_x <= right;
    match (to_left, to_right) {
        (true, true) if g.game.wind <= 0 => Flow::Left,
        (true, false) => Flow::Left,
        (_, true) => Flow::Right,
        (false, false) => Flow::Nowhere,
    }
}

/// `liquid_compare_drops` (36e6:0861): lower on the screen first, then smaller x
fn liquid_comes_before(drops: &Table<Drop>, a: i16, b: i16) -> bool {
    let key = |d: i16| (Reverse(drops[d].y), drops[d].x);
    key(a) < key(b)
}
