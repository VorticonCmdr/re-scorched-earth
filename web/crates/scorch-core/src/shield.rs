//! Shields (`shield.cpp`, segment 4191).

use crate::award::award_damage;
use crate::choices::PlayMode;
use crate::controlpanel::control_panel_draw_shield_bar;
use crate::dbgprintf::debug_printf;
use crate::dirtcolumns::mark_dirt_radius;
use crate::drawtank::{draw_shield, walk_shield_rings};
use crate::exe::Exe;
use crate::exe::addresses::shield as at;
use crate::firewall::assert_failed;
use crate::platform::printf::format;
use crate::player::PlayerId;
use crate::simround::status_draw_shield_bar;
use crate::sky::{draw_sky_pixel, set_shadow_color};
use crate::speaker::beep;
use crate::state::Game;
use crate::statshld::status_draw_shield;
use crate::table::Table;
use crate::vgacolor::set_vga_color;

/// `Shield` in `player.h`
#[derive(Clone, Copy, Debug, Default)]
pub struct Shield {
    pub kind: i16,
    /// when new
    pub energy: i16,
    pub radius: i16,
    pub red: i16,
    pub green: i16,
    pub blue: i16,
    /// 2 and 4 = magnetic
    pub flags: i16,
    /// < 0 = no inventory item
    pub item: i16,
}

impl Shield {
    fn table(exe: &'static Exe) -> Table<Self> {
        let read = |r: &[u8; 16]| {
            let [kind, energy, radius, red, green, blue, flags, item] =
                std::array::from_fn(|i| i16::from_le_bytes([r[2 * i], r[2 * i + 1]]));
            Self { kind, energy, radius, red, green, blue, flags, item }
        };
        Table::from(exe.raw(&at::G_SHIELD_TYPES).as_chunks().0.iter().map(read).collect::<Vec<_>>())
    }
}

/// Corners of a rectangle on the screen.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Rect {
    pub x1: i16,
    pub y1: i16,
    pub x2: i16,
    pub y2: i16,
}

pub struct State {
    pub shield_types: Table<Shield>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { shield_types: Shield::table(exe) }
    }
}

/// `has_magnetic_shield` (4191:0004)
#[must_use]
pub fn has_magnetic_shield(g: &Game, p: PlayerId) -> i16 {
    if g[p].shield_energy > 0 { shield_of(g, p).flags & 6 } else { 0 }
}

/// C: `*p->shield`
fn shield_of(g: &Game, p: PlayerId) -> Shield {
    g.shield.shield_types[g[p].shield]
}

/// Only while all play at the same time
fn update_shield_bar(g: &mut Game, p: PlayerId) {
    if g.game.cfg_play_mode == PlayMode::Simultaneous && g.game.cfg_status_bar {
        status_draw_shield_bar(g, p);
    }
}

/// `shield_absorb` (4191:0034): returns the damage that gets through
pub fn shield_absorb(g: &mut Game, p: PlayerId, damage: i16) -> i16 {
    let energy = g[p].shield_energy;
    if energy == 0 || damage == 0 {
        return damage;
    }
    let shooter = g.game.current_player;
    let s = shield_of(g, p);
    let color = g[p].color + 5;
    let mut rest = 0;
    if energy > damage {
        let left = energy - damage;
        g[p].shield_energy = left;
        let part = |c: i16| left * c / s.energy;
        set_shadow_color(g, color, part(s.red), part(s.green), part(s.blue), true);
        award_damage(g, shooter, p, damage.into(), 1);
    } else {
        rest = damage - energy;
        award_damage(g, shooter, p, energy.into(), 1);
        set_shadow_color(g, color, s.red, s.green, s.blue, true);
        for (i, freq) in (0..=50).zip((1000..=6000).rev().step_by(100)) {
            beep(g, freq, 20);
            let part = |c: i16| c * (60 - i) / 60;
            set_vga_color(g, color, part(s.red), part(s.green), part(s.blue));
        }
        beep(g, 1000, 10);
        draw_shield(g, p, true);
        g[p].shield_energy = 0;
        mark_dirt_radius(g, g[p].x, s.radius);
    }
    update_shield_bar(g, p);
    rest
}

