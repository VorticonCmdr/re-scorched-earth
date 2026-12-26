//! Simultaneous play: everybody aims and fires at the same time (`simround.c`, segment 4249).

use crate::choices::Sky;
use crate::drawtank::current_aim_angle;
use crate::exe::Exe;
use crate::exe::addresses::simround as at;
use crate::game::{choose_fast_mode, mass_kill_everyone, round_is_over};
use crate::keyboard::{kb_assign_key, kb_clear_key_owners, kb_finish_key_owners, kb_set_mode, kb_set_player_keys};
use crate::platform::num::{low_word, signed};
use crate::play::{cycle_weapon, draw_status_simultaneous, fire_weapon, select_weapon};
use crate::player::{PlayerId, Target, player_change_power, player_shield_percent, player_turn_barrel};
use crate::projectiles::{refresh_all_magnets, update_projectiles};
use crate::state::Game;
use crate::statshld::status_y;
use crate::sysmenu::system_menu;
use crate::table::Table;
use crate::timer::timer_ticks;
use crate::vgacolor::set_vga_color;

/// The place for keys that belong to no player
const NOBODYS_KEY: i16 = 10;

/// The held key of each player is `g.keyboard.kb_player_keys` (C: `g_held_keys`).
pub struct State {
    pub simul_computer_turn: i16,
    pub simul_computers: Table<i16>,
    pub simul_computer_count: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            simul_computer_turn: exe.get(&at::G_SIMUL_COMPUTER_TURN),
            simul_computers: Table::new(10),
            simul_computer_count: 0,
        }
    }
}

/// C: `memset(g_held_keys, 0, 0x16)`
fn release_all_keys(g: &mut Game) {
    kb_set_player_keys(g, Some(Table::new(11)));
}

fn held_key(g: &Game, i: i16) -> i16 {
    g.keyboard.kb_player_keys.as_ref().map_or(0, |keys| keys[i])
}

fn release_key(g: &mut Game, i: i16) {
    if let Some(keys) = &mut g.keyboard.kb_player_keys {
        keys[i] = 0;
    }
}

/// The scan codes that a human has chosen
fn player_keys(g: &Game, i: i16) -> [i16; 6] {
    std::array::from_fn(|j| i8::from_le_bytes([g.game.player_keys[i][j]]).into())
}

/// Calls the method of a computer player that chooses target, angle, power and weapon.
fn computer_aim(g: &mut Game, p: PlayerId) {
    let aim = g.computer.ai_types[g[p].computer_type - 1].aim;
    aim(g, p);
}

/// `play_round_simultaneous` (4249:000f). If the System Menu ends the round, the keyboard stays in its special mode, as in
/// the original.
pub fn play_round_simultaneous(g: &mut Game) {
    let mut last = signed(timer_ticks(g));
    kb_clear_key_owners(g);
    for i in 0..g.game.cfg_maxplayers {
        let p = PlayerId::new(i);
        if g[p].computer_type == 0 && g[p].alive {
            for key in player_keys(g, i) {
                kb_assign_key(g, key, i);
            }
        }
    }
    kb_finish_key_owners(g, NOBODYS_KEY);
    let old_mode = kb_set_mode(g, 2);
    release_all_keys(g);
    g.game.mass_kill = false;
    draw_status_simultaneous(g);
    g.simround.simul_computer_count = 0;
    for i in 0..g.game.cfg_maxplayers {
        let p = PlayerId::new(i);
        if g[p].computer_type > 0 {
            let s = &mut g.simround;
            s.simul_computers[s.simul_computer_count] = i;
            s.simul_computer_count += 1;
            g.game.current_player = p;
            computer_aim(g, p);
        }
    }
    let mut counter = 0;
    refresh_all_magnets(g);
    while !round_is_over(g) {
        if g.game.mass_kill {
            mass_kill_everyone(g);
            return;
        }
        if g.game.leave_game != 0 {
            return;
        }
        if held_key(g, NOBODYS_KEY) == 0x3b {
            system_menu(g);
            release_all_keys(g);
            continue;
        }
        if last.wrapping_add(20) <= signed(timer_ticks(g)) {
            last = signed(timer_ticks(g));
            simultaneous_poll_players(g);
        }
        update_projectiles(g);
        let computers = g.simround.simul_computer_count;
        if computers > 0 && g.game.living_players > 1 {
            choose_fast_mode(g);
            if !g.game.fast_mode {
                counter += 1;
            }
            if g.game.fast_mode || 40 / computers < counter {
                counter = 0;
                g.game.dirt_settling = false;
                simultaneous_computer_step(g);
            }
        }
    }
    while g.projectiles.projectiles_active > 0 {
        update_projectiles(g);
    }
    kb_set_player_keys(g, None);
    kb_set_mode(g, old_mode);
}

/// `simultaneous_poll_players` (4249:01ee): what the held keys of the living humans do
fn simultaneous_poll_players(g: &mut Game) {
    for i in 0..g.game.cfg_maxplayers {
        if held_key(g, i) != 0 && g[PlayerId::new(i)].alive {
            for (action, key) in (0..).zip(player_keys(g, i)) {
                if key == held_key(g, i) {
                    g.game.dirt_settling = false;
                    simultaneous_player_action(g, i, action);
                }
            }
        }
    }
}

/// How a tank flashes
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Flash {
    Black,
    White,
    /// the opposite of its colour
    Inverted,
}

