//! Synchronous play: all players aim in turn, then all shots fly together (`syncround.c`, segment 4855).

use crate::choices::Sky;
use crate::choosetarget::{wait_for_no_button, wait_for_no_key};
use crate::computer::computer_turn;
use crate::environment::draw_wind;
use crate::game::{choose_fast_mode, mass_kill_everyone, next_slot, round_is_over};
use crate::keyboard::kb_poll_scan;
use crate::play::{apply_guidance, draw_player_status, fire_weapon, human_turn};
use crate::player::{PlayerId, next_living_player};
use crate::projectiles::{refresh_all_magnets, update_projectiles};
use crate::sky::{draw_sky_pixel, hostile_sky_event};
use crate::state::Game;
use crate::statshld::status_y;
use crate::tankicon::walk_tank_outline;
use crate::vgacolor::set_vga_color;

/// How the first half of a round ended
enum Aiming {
    Done,
    /// the System Menu has ended the round or the game
    Left,
}

/// `play_round_synchronous` (4855:000e). `start` is the player who aims first; it moves on by one with each round of
/// shots.
pub fn play_round_synchronous(g: &mut Game, mut start: i16) {
    g.game.mass_kill = false;
    while !round_is_over(g) {
        kb_poll_scan(g);
        choose_fast_mode(g);
        if g.game.mass_kill {
            mass_kill_everyone(g);
            return;
        }
        if g.game.leave_game != 0 {
            return;
        }
        g.game.turn_active = true;
        let aiming = aim_in_turn(g, start);
        g.game.turn_active = false;
        if matches!(aiming, Aiming::Left) {
            return;
        }
        fire_together(g, start);
        draw_wind(g);
        hostile_sky_event(g, 1);
        start = if start + 1 >= g.game.cfg_maxplayers { 0 } else { start + 1 };
    }
    g.game.current_player = PlayerId::NOBODY;
}

fn aim_in_turn(g: &mut Game, start: i16) -> Aiming {
    let mut i = start;
    for j in 0..g.game.cfg_maxplayers {
        let p = g.game.player_order[i];
        if g[p].alive {
            draw_player_status(g, p);
            if g[p].computer_type > 0 {
                computer_turn(g);
            } else {
                wait_for_no_key(g);
                wait_for_no_button(g);
                human_turn(g);
                apply_guidance(g);
            }
            if g[p].alive {
                tank_outline(g, p, false);
            }
        }
        if g.game.mass_kill {
            for k in 0..=j {
                tank_outline(g, g.game.player_order[k], true);
            }
            mass_kill_everyone(g);
            return Aiming::Left;
        }
        if g.game.leave_game != 0 {
            return Aiming::Left;
        }
        i = next_slot(g, i);
    }
    Aiming::Done
}

fn fire_together(g: &mut Game, start: i16) {
    g.game.dirt_settling = false;
    g.game.current_player = PlayerId::NOBODY;
    let c = &g.gfxvars;
    let (right, bottom, panel) = (c.screen_right - 5, c.field_top - 8, c.color_panel);
    g.fill_rect(5, status_y(g), right, bottom, panel);
    refresh_all_magnets(g);
    let mut cursor = 0;
    while let Some(p) = next_living_player(g, &mut cursor) {
        tank_outline(g, p, true);
    }
    let mut i = start;
    for _ in 0..g.game.cfg_maxplayers {
        let p = g.game.player_order[i];
        if g[p].alive {
            g.game.current_player = p;
            g.game.current_weapon = g[p].weapon;
            fire_weapon(g);
        }
        i = next_slot(g, i);
    }
    while g.projectiles.projectiles_active > 0 {
        update_projectiles(g);
    }
    cursor = 0;
    while let Some(p) = next_living_player(g, &mut cursor) {
        if g[p].computer_type > 0 {
            g.game.current_player = p;
            let kind = &g.computer.ai_types[g[p].computer_type - 1];
            let (aim, after_shot) = (kind.aim, kind.after_shot);
            if let Some(after_shot) = after_shot {
                after_shot(g, p);
            }
            aim(g, p);
        }
    }
}

/// `tank_outline` (4855:0373): draws or removes a white outline; never with the black sky
fn tank_outline(g: &mut Game, p: PlayerId, erase: bool) {
    if g.game.cfg_sky == Sky::Black {
        return;
    }
    if !erase {
        set_vga_color(g, 0xff, 63, 63, 63);
    }
    // tank_outline_draw_pixel (4855:02dd) and tank_outline_erase_pixel (4855:0329)
    walk_tank_outline(g, p, |g, x, y| {
        let c = &g.gfxvars;
        if !(c.field_left..=c.field_right).contains(&x) || !(c.field_top..=c.field_bottom).contains(&y) {
            return;
        }
        let color = g.get_pixel(x, y);
        if erase && color == 0xff {
            draw_sky_pixel(g, x, y);
        } else if !erase && color > 0x69 {
            g.put_pixel(x, y, 0xff);
        }
    });
}
