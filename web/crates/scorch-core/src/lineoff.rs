//! The Shooter, and the check of a straight line (`lineoff.cpp`, segment 420d).

use crate::aisolve::solve_power;
use crate::computer::{SHOOTER, TOSSER, after_shot_as_method, ai_pick_weapon, full_power};
use crate::exe::Exe;
use crate::guidance::KeepAngle;
use crate::platform::x87::{X87, x87};
use crate::player::{PlayerId, Target};
use crate::state::Game;
use crate::table::Table;
use crate::tosser::tosser_aim;
use crate::walkline::{Walk, walk_line};

pub struct State {
    pub shooter_has_clear_line: bool,
    pub line_is_clear: bool,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { shooter_has_clear_line: false, line_is_clear: false }
    }
}

/// `line_of_fire_step` (420d:0004): one pixel of the line; dirt ends it.
fn line_of_fire_step(g: &mut Game, x: i16, y: i16) -> Walk {
    if Game::is_dirt(g.get_pixel(x, y)) {
        g.lineoff.line_is_clear = false;
        return Walk::Stop;
    }
    Walk::On
}

/// `line_of_fire_clear` (420d:0049): is there no dirt on the straight line?
pub fn line_of_fire_clear(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> bool {
    g.lineoff.line_is_clear = true;
    walk_line(x1, y1, x2, y2, |x, y| line_of_fire_step(g, x, y));
    g.lineoff.line_is_clear
}

/// `shooter_aim` reads places of its list `clear` that it has not set, so the original finds what earlier calls left on the
/// stack. That is seldom a 0: never in 12 whole games (3456 cases), but in 6 of 19 cases with ten players in simultaneous
/// mode. The port cannot know it, so such a place always says "clear". Where it was a 0, the original may choose another
/// enemy.
const UNSET: bool = true;

/// `shooter_aim` (420d:007e): the nearest enemy that is not below, preferably one with a clear line. Without any, this
/// is a Tosser.
pub fn shooter_aim(g: &mut Game, p: PlayerId) {
    let mut enemies = Vec::new();
    let mut clear = Table::from(vec![UNSET; 10]);
    for i in 0..g.game.cfg_maxplayers {
        let (me, enemy) = (&g[p], &g.game.players[i]);
        if enemy.alive && enemy.y <= me.y && me.not_a_target[i] == 0 {
            enemies.push(PlayerId::new(i));
            let dir = if me.x < enemy.x { 1 } else { -1 };
            let (x, y, enemy_x, enemy_y) = (me.x + me.turret_dx * dir, me.y + me.turret_dy, enemy.x, enemy.y);
            clear[i] = line_of_fire_clear(g, x, y, enemy_x, enemy_y - 1);
        }
    }
    let any_clear = enemies.iter().any(|e| clear[e.index()]);
    g.lineoff.shooter_has_clear_line = any_clear;
    let Some(&(mut target)) = enemies.first() else {
        g[p].ai_method = Some(TOSSER);
        tosser_aim(g, p);
        return;
    };
    if g[p].ai_method != Some(SHOOTER) {
        g[p].ai_method = None;
    }
    let mut best = 10000;
    // Here the original takes the wrong one from `clear`: that of player `i`, not of enemy `i` of the list.
    for (i, enemy) in (0..).zip(enemies) {
        let d = (g[enemy].x - g[p].x).abs();
        if (clear[i] || !any_clear) && d < best {
            (best, target) = (d, enemy);
        }
    }
    g[p].target = Some(Target::Player(target));
    g[p].aim_power = full_power(g, p);
    let (x, y) = (g[target].x, g[target].y);
    let dy = g[p].y - y + 2;
    g[p].aim_angle = (X87::atan2(dy.into(), (x - g[p].x).into()) * x87(57.29577951)).trunc_to_i16();
    // The power found here only shows that the angle is possible: the shot has full power. With a power of exactly 0
    // the original tries the same angle forever; here that is enough.
    loop {
        let power = solve_power(g, p, x, y, KeepAngle::Yes).unwrap_or(-1);
        let angle = &mut g[p].aim_angle;
        if power < 0 {
            *angle += if *angle < 90 { 1 } else { -1 };
        }
        if *angle == 90 {
            let slot = g[target].index;
            g[p].not_a_target[slot] = 1;
            return shooter_aim(g, p);
        }
        if power >= 0 {
            break;
        }
    }
    ai_pick_weapon(g, p);
}

/// `shooter_after_shot` (420d:0380)
pub fn shooter_after_shot(g: &mut Game, p: PlayerId) {
    if g[p].ai_method != Some(SHOOTER) {
        after_shot_as_method(g, p);
    }
}
