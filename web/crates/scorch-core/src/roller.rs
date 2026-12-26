//! Rollers (`roller.c`, segment 3fbd).

use crate::choices::Walls;
use crate::exe::Exe;
use crate::exe::addresses::roller as at;
use crate::platform::num::low_word;
use crate::platform::x87::x87;
use crate::player::player_damage;
use crate::projectiles::{Launch, free_projectile, settle_after_shot, spawn_projectile};
use crate::sky::draw_sky_pixel;
use crate::speaker::beep;
use crate::state::Game;
use crate::tracer::explode;

/// The colour of the ball
const BALL: i16 = 0xff;

pub struct State {
    pub step_accum: f64,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { step_accum: exe.get(&at::G_STEP_ACCUM) }
    }
}

/// `roller_hit` (3fbd:0003): on the ground the shot becomes a ball that rolls downhill.
pub fn roller_hit(g: &mut Game, x: i16, y: i16) {
    if !g.in_columns(x) {
        return;
    }
    let radius = g.weapon_radius();
    if let Some(p) = g.game.hit_player.filter(|_| !g.game.hit_was_shield) {
        explode(g, x, y, radius, true);
        let health = low_word(g[p].health.into());
        player_damage(g, p, health, true);
        return;
    }
    let (x, y) = (g.game.impact_x, g.game.impact_y);
    if (x, y) == (0, 0) {
        return explode(g, x, y, radius, true);
    }
    g.put_pixel(x, y, BALL);
    let side_x = roll_direction(g, x, y);
    let launch = Launch {
        owner: g.game.current_player,
        weapon: g.game.current_weapon,
        trigger: false,
        guidance: 0,
        pooled: false,
        x,
        y,
        vx: 10.0,
        vy: 10.0,
    };
    if let Some(i) = spawn_projectile(g, launch) {
        let s = &mut g.projectiles.projectiles[i];
        s.step = Some(roller_step);
        (s.target_x, s.target_y) = (-100, -100);
        s.side_x = side_x;
    }
}

/// The direction of the shot, unless the ground goes down on one side only
fn roll_direction(g: &mut Game, x: i16, mut y: i16) -> i16 {
    let bottom = g.gfxvars.field_bottom;
    let shot_dir = if g.game.shot_vx > 0.0 { 1 } else { -1 };
    while y < bottom && g.get_pixel(x, y + 1) >= 0x69 {
        y += 1;
    }
    if y >= bottom {
        return shot_dir;
    }
    let (right_steps, down_right) = probe(g, x, y, 1);
    let (left_steps, down_left) = probe(g, x, y, -1);
    if left_steps + right_steps > 6 && left_steps > 2 && right_steps > 2 {
        return shot_dir;
    }
    match (down_left, down_right) {
        (true, false) => -1,
        (false, true) => 1,
        (true, true) | (false, false) => shot_dir,
    }
}

/// How far the ball can roll on this height, and whether it can fall there
fn probe(g: &mut Game, x: i16, y: i16, dir: i16) -> (i16, bool) {
    // only the edge in front counts: a shot can come from outside
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let mut steps = 0;
    let mut at = x + dir;
    while (if dir > 0 { at <= right } else { at >= left }) && g.get_pixel(at, y) >= 0x69 {
        if g.get_pixel(at, y + 1) > 0x69 {
            return (steps, true);
        }
        at += dir;
        steps += 1;
    }
    (steps, false)
}

/// The ball ends at the last place that was free.
fn end_of_roll(g: &mut Game, last: (i16, i16), erase: bool, blast: Option<(i16, i16)>) -> bool {
    (g.game.impact_x, g.game.impact_y) = last;
    if erase {
        draw_sky_pixel(g, last.0, last.1);
    }
    if let Some((x, y)) = blast {
        let radius = g.weapon_radius();
        explode(g, x, y, radius, true);
    }
    free_projectile(g, g.game.projectile_index);
    if blast.is_some() {
        settle_after_shot(g);
    }
    false
}

/// `roller_step` (3fbd:027b): always `false`, the ball does not fly
pub fn roller_step(g: &mut Game) -> bool {
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let mut dir = g.shot().side_x;
    let (mut x, mut y) = g.shot().motion.pixel();
    let mut last = (x, y);
    g.roller.step_accum = f64::from(x87(g.roller.step_accum) + x87(g.projectiles.step.time) * x87(50.0));
    while g.roller.step_accum > 1.0 {
        if y < g.gfxvars.field_bottom && g.get_pixel(x, y + 1) >= 0x69 {
            y += 1;
        } else {
            x += dir;
            if !g.in_columns(x) {
                match g.game.wall_type {
                    Walls::None => return end_of_roll(g, last, true, None),
                    Walls::Concrete => return end_of_roll(g, last, true, Some((x, y))),
                    Walls::Wrap => {
                        x = if x < left { right } else { left };
                        if g.get_pixel(x, y) < 0x69 {
                            return end_of_roll(g, last, true, Some((x, y)));
                        }
                    }
                    Walls::Padded | Walls::Rubber | Walls::Spring | Walls::Random | Walls::Erratic => {
                        dir = -dir;
                        x = last.0;
                        g.shot_mut().side_x = dir;
                        beep(g, 1000, 20);
                    }
                }
            }
            if g.get_pixel(x, y) < 0x69 {
                return end_of_roll(g, last, false, Some((x, y)));
            }
        }
        g.put_pixel(x, y, BALL);
        draw_sky_pixel(g, last.0, last.1);
        last = (x, y);
        g.roller.step_accum = f64::from(x87(g.roller.step_accum) - x87(1.0));
    }
    let m = &mut g.shot_mut().motion;
    (m.px, m.py) = (x.into(), y.into());
    false
}
