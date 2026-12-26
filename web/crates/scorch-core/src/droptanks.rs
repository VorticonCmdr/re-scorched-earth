//! Falling tanks (`droptanks.cpp`, segment 2975).

use crate::dirtcolumns::{mark_dirt_radius, settle_dirt};
use crate::drawtank::{draw_barrel_line, draw_tank, hit_tank, update_barrel};
use crate::exe::Exe;
use crate::exe::addresses::droptanks as at;
use crate::exe::addresses::game::G_FALL_DAMAGE_PER_STEP;
use crate::platform::num::{index, int, unsigned};
use crate::platform::x87::x87;
use crate::player::{PlayerId, next_player, player_damage};
use crate::speaker::beep;
use crate::state::Game;
use crate::table::Table;
use crate::vgacolor::set_vga_color;

pub struct State {
    pub fall_ticks: i16,
    pub unsupported: Table<bool>,
    pub has_fallen: Table<bool>,
    pub fall_damage: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            fall_ticks: exe.get(&at::G_FALL_TICKS),
            unsupported: Table::new(10),
            has_fallen: Table::new(10),
            fall_damage: Table::new(10),
        }
    }
}

/// The row below a tank: what is no sky holds it.
struct Ground {
    solid: Table<bool>,
    half_width: i16,
    count: i16,
    /// The last tank in it
    tank: Option<PlayerId>,
}

impl Ground {
    fn below(g: &mut Game, x: i16, y: i16, half_width: i16) -> Self {
        let mut ground =
            Self { solid: Table::new(index(half_width * 2 + 1)), half_width, count: 0, tank: None };
        for i in -half_width..=half_width {
            let c = g.get_pixel(x + i, y + 1);
            if c < 0x69 {
                ground.solid[half_width + i] = true;
                ground.count += 1;
                if c < 0x50 {
                    ground.tank = Some(PlayerId::new(c / 8));
                }
            }
        }
        ground
    }

    /// More than two points hold the tank, or one of the three in the middle.
    fn holds(&self) -> bool {
        self.count > 2 || (-1..=1).any(|i| self.solid[self.half_width + i])
    }

    /// The solid points on the left side
    fn left(&self) -> i16 {
        (0..=self.half_width).map(|i| i16::from(self.solid[i])).sum()
    }

    /// Where a tank slides if the ground touches it at one side only; `None` if it stands on both
    fn slide(&self) -> Option<i16> {
        match (self.count, self.left()) {
            (0, _) => Some(0),
            (_, 0) => Some(-1),
            (2, 1) => None,
            _ => Some(1),
        }
    }
}

/// The tank stays 9 pixels away from the sides.
fn keep_inside(g: &Game, x: i16) -> i16 {
    x.max(g.gfxvars.field_left + 9).min(g.gfxvars.field_right - 9)
}

/// `drop_tanks` (2975:0008): all tanks without ground fall, then the dirt, then tanks again, until all stand.
pub fn drop_tanks(g: &mut Game) {
    let mut any_fell = false;
    g.game.tanks_settling = true;
    let players = (0..g.game.cfg_maxplayers).map(PlayerId::new);
    let old_x: Vec<_> = players
        .map(|p| {
            g.droptanks.has_fallen[p.index()] = false;
            g.droptanks.fall_damage[p.index()] = 0;
            g[p].parachute_open = false;
            g[p].x
        })
        .collect();
    while find_unsupported_tanks(g) > 0 {
        any_fell = true;
        while fall_step(g) == 0 {}
    }
    g.game.tanks_settling = false;
    if !any_fell {
        return;
    }
    let mut cursor = 0;
    while let Some(p) = next_player(g, &mut cursor) {
        let number = g[p].index;
        if !g.droptanks.has_fallen[number] {
            continue;
        }
        if g[p].parachute_open {
            let item = g.game.item_parachute;
            g[p].inventory[item] -= 1;
            no_parachute_left(g, p);
            draw_tank(g, p, false, true);
            g[p].parachute_open = false;
        }
        (g[p].barrel_x, g[p].barrel_y) = (0, 0);
        update_barrel(g, p);
        draw_tank(g, p, true, false);
        mark_dirt_radius(g, old_x[index(number)], 16);
        mark_dirt_radius(g, g[p].x, 16);
    }
    settle_dirt(g);
    drop_tanks(g);
}

/// Without a parachute in the store the player cannot use any; true if that is so.
fn no_parachute_left(g: &mut Game, p: PlayerId) -> bool {
    let item = g.game.item_parachute;
    if g[p].inventory[item] > 0 {
        return false;
    }
    g[p].inventory[item] = 0;
    g[p].parachute_ready = false;
    true
}

/// `predict_fall_damage` (2975:01a6): the damage of the whole fall, as if nothing below moved
pub fn predict_fall_damage(g: &mut Game, p: PlayerId) -> i16 {
    let step = g.exe.get(&G_FALL_DAMAGE_PER_STEP);
    let mut damage = 0;
    let (mut x, mut y) = (g[p].x, g[p].y);
    // the original tests the row of the tank, not of the fall
    while g[p].y != g.gfxvars.field_bottom {
        let ground = Ground::below(g, x, y, g[p].half_width);
        if ground.holds() {
            break;
        }
        let Some(slide) = ground.slide() else { break };
        y += 1;
        x = keep_inside(g, x + slide);
        damage += step;
    }
    damage
}

