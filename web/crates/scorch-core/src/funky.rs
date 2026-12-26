//! Funky Bomb (`funky.c`, segment 2dce).

use crate::dirtcolumns::mark_dirt_radius;
use crate::disc::{draw_disc_ring, walk_disc};
use crate::drawtank::hit_tank;
use crate::exe::Exe;
use crate::exe::addresses::funky as at;
use crate::initgfx::set_draw_color;
use crate::palette::{palette_buffer_set, palette_rotate};
use crate::platform::num::{low_word, unsigned};
use crate::platform::x87::x87;
use crate::player::next_player;
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::table::Table;
use crate::tracer::{BABY_NUKE, blast_damage, direct_hit, distance_to, explode};
use crate::vgacolor::set_vga_color;

/// 5 colours, each with 6 shades up and 6 down
const FUNKY: i16 = 0xaa;
const FUNKY_COLORS: i16 = 60;
const TRAIL: i16 = 0xfe;
const SKY: i16 = 0x78;

pub struct State {
    /// where each trail has stopped, (0, 0) if it has reached its target
    pub funky_ends: Table<(i16, i16)>,
    pub funky_index: i16,
    pub funky_erasing: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { funky_ends: Table::new(10), funky_index: 0, funky_erasing: false }
    }
}

/// `funky_bomb_hit` (2dce:0000)
pub fn funky_bomb_hit(g: &mut Game, x: i16, y: i16) {
    let spread = g.weapon_radius();
    if direct_hit(g) {
        funky_explode(g, x, y, spread);
    }
}

/// `funky_side_blast` (2dce:008b): rings of the 12 colours from `color`, then damage
fn funky_side_blast(g: &mut Game, (x, y): (i16, i16), color: i16, r: i16) {
    let color = color + 6;
    for i in 0..r {
        let c = color - i * 6 / r;
        draw_disc_ring(g, x, y, i, c + 1, color + 2, c);
        if g.gfxvars.cfg_sound {
            let tone = g.random.random_below(3000);
            g.machine.sound(unsigned(tone));
        }
    }
    mark_dirt_radius(g, x, r);
    let mut cursor = 0;
    while let Some(p) = next_player(g, &mut cursor) {
        if !g[p].alive {
            continue;
        }
        let distance = distance_to(g, x, y, p);
        if let Some(damage) = blast_damage(r, distance) {
            hit_tank(g, p, damage, true);
        }
    }
    g.end_of_noise();
}

fn set_funky_palette(g: &mut Game) {
    let mut n = 0;
    for [red, green, blue] in g.exe.ints(&at::G_FUNKY_COLORS).as_chunks().0.iter().take(5) {
        for shade in (0..=5).chain((0..=5).rev()) {
            palette_buffer_set(g, n, red * shade / 5, green * shade / 5, blue * shade / 5);
            n += 1;
        }
    }
    palette_rotate(g, FUNKY, FUNKY_COLORS);
}

/// One trail of `funky_explode`
#[derive(Clone, Copy, Default)]
struct Branch {
    target: (i16, i16),
    radius: i16,
}

/// Where the branch ends: something in its way, or the target
fn end_of_branch(g: &Game, i: i16, branch: Branch) -> (i16, i16) {
    let end = g.funky.funky_ends[i];
    if end.1 == 0 { branch.target } else { end }
}

/// `funky_explode` (2dce:01b4): 5 to 10 side blasts on the ground, spread around the impact (-1: anywhere) and joined to it by
/// trails; then the blast of a Baby Nuke.
pub fn funky_explode(g: &mut Game, x: i16, y: i16, spread: i16) {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let count = g.random.random_below(6) + 5;
    set_vga_color(g, TRAIL, 30, 30, 63);
    let mut branches = Table::<Branch>::new(10);
    for i in 0..count {
        let target_x = if spread == -1 {
            g.random.random_below(right - left) + left
        } else {
            (g.random.random_below(spread * 2) - spread + x).max(left).min(right)
        };
        branches[i].target = (target_x, g.gfxvars.field_bottom);
        g.funky.funky_ends[i] = (0, 0);
    }
    g.funky.funky_erasing = false;
    set_funky_palette(g);
    funky_side_blast(g, (x, y), FUNKY, 20);
    for i in 0..count {
        set_draw_color(g, TRAIL);
        g.funky.funky_index = i;
        funky_bomb_trail(g, (x, y), branches[i].target);
        let size = g.random.random_below(10) + 15;
        branches[i].radius = (x87(size) * x87(g.game.explosion_scale)).trunc_to_i16();
        let end = end_of_branch(g, i, branches[i]);
        funky_side_blast(g, end, i % 5 * 12 + FUNKY, branches[i].radius);
    }
    for _ in 0..80 {
        palette_rotate(g, FUNKY, FUNKY_COLORS);
        g.delay(8);
    }
    set_draw_color(g, SKY);
    g.funky.funky_erasing = true;
    for i in 0..count {
        g.funky.funky_index = i;
        funky_bomb_trail(g, (x, y), branches[i].target);
        palette_rotate(g, FUNKY, FUNKY_COLORS);
    }
    for i in 0..count {
        let end = end_of_branch(g, i, branches[i]);
        walk_disc(g, end.0, end.1, branches[i].radius, draw_sky_pixel);
    }
    let radius = g.items.weapons[BABY_NUKE].scaled_radius;
    explode(g, x, y, radius, true);
}

/// `funky_bomb_trail` (2dce:05df): the curve of `meteor_fly` in the draw colour, up to the top of the field in the middle.
/// Remembers where it has hit something.
fn funky_bomb_trail(g: &mut Game, from: (i16, i16), to: (i16, i16)) {
    // 16.16
    let fixed = |v: i16| i32::from(v) << 16;
    let whole = |v: i32| low_word((v >> 16).into());
    let i = g.funky.funky_index;
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let (top, bottom) = (g.gfxvars.field_top, g.gfxvars.field_bottom);
    let middle = ((to.0 + from.0) >> 1, top);
    let (mut vx, mut vy) = (fixed(middle.0 - to.0), fixed(middle.1 - to.1));
    let (mut wx, mut wy) = (fixed(middle.0 - from.0), fixed(middle.1 - from.1));
    let (cx, cy) = (fixed(from.0) - vx, fixed(from.1) - vy);
    let length = whole(vx.abs() + wx.abs()) + whole(vy.abs() + wy.abs());
    let (mut limit, mut shift) = (804, 10);
    while limit > length {
        limit /= 2;
        shift -= 1;
    }
    let mut tone = 1000_u16;
    let mut last = (-1, -1);
    for _ in 0..=(102_944_i32 << shift) >> 16 {
        if !g.funky.funky_erasing && g.gfxvars.cfg_sound {
            g.machine.sound(tone);
            // a long trail goes round through all tones
            tone = tone.wrapping_add(200);
        }
        let (x, y) = (whole(cx + vx), whole(cy + vy));
        if (x, y) != last {
            let c = g.get_pixel(x, y);
            if c < 0x69 || y <= top || y > bottom || x <= left || x >= right {
                g.funky.funky_ends[i] = (x, y.min(bottom));
                return;
            }
            if g.funky.funky_ends[i] == (x, y) {
                return;
            }
            g.put_sky_or(x, y, g.gfxvars.draw_color);
        }
        last = (x, y);
        wx -= vx >> shift;
        wy -= vy >> shift;
        vx += wx >> shift;
        vy += wy >> shift;
    }
}