/// `flash_player_colour` (4249:0255)
fn flash_player_colour(g: &mut Game, p: PlayerId, flash: Flash) {
    if g.game.cfg_sky == Sky::Black {
        return;
    }
    let (color, red, green, blue) = (g[p].color, g[p].red, g[p].green, g[p].blue);
    match flash {
        Flash::Black => set_vga_color(g, color, 0, 0, 0),
        Flash::White => set_vga_color(g, color, 63, 63, 63),
        Flash::Inverted => set_vga_color(g, color, 63 - red, 63 - green, 63 - blue),
    }
    set_vga_color(g, color, red, green, blue);
}

/// `simultaneous_player_action` (4249:02fe): what the key with number `action` does
fn simultaneous_player_action(g: &mut Game, player: i16, action: i16) {
    let p = PlayerId::new(player);
    g.game.current_player = p;
    g.game.current_weapon = g[p].weapon;
    match action {
        0 => player_turn_barrel(g, p, 1),
        1 => player_turn_barrel(g, p, -1),
        2 => {
            player_change_power(g, p, 2);
            flash_player_colour(g, p, Flash::White);
        }
        3 => {
            player_change_power(g, p, -2);
            flash_player_colour(g, p, Flash::Black);
        }
        4 => {
            release_key(g, player);
            if g[p].shots_in_flight == 0 {
                fire_weapon(g);
            }
        }
        5 => {
            release_key(g, player);
            cycle_weapon(g, 1);
            flash_player_colour(g, p, Flash::Inverted);
        }
        _ => {}
    }
}

/// The next living computer player. Dead ones leave the list.
///
/// If none is left while two humans live, the original goes on with the number in front of the list
/// (`g_line_is_clear`). That may be a human, and then it calls an address out of a text. Here nothing happens.
fn next_computer(g: &mut Game) -> Option<PlayerId> {
    loop {
        let s = &mut g.simround;
        if s.simul_computer_count <= 0 {
            return None;
        }
        s.simul_computer_turn += 1;
        if s.simul_computer_turn >= s.simul_computer_count {
            s.simul_computer_turn = 0;
        }
        let turn = s.simul_computer_turn;
        let alive = |g: &Game| g[PlayerId::new(g.simround.simul_computers[turn])].alive;
        if !alive(g) {
            let s = &mut g.simround;
            s.simul_computer_count -= 1;
            s.simul_computers[turn] = s.simul_computers[s.simul_computer_count];
        }
        if alive(g) {
            return Some(PlayerId::new(g.simround.simul_computers[turn]));
        }
    }
}

/// `simultaneous_computer_step` (4249:03d6): one computer player comes nearer to its shot, and fires in the end.
fn simultaneous_computer_step(g: &mut Game) {
    let Some(p) = next_computer(g) else { return };
    g.game.current_player = p;
    g.game.current_weapon = g[p].weapon;
    if g[p].shots_in_flight != 0 {
        return;
    }
    let target_lives = match g[p].target {
        Some(Target::Player(q)) => g[q].alive,
        Some(Target::Ground) => true,
        None => false,
    };
    if !target_lives {
        computer_aim(g, p);
        let q = &mut g[p];
        q.aim_angle = q.aim_angle.clamp(0, 180);
        q.aim_power = q.aim_power.max(0);
        if q.inventory[q.aim_weapon] == 0 {
            q.aim_weapon = 0;
        }
    }
    let power = g[p].power;
    if power != g[p].aim_power {
        // Original fault: the difference has the wrong sign, and all that is not below -15 becomes 15. So the power runs
        // away from the wanted one, up to its limit.
        let (step, flash) =
            if power.wrapping_sub(g[p].aim_power) < -15 { (-15, Flash::Black) } else { (15, Flash::White) };
        player_change_power(g, p, step);
        flash_player_colour(g, p, flash);
        if g[p].power == power {
            g[p].aim_power = power;
        }
        return;
    }
    let angle = current_aim_angle(g);
    if angle != g[p].aim_angle {
        let step = if angle > g[p].aim_angle { -1 } else { 1 };
        player_turn_barrel(g, p, step);
        return;
    }
    select_weapon(g, g[p].aim_weapon);
    flash_player_colour(g, p, Flash::Inverted);
    fire_weapon(g);
}

/// `draw_small_bar` (4249:05f2): 6 wide and up to 10 high
pub fn draw_small_bar(g: &mut Game, x: i16, y: i16, value: i16, color: i16) {
    let value = value.clamp(0, 10);
    if value != 10 {
        g.fill_rect(x, y, x + 5, y + 9 - value, g.gfxvars.color_black);
    }
    if value > 0 {
        g.fill_rect(x, y + 10 - value, x + 5, y + 9, color);
    }
}

/// `status_draw_power_bar` (4249:0662)
pub fn status_draw_power_bar(g: &mut Game, p: PlayerId) {
    let value = g[p].power.max(0) / 100;
    draw_small_bar(g, g[p].index * 6 + g.play.status_x[1], status_y(g) + 1, value, g[p].color);
}

/// `status_draw_shield_bar` (4249:06b4)
pub fn status_draw_shield_bar(g: &mut Game, p: PlayerId) {
    if g.game.cfg_status_bar {
        let value = player_shield_percent(g, p) / 10;
        draw_small_bar(g, g[p].index * 6 + g.play.status2_x[3], status_y(g) + 13, value, g[p].color);
    }
}

/// `status_draw_health_bar` (4249:070f)
pub fn status_draw_health_bar(g: &mut Game, p: PlayerId) {
    if g.game.cfg_status_bar {
        let q = &g[p];
        let value = if q.health <= 0 { 0 } else { low_word((q.health * 10 / q.max_health).into()) };
        draw_small_bar(g, q.index * 6 + g.play.status2_x[1], status_y(g) + 13, value, q.color);
    }
}
