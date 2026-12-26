//! Meteors of the starry sky (`meteor.cpp`, segment 3581).

use crate::dirtcolumns::mark_dirt_radius;
use crate::disc::walk_disc;
use crate::exe::Exe;
use crate::palette::{palette_buffer_set, palette_write};
use crate::pixellist::clear_pixel_list;
use crate::platform::num::low_word;
use crate::player::PlayerId;
use crate::projectiles::settle_after_shot;
use crate::sky::draw_sky_pixel;
use crate::state::Game;
use crate::table::Table;
use crate::tankicon::Pixel;
use crate::tracer::missile_hit;

const TAIL: i16 = 15;

pub struct State {
    /// the last places, used in a circle; x = 0 is none
    pub meteor_tail: Table<(i16, i16)>,
    pub meteor_phase: i16,
    pub meteor_color: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { meteor_tail: Table::new(15), meteor_phase: 0, meteor_color: 0 }
    }

    /// The oldest place becomes this one.
    fn next_tail(&mut self, place: Option<(i16, i16)>) -> (i16, i16) {
        let old = self.meteor_tail[self.meteor_phase];
        if let Some(place) = place {
            self.meteor_tail[self.meteor_phase] = place;
        }
        self.meteor_phase = (self.meteor_phase + 1) % TAIL;
        old
    }
}

/// `meteor_strike` (3581:000f): from the upper edge to a random place, in a curve
pub fn meteor_strike(g: &mut Game) {
    let c = &g.gfxvars;
    let (left, right, top, bottom) = (c.field_left, c.field_right, c.field_top, c.field_bottom);
    let x1 = g.random.random_below(right - left) + left;
    let y1 = top + 1;
    let x2 = g.random.random_below(right - left) + left;
    let y2 = g.random.random_below(bottom - top - 20) + top + 20;
    let color = 0xdc;
    g.meteor.meteor_color = color;
    palette_buffer_set(g, 0, 63, 63, 63);
    palette_write(g, color, 1);
    g.meteor.meteor_tail.fill((0, 0));
    g.meteor.meteor_phase = 0;
    meteor_fly(g, x1, y1, x2, y2, (x1 + x2) >> 1, ((y1 + y2) >> 1) - 10);
}

/// 16.16 fixed point; C: a `union`
fn fixed(v: i16) -> i32 {
    i32::from(v) << 16
}

fn whole(v: i32) -> i16 {
    low_word((v >> 16).into())
}

/// `meteor_fly` (3581:00d4): a curved path (circle arithmetic in fixed point) with a 15 pixel tail and a rising
/// tone, until it hits something.
pub fn meteor_fly(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, mx: i16, my: i16) {
    let (mut vx, mut vy) = (fixed(mx - x2), fixed(my - y2));
    let (mut wx, mut wy) = (fixed(mx - x1), fixed(my - y1));
    let (cx, cy) = (fixed(x1) - vx, fixed(y1) - vy);
    let length = whole(vx.abs() + wx.abs()) + whole(vy.abs() + wy.abs());
    let (mut limit, mut shift) = (804, 10);
    while limit > length {
        limit /= 2;
        shift -= 1;
    }
    let mut tone = 1000;
    let mut last = (-1, -1);
    let sound = g.gfxvars.cfg_sound;
    for _ in 0..=102_944_i32 << shift >> 16 {
        if sound {
            g.machine.sound(tone);
            tone = (tone + 150).min(20000);
        }
        g.delay(1);
        let (x, y) = (whole(cx + vx), whole(cy + vy));
        if (x, y) != last {
            let color = g.get_pixel(x, y);
            let c = &g.gfxvars;
            if color < 0x69 || y <= c.field_top || y > c.field_bottom || x <= c.field_left || x >= c.field_right {
                if sound {
                    g.machine.nosound();
                }
                meteor_erase_tail(g);
                if g.get_pixel(x, y) < 0x69 {
                    meteor_hit(g, x, y);
                }
                return;
            }
            g.put_pixel(x, y, g.meteor.meteor_color);
            let (old_x, old_y) = g.meteor.next_tail(Some((x, y)));
            if old_x != 0 {
                draw_sky_pixel(g, old_x, old_y);
            }
        }
        last = (x, y);
        wx -= vx >> shift;
        wy -= vy >> shift;
        vx += wx >> shift;
        vy += wy >> shift;
    }
    if sound {
        g.machine.nosound();
    }
    meteor_erase_tail(g);
}

/// `meteor_crater_pixel` (3581:0359): takes up to 400 pixels of dirt; the others vanish at once.
fn meteor_crater_pixel(g: &mut Game, (cx, cy): (i16, i16), pixels: &mut Vec<Pixel>, x: i16, y: i16) {
    if g.get_pixel(x, y) == 0x50 {
        if pixels.len() < 400 {
            pixels.push(Pixel { x: x - cx, y: y - cy, color: 0x50 });
        } else {
            draw_sky_pixel(g, x, y);
        }
    }
}

/// `meteor_hit` (3581:03f1): like a Baby Nuke on a tank, else a small crater.
pub fn meteor_hit(g: &mut Game, x: i16, y: i16) {
    mark_dirt_radius(g, x, 10);
    let c = g.get_pixel(x, y);
    if c < 0x50 {
        g.game.hit_player = Some(PlayerId::new(c / 8));
        if c % 8 == 5 {
            g.game.hit_was_shield = true;
        }
        g.game.current_weapon = 2;
        missile_hit(g, x, y);
        settle_after_shot(g);
        return;
    }
    let mut pixels = Vec::new();
    walk_disc(g, x, y, 10, |g, px, py| meteor_crater_pixel(g, (x, y), &mut pixels, px, py));
    // C: scatter_pixels, which only clears the pixels here
    clear_pixel_list(g, x, y, &pixels);
    settle_after_shot(g);
}

/// `meteor_erase_tail` (3581:04ec)
pub fn meteor_erase_tail(g: &mut Game) {
    for _ in 0..TAIL {
        let (x, y) = g.meteor.next_tail(None);
        if x != 0 {
            draw_sky_pixel(g, x, y);
        }
    }
}