/// `shield_recharge` (4191:0262)
pub fn shield_recharge(g: &mut Game, p: PlayerId, amount: i16) {
    if g[p].shield_energy == 0 || amount <= 0 {
        return;
    }
    let full = shield_of(g, p).energy;
    let energy = (g[p].shield_energy + amount).min(full);
    g[p].shield_energy = energy;
    let (grey, blue) = (energy * 46 / full, energy * 63 / full);
    set_shadow_color(g, g[p].color + 5, grey, grey, blue, true);
    update_shield_bar(g, p);
}

/// In the field and not in `skip`
fn may_draw(g: &Game, x: i16, y: i16, skip: Option<Rect>) -> bool {
    let c = &g.gfxvars;
    (c.field_left..=c.field_right).contains(&x)
        && (c.field_top..=c.field_bottom).contains(&y)
        && !skip.is_some_and(|r| (r.x1..=r.x2).contains(&x) && (r.y1..=r.y2).contains(&y))
}

/// `shield_draw_pixel` (4191:0339): walk_shield_rings callback; not over dirt
fn shield_draw_pixel(g: &mut Game, x: i16, y: i16, color: i16, skip: Option<Rect>) {
    if may_draw(g, x, y, skip) && !Game::is_dirt(g.get_pixel(x, y)) {
        g.put_pixel(x, y, color);
    }
}

/// `shield_erase_pixel` (4191:03d4): walk_shield_rings callback
fn shield_erase_pixel(g: &mut Game, x: i16, y: i16, color: i16, skip: Option<Rect>) {
    if may_draw(g, x, y, skip) && g.get_pixel(x, y) == color {
        draw_sky_pixel(g, x, y);
    }
}

/// `shield_activate` (4191:0455): use one from the inventory and fade it in. `skip`: leave this area alone.
pub fn shield_activate(g: &mut Game, p: PlayerId, kind: i16, skip: Option<Rect>) {
    if skip.is_some() && p != g.game.current_player {
        assert_failed(g, &at::LIT_01, 140);
    }
    let color = g[p].color + 5;
    let s = g.shield.shield_types[kind];
    if s.item >= 0 {
        if g[p].inventory[s.item] < 1 {
            return;
        }
        g[p].inventory[s.item] -= 1;
        let text = format(g.exe.text(&at::LIT_02), &[(&g[p].name).into(), g.items.weapons[s.item].name.into()]);
        debug_printf(g, &text);
    }
    if g[p].shield_energy > 0 && g[p].shield != kind {
        walk_shield_rings(g, p, |g, x, y| shield_erase_pixel(g, x, y, color, skip));
        control_panel_draw_shield_bar(g, 0);
        g[p].shield_energy = 0;
    }
    g[p].shield = kind;
    if s.item >= 0 {
        g[p].shield_energy = s.energy;
        set_vga_color(g, color, 0, 0, 0);
        walk_shield_rings(g, p, |g, x, y| shield_draw_pixel(g, x, y, color, skip));
        for (i, freq) in (0..=50).zip((1000..).step_by(100)) {
            control_panel_draw_shield_bar(g, i * 2);
            beep(g, freq, 20);
            let level = i * 63 / 50;
            let part = |c: i16| c * level / 63;
            set_vga_color(g, color, part(s.red), part(s.green), part(s.blue));
        }
    }
    if !g.game.auto_defense_panel && g.game.cfg_status_bar {
        status_draw_shield(g, p);
    }
}

/// `shield_prepare_dirt_fall` (4191:06ca): give the lower half of the shield its own colour, so that falling dirt
/// can tell it from the upper half. `shield_recolor_pixel` (4191:068c) is the function for each pixel.
pub fn shield_prepare_dirt_fall(g: &mut Game, p: PlayerId) {
    let energy = g[p].shield_energy;
    if energy == 0 {
        return;
    }
    let s = shield_of(g, p);
    let (top, from, to) = (g[p].y, g[p].color + 5, g[p].index + 200);
    let part = |c: i16| energy * c / s.energy;
    set_vga_color(g, to, part(s.red), part(s.green), part(s.blue));
    walk_shield_rings(g, p, |g, x, y| {
        if y > top && g.get_pixel(x, y) == from {
            g.put_pixel(x, y, to);
        }
    });
}

/// `is_shield_item` (4191:079c)
#[must_use]
pub fn is_shield_item(g: &Game, item: i16) -> bool {
    (g.game.item_mag_deflector..=g.game.item_super_mag).contains(&item)
}