/// `find_unsupported_tanks` (2975:0318): returns how many tanks have to fall
pub fn find_unsupported_tanks(g: &mut Game) -> i16 {
    let mut total = 0;
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        g.droptanks.unsupported[p.index()] = false;
        if !g[p].alive || g[p].y == g.gfxvars.field_bottom {
            continue;
        }
        let ground = Ground::below(g, g[p].x, g[p].y, g[p].half_width);
        if !ground.holds() && ground.slide().is_some() {
            total += 1;
            g.droptanks.unsupported[p.index()] = true;
        }
    }
    total
}

/// `fall_step` (2975:048c): one pixel for every falling tank; returns how many have landed.
pub fn fall_step(g: &mut Game) -> i16 {
    let step = g.exe.get(&G_FALL_DAMAGE_PER_STEP);
    let on_impact = g.game.cfg_damage_tanks_on_impact;
    // the players that have landed, and the tank below
    let mut landed = Vec::new();
    // the counter wraps after 32767 steps in the original too
    g.droptanks.fall_ticks = g.droptanks.fall_ticks.wrapping_add(1);
    let mut cursor = 0;
    while let Some(p) = next_player(g, &mut cursor) {
        let number = g[p].index;
        if !g.droptanks.unsupported[number] || g[p].parachute_open && g.droptanks.fall_ticks % 2 == 0 {
            continue;
        }
        if g[p].y == g.gfxvars.field_bottom {
            landed.push((p, None));
            continue;
        }
        let ground = Ground::below(g, g[p].x, g[p].y, g[p].half_width);
        let slide = if ground.holds() { None } else { ground.slide() };
        let Some(slide) = slide else {
            landed.push((p, ground.tank));
            continue;
        };
        if ground.count > 0 {
            beep(g, 200, 5);
        }
        draw_tank(g, p, false, true);
        if !g.droptanks.has_fallen[number] {
            start_fall(g, p);
        }
        g[p].y += 1;
        g[p].x += slide;
        if g[p].parachute_open {
            drift(g, p);
        }
        g[p].x = keep_inside(g, g[p].x);
        draw_tank(g, p, false, false);
        if g[p].parachute_open {
            if !on_impact {
                player_damage(g, p, 0, true);
            }
            g.delay(20);
        } else {
            g.droptanks.fall_damage[number] += step;
            if !on_impact {
                player_damage(g, p, step, true);
            }
        }
    }
    if landed.is_empty() {
        if g.game.cfg_falling_delay > 0 {
            g.delay(unsigned(g.game.cfg_falling_delay));
        }
        return 0;
    }
    for &(p, tank) in &landed {
        beep(g, 200, 30);
        let damage = g.droptanks.fall_damage[g[p].index];
        if on_impact {
            player_damage(g, p, damage, true);
        }
        if let Some(tank) = tank {
            let shooter = std::mem::replace(&mut g.game.current_player, p);
            beep(g, 200, 30);
            hit_tank(g, tank, damage + 50, true);
            g.game.current_player = shooter;
            player_damage(g, p, damage / 2 + 10, true);
        }
    }
    int(landed.len())
}

/// The first pixel of a fall: the barrel goes, and the parachute opens if the damage would be over the limit of the player.
fn start_fall(g: &mut Game, p: PlayerId) {
    mark_dirt_radius(g, g[p].x, 16);
    let t = &g[p];
    let (x, y) = (t.facing * t.turret_dx + t.x, t.y + t.turret_dy);
    draw_barrel_line(g, x, y, g[p].barrel_x, g[p].barrel_y, g[p].color + 4, 0x78);
    let number = g[p].index;
    g.droptanks.has_fallen[number] = true;
    if !g[p].parachute_ready || g[p].health <= 0 || no_parachute_left(g, p) {
        return;
    }
    let threshold = g[p].parachute_threshold;
    if threshold == 0 || predict_fall_damage(g, p) > threshold {
        beep(g, 2000, 30);
        set_vga_color(g, g[p].color + 6, 63, 63, 63);
        g[p].parachute_open = true;
    }
}

/// Wind can move a parachute. The original swaps x and y when it looks for free space.
fn drift(g: &mut Game, p: PlayerId) {
    let wind = g.game.wind;
    if wind.abs() <= 10 {
        return;
    }
    let chance = (x87(wind.abs()) * x87(200.0) / x87(200.0)).trunc_to_i16();
    if g.random.random_below(100) < chance {
        let step = wind.signum();
        let side = g[p].x + (g[p].half_width + 1) * step;
        if g.get_pixel(g[p].y, side) >= 0x69 && g.get_pixel(g[p].y - 1, side) >= 0x69 {
            g[p].x += step;
        }
    }
}
