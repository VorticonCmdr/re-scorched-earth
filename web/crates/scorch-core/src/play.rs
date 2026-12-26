//! The turn of a human player: keyboard and mouse, the status lines, and firing (`play.cpp`, segment 38b5).

use crate::aisolve::solve_power;
use crate::choices::{PlayMode, Talking};
use crate::choosetarget::{choose_target_dialog, wait_for_no_button, wait_for_no_key};
use crate::comments::say_attack_comment;
use crate::controlpanel::{tank_control_panel, toggle_contact_trigger, toggle_parachute, use_battery};
use crate::dirtcolumns::{mark_dirt_radius, settle_dirt};
use crate::draw3d::draw_sunken_frame;
use crate::drawicon::draw_item_icon;
use crate::drawtank::current_aim_angle;
use crate::environment::draw_wind;
use crate::exe::addresses::messages;
use crate::exe::addresses::play as at;
use crate::exe::addresses::shield::G_SHIELD_KIND_COUNT;
use crate::exe::{At, Exe, FarPtr, Text, Value};
use crate::fgdriver::fg_makepcx;
use crate::firewall::assert_failed_msg;
use crate::font::{draw_text, text_width};
use crate::guidance::KeepAngle;
use crate::initgfx::set_draw_color;
use crate::intdist::identify_tank;
use crate::inventory::inventory_panel;
use crate::keyboard::{NO_KEY, kb_poll_scan};
use crate::platform::num::{index, signed};
use crate::platform::printf::{Arg, format};
use crate::player::{
    PlayerId, adjust_tank_contrast, next_player, player_change_power, player_draw_max_power, player_fuel,
    player_set_angle, player_set_guidance, player_turn_barrel, player_update_max_power, player_use_guidance,
    tank_can_move,
};
use crate::pointer::{pointer_get, pointer_hide, pointer_reset_show, pointer_show, pointer_update};
use crate::projectiles::fire_shot;
use crate::retreat::retreat_dialog;
use crate::shield::shield_activate;
use crate::simround::{status_draw_health_bar, status_draw_power_bar, status_draw_shield_bar};
use crate::speaker::beep;
use crate::state::{Game, Place};
use crate::statshld::{
    status_draw_battery, status_draw_fuel, status_draw_guidance, status_draw_parachute, status_draw_shield,
    status_draw_trigger, status_y,
};
use crate::table::Table;
use crate::tankpanel::tank_move_panel;
use crate::timer::timer_ticks;
use crate::updatewin::{show_no_kibitzing, show_update};
use crate::vgacolor::set_vga_color;

/// The texts of the module lie behind the table of the areas and have no names of their own.
const fn text(offset: u16, length: u16) -> At<Text> {
    At::new(at::G_STATUS_AREAS.offset + 0x84 + offset, length)
}
const FILE: At<Text> = text(0, 9);
const NO_AMMUNITION: At<Text> = text(9, 33);
pub const PICTURE: At<Text> = text(42, 11);
const COLON: At<Text> = text(53, 2);
const COLON_SPACE: At<Text> = text(55, 3);
const LABEL: At<Text> = text(58, 4);
/// The widest texts of the columns
const POWER: At<Text> = text(70, 6);
const ANGLE: At<Text> = text(76, 5);
const NAME: At<Text> = text(81, 16);
const COUNT: At<Text> = text(105, 4);
const PERCENT: At<Text> = text(113, 6);
const FOUR_DIGITS: At<Text> = text(132, 4);
const TWO_DIGITS: At<Text> = text(140, 4);
const COUNT_AND_NAME: At<Text> = text(147, 7);

/// A part of the status line that a mouse click changes.
#[derive(Clone, Copy, Debug, Default)]
pub struct ClickArea {
    pub x1: i16,
    pub y1: i16,
    pub x2: i16,
    pub y2: i16,
    /// scan codes
    pub left_key: i16,
    pub right_key: i16,
}

pub struct State {
    pub status_areas: Table<ClickArea>,
    /// Columns of the first line
    pub status_x: Table<i16>,
    /// Columns of the second line
    pub status2_x: Table<i16>,
    pub status_click_areas: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        let areas = exe.raw(&at::G_STATUS_AREAS).as_chunks::<12>().0.iter().take(11).map(|b| {
            let [x1, y1, x2, y2, left_key, right_key] = std::array::from_fn(|i| i16::read(&b[2 * i..]));
            ClickArea { x1, y1, x2, y2, left_key, right_key }
        });
        Self {
            status_areas: Table::from(areas.collect::<Vec<_>>()),
            status_x: Table::new(10),
            status2_x: Table::new(20),
            status_click_areas: 0,
        }
    }
}

/// How fast a held key repeats
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Repeat {
    /// after so many ticks of the timer
    After(i16),
    /// with Alt: not at all
    Never,
}

/// Is the last key so new that a held key has to wait?
fn too_early(g: &mut Game, repeat: Repeat, last: i16) -> bool {
    let Repeat::After(limit) = repeat else { return false };
    // int as in C, so the difference wraps
    signed(timer_ticks(g)) >= last && signed(timer_ticks(g)).wrapping_sub(last) < limit
}

/// The scan code for a click; 0 outside of the status lines
fn key_of_click(g: &Game, x: i16, y: i16, buttons: i16) -> i16 {
    if buttons & 3 == 3 {
        return 0x39;
    }
    let areas = (0..g.play.status_click_areas).map(|i| g.play.status_areas[i]);
    let hits = areas.filter(|a| (a.x1..=a.x2).contains(&x) && (a.y1..=a.y2).contains(&y));
    let mut keys = hits.map(|a| if buttons & 1 != 0 { a.left_key } else { a.right_key });
    keys.find(|key| *key != 0).unwrap_or(0)
}

/// Waits for a key or a click; `None` if the turn is over because of a menu.
fn next_key(g: &mut Game, repeat: Repeat, last: &mut i16) -> Option<i16> {
    loop {
        if g.game.leave_game != 0 || g.game.mass_kill {
            return None;
        }
        pointer_update(g);
        let mut key = kb_poll_scan(g);
        if key == NO_KEY || too_early(g, repeat, *last) {
            key = 0;
        } else {
            *last = signed(timer_ticks(g));
        }
        if key == 0 {
            let (buttons, x, y) = pointer_get(g);
            if buttons != 0 {
                key = key_of_click(g, x, y, buttons);
                if key == 0x0f && buttons & 1 == 1 {
                    g.keyboard.key_modifiers = 1;
                }
                if key == 0 {
                    identify_tank(g, x, y);
                }
                if too_early(g, repeat, *last) {
                    key = 0;
                }
            }
        }
        if key != 0 {
            return Some(key);
        }
    }
}

/// So that a key or button does a thing only once
fn wait_for_release(g: &mut Game) {
    if !g.keyboard.cfg_bios_keyboard {
        wait_for_no_key(g);
    }
    wait_for_no_button(g);
}

/// `human_turn` (38b5:0000)
pub fn human_turn(g: &mut Game) {
    adjust_tank_contrast(g);
    let p = g.game.current_player;
    let mut repeat = Repeat::After(15);
    if g[p].inventory[g[p].weapon] <= 0 {
        assert_failed_msg(g, &FILE, 75, g.exe.text(&NO_AMMUNITION));
        select_weapon(g, 0);
    }
    pointer_reset_show(g);
    let mut last = 0;
    loop {
        pointer_show(g);
        pointer_update(g);
        if repeat == Repeat::Never {
            wait_for_no_key(g);
            wait_for_no_button(g);
        }
        let key = next_key(g, repeat, &mut last);
        let Some(key) = key else {
            pointer_hide(g);
            return;
        };
        let shift = g.keyboard.key_modifiers & 3 != 0;
        repeat = if shift {
            Repeat::After(30)
        } else if g.keyboard.key_modifiers & 8 != 0 {
            Repeat::Never
        } else {
            Repeat::After(15)
        };
        pointer_hide(g);
        match key {
            // 1 to 0
            0x02..=0x0b => {
                let mut living = (0..g.game.cfg_maxplayers).map(|i| g.game.player_order[i]).filter(|q| g[*q].alive);
                if let Some(q) = living.nth(index(key - 2)) {
                    identify_tank(g, g[q].x, g[q].y);
                }
            }
            0x25 => show_no_kibitzing(g),  // K
            0x16 => show_update(g, false), // U
            // R
            0x13 => {
                retreat_dialog(g);
                if !g[p].alive {
                    return;
                }
            }
            0x14 => tank_control_panel(g),        // T
            0x17 => inventory_panel(g, p, false), // I
            // , and .
            0x33 | 0x34 => {
                let facing = if key == 0x33 { -1 } else { 1 };
                if g[p].facing == -facing {
                    player_set_angle(g, p, facing, g[p].angle);
                }
            }
            // F
            0x21 => {
                if tank_can_move(g, p) && player_fuel(g, p) != 0 {
                    tank_move_panel(g);
                } else {
                    beep(g, 200, 40);
                }
                wait_for_release(g);
            }
            // Tab
            0x0f => {
                cycle_weapon(g, if shift { -1 } else { 1 });
                wait_for_release(g);
            }
            0x48 => player_change_power(g, p, 1),   // up
            0x50 => player_change_power(g, p, -1),  // down
            0x49 => player_change_power(g, p, 15),  // page up
            0x51 => player_change_power(g, p, -15), // page down
            0x4b => player_turn_barrel(g, p, 1),    // left
            0x4d => player_turn_barrel(g, p, -1),   // right
            // Enter and space
            0x1c | 0x39 => {
                if g.game.cfg_play_mode == PlayMode::Sequential {
                    fire_weapon(g);
                }
                return;
            }
            0x44 => fg_makepcx(g, &PICTURE), // F10
            _ if g.game.cfg_status_bar => status_bar_key(g, p, key),
            _ => {}
        }
        if !g[p].alive || g.game.living_players < 2 {
            return;
        }
        player_update_max_power(g, p);
    }
}

/// The keys that work only while the second status line is shown
fn status_bar_key(g: &mut Game, p: PlayerId, key: i16) {
    match key {
        0x30 => use_battery(g),                                     // B
        0x19 => toggle_parachute(g, true),                          // P
        0x0c => toggle_contact_trigger(g),                          // -
        0x1f => cycle_shield(g),                                    // S
        0x12 => shield_activate(g, p, g.game.current_shield, None), // E
        0x22 => cycle_guidance(g),                                  // G
        _ => return,
    }
    wait_for_release(g);
}

/// `layout_status_simultaneous` (38b5:067b)
pub fn layout_status_simultaneous(g: &mut Game) {
    let exe = g.exe;
    let width = |g: &Game, message: &At<FarPtr>, end: &At<Text>| {
        text_width(g, exe.pointed(message)) + text_width(g, exe.text(end))
    };
    let power = text_width(g, exe.pointed(&messages::G_MSG_POWER)) + 8;
    let bars = power.max(width(g, &messages::G_MSG_MAX, &COLON)) + 5;
    let shields = width(g, &messages::G_MSG_SHIELDS, &COLON_SPACE);
    let s = &mut g.play;
    (s.status_x[0], s.status_x[1], s.status_x[2], s.status_x[3]) = (5, bars, bars + 72, bars + 72);
    (s.status2_x[0], s.status2_x[1], s.status2_x[2]) = (5, bars, bars + 72);
    s.status2_x[3] = bars + 72 + shields;
}

/// `sprintf(g_text_buffer, ...)` and `draw_text` of it
fn print(g: &mut Game, x: i16, y: i16, fmt: &At<Text>, args: &[Arg<'_>]) {
    g.game.text_buffer = format(g.exe.text(fmt), args);
    draw_text(g, x, y, &g.game.text_buffer.clone());
}

/// A message with a colon
fn label(g: &mut Game, x: i16, y: i16, message: &At<FarPtr>) {
    print(g, x, y, &LABEL, &[g.exe.pointed(message).into()]);
}

/// `draw_status_simultaneous` (38b5:0734)
pub fn draw_status_simultaneous(g: &mut Game) {
    let y = status_y(g);
    let bars = |g: &mut Game, x: i16, y: i16| {
        let right = g.game.cfg_maxplayers * 6 + x;
        draw_sunken_frame(g, x - 1, y, right, y + 11);
        g.fill_rect(x, y + 1, right - 1, y + 10, g.gfxvars.color_black);
    };
    g.fill_rect(5, y, g.gfxvars.screen_right - 5, g.gfxvars.field_top - 7, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    label(g, g.play.status_x[0], y, &messages::G_MSG_POWER);
    bars(g, g.play.status_x[1], y);
    if g.game.cfg_status_bar {
        set_draw_color(g, g.gfxvars.color_text);
        label(g, g.play.status2_x[0], y + 12, &messages::G_MSG_MAX);
        bars(g, g.play.status2_x[1], y + 12);
        label(g, g.play.status2_x[2], y + 12, &messages::G_MSG_SHIELDS);
        bars(g, g.play.status2_x[3], y + 12);
    }
    let mut cursor = 0;
    while let Some(p) = next_player(g, &mut cursor) {
        status_draw_power_bar(g, p);
        draw_item_icon(g, g[p].index * 11 + g.play.status_x[3], y, g[p].weapon, g[p].color);
        if g.game.cfg_status_bar {
            status_draw_shield_bar(g, p);
            status_draw_health_bar(g, p);
        }
    }
}

/// `layout_status_bar` (38b5:096e)
pub fn layout_status_bar(g: &mut Game) {
    let exe = g.exe;
    let message = |m| text_width(g, exe.pointed(m));
    let widest = |t| text_width(g, exe.text(t));
    let (power, angle, max) =
        (message(&messages::G_MSG_POWER) + 8, message(&messages::G_MSG_ANGLE) + 8, message(&messages::G_MSG_MAX));
    let (four, two, name, count) = (widest(&POWER), widest(&ANGLE), widest(&NAME), widest(&COUNT));
    let (percent, max) = (widest(&PERCENT), max + widest(&COLON));
    let columns = |start: i16, widths: &[i16]| -> Vec<i16> {
        let mut x = start;
        std::iter::once(start)
            .chain(widths.iter().map(|w| {
                x += w;
                x
            }))
            .collect()
    };
    let first = columns(5, &[power, four, angle, two, name + 2, 15]);
    let mut second = vec![5];
    second.extend(columns(first[1].max(5 + max), &[four, count, 25, count, 25, count, 20, percent, count, 20, count]));
    // a screen 320 wide has no room for the fuel; column 14 keeps its value
    if g.gfxvars.screen_right > 320 {
        second.extend(columns(second[12] + 20, &[20]));
    } else {
        second.push(0);
    }
    let y = status_y(g);
    let right = g.gfxvars.field_right;
    let s = &mut g.play;
    s.status_click_areas = if g.game.cfg_status_bar { 11 } else { 4 };
    s.status_x.iter_mut().zip(&first).for_each(|(a, b)| *a = *b);
    s.status2_x.iter_mut().zip(&second).for_each(|(a, b)| *a = *b);
    let (one, two) = (&s.status_x, &s.status2_x);
    let places = [
        (one[0], one[2] - 2),
        (one[2], one[4] - 2),
        (one[4], one[5] - 2),
        (one[5], right),
        (two[2], two[4] - 5),
        (two[4], two[6] - 5),
        (two[6], two[8] - 1),
        (two[8], two[9] - 5),
        (two[9], two[11] - 5),
        (two[13], two[14] + 20),
        (two[11], two[12] + 15),
    ];
    for (i, (area, (x1, x2))) in s.status_areas.iter_mut().zip(places).enumerate() {
        let y = if i < 4 { y } else { y + 12 };
        (area.x1, area.y1, area.x2, area.y2) = (x1, y, x2, y + 11);
    }
    for (i, key) in (4..).zip([0x30, 0x19, 0x1f, 0x12, 0x22, 0x21]) {
        (s.status_areas[i].left_key, s.status_areas[i].right_key) = (key, key);
    }
    // [9] should be [10]: the right button on the fuel gauge works the trigger
    s.status_areas[9].right_key = 0x0c;
    s.status_areas[10].left_key = 0x0c;
}

/// The name of the current weapon, with its count
fn draw_weapon_name(g: &mut Game, p: PlayerId) {
    let weapon = g.game.current_weapon;
    let name = g.items.weapons[weapon].name;
    let text = if weapon == 0 {
        name.to_vec()
    } else {
        format(g.exe.text(&COUNT_AND_NAME), &[g[p].inventory[weapon].into(), name.into()])
    };
    draw_text(g, g.play.status_x[6], status_y(g), &text);
    g.game.text_buffer = text;
}

/// `draw_player_status` (38b5:0c62)
pub fn draw_player_status(g: &mut Game, p: PlayerId) {
    let y = status_y(g);
    let text = g.gfxvars.color_text;
    g.game.current_player = p;
    g.game.current_shield = g[p].shield;
    if g[p].inventory[g[p].weapon] <= 0 {
        g[p].weapon = 0;
    }
    g.game.current_weapon = g[p].weapon;
    g.fill_rect(5, y, g.gfxvars.screen_right - 5, g.gfxvars.field_top - 8, g.gfxvars.color_panel);
    set_draw_color(g, text);
    label(g, g.play.status_x[0], y, &messages::G_MSG_POWER);
    print(g, g.play.status_x[1], y, &FOUR_DIGITS, &[g[p].power.into()]);
    label(g, g.play.status_x[2], y, &messages::G_MSG_ANGLE);
    print(g, g.play.status_x[3], y, &TWO_DIGITS, &[g[p].angle.into()]);
    set_draw_color(g, 163);
    set_vga_color(g, 163, g[p].red, g[p].green, g[p].blue);
    let name = g[p].name.clone();
    draw_text(g, g.play.status_x[4], y, &name);
    set_draw_color(g, text);
    draw_item_icon(g, g.play.status_x[5], y, g.game.current_weapon, text);
    draw_weapon_name(g, p);
    if g.game.cfg_status_bar {
        set_draw_color(g, text);
        label(g, g.play.status2_x[0], y + 12, &messages::G_MSG_MAX);
        player_draw_max_power(g, p);
        status_draw_battery(g, p);
        draw_count(g, p, 4, g.game.item_parachute);
        status_draw_parachute(g, p);
        status_draw_shield(g, p);
        status_draw_guidance(g, p);
        draw_count(g, p, 11, g.game.item_contact_trigger);
        status_draw_trigger(g, p);
        status_draw_fuel(g, p, false);
    }
}

/// How many of an item the player has, in a column of the second line
fn draw_count(g: &mut Game, p: PlayerId, column: i16, item: i16) {
    let count = g[p].inventory[item];
    set_draw_color(g, if count > 0 { g.gfxvars.color_text } else { g.gfxvars.color_disabled });
    print(g, g.play.status2_x[column], status_y(g) + 12, &TWO_DIGITS, &[count.into()]);
}

/// `apply_guidance` (38b5:0fe1)
pub fn apply_guidance(g: &mut Game) {
    let p = g.game.current_player;
    let none = g.game.item_no_guidance;
    let guidance = player_use_guidance(g, p);
    g.game.guidance_in_use = guidance;
    if guidance == none {
        return;
    }
    if guidance == g.game.item_heat_guidance || g.game.cfg_play_mode == PlayMode::Simultaneous {
        g[p].target = None;
        return;
    }
    choose_target_dialog(g);
    if g.game.guidance_in_use != g.game.item_bal_guidance {
        return;
    }
    g[p].aim_angle = current_aim_angle(g);
    let (x, y) = (g[p].target_x, g[p].target_y);
    if let Ok(want) = solve_power(g, p, x, y, KeepAngle::No) {
        while g[p].power != want {
            let old = g[p].power;
            // Original bug: the wrong sign, so the power moves away from the wanted one until it can go no further.
            player_change_power(g, p, old.wrapping_sub(want).clamp(-15, 15));
            if g[p].power == old {
                break;
            }
            g.delay(15);
        }
    }
    g.game.guidance_in_use = none;
}

/// `fire_weapon` (38b5:1102)
pub fn fire_weapon(g: &mut Game) {
    g.visit(Place::Shot);
    let p = g.game.current_player;
    if g.game.cfg_talking_tanks == Talking::All || g[p].computer_type != 0 {
        say_attack_comment(g, p);
    }
    let weapon = g.game.current_weapon;
    if weapon != 0 {
        g[p].inventory[weapon] -= 1;
    }
    g.projectiles.shot_has_trigger = g[p].trigger_on;
    if g[p].trigger_on {
        let trigger = g.game.item_contact_trigger;
        g[p].inventory[trigger] -= 1;
        if g[p].inventory[trigger] <= 0 {
            g[p].trigger_on = false;
        }
    }
    let none = g.game.item_no_guidance;
    g.game.guidance_in_use = g[p].guidance;
    if g.game.guidance_in_use != none {
        if g.game.cfg_play_mode != PlayMode::Synchronous {
            apply_guidance(g);
        }
        if g.game.guidance_in_use == g.game.item_bal_guidance {
            g.game.guidance_in_use = none;
        }
    }
    player_set_guidance(g, p, none);
    let angle = if g[p].facing == 1 { g[p].angle } else { 180 - g[p].angle };
    fire_shot(g, g[p].barrel_x, g[p].barrel_y, g[p].power, angle);
    let weapon = g[p].weapon;
    if g[p].inventory[weapon] <= 0 {
        g[p].inventory[weapon] = 0;
        select_weapon(g, 0);
    }
    if g.game.cfg_play_mode == PlayMode::Sequential {
        draw_wind(g);
        if g.game.cfg_suspend_dirt_inv == 100 {
            mark_dirt_radius(g, g[p].x, 16);
            settle_dirt(g);
        }
    }
}

/// `status_draw_weapon` (38b5:1298)
pub fn status_draw_weapon(g: &mut Game) {
    let p = g.game.current_player;
    let (y, weapon) = (status_y(g), g.game.current_weapon);
    if g.game.cfg_play_mode == PlayMode::Simultaneous {
        let x = g[p].index * 11 + g.play.status_x[3];
        g.fill_rect(x, y, x + 10, y + 11, g.gfxvars.color_panel);
        draw_item_icon(g, x, y, weapon, g[p].color);
    } else {
        let (x, color) = (g.play.status_x[5], g.gfxvars.color_text);
        g.fill_rect(x, y, g.gfxvars.screen_right - 5, y + 11, g.gfxvars.color_panel);
        set_draw_color(g, color);
        draw_weapon_name(g, p);
        draw_item_icon(g, x, y, weapon, color);
    }
}

fn new_weapon(g: &mut Game) {
    if g.gfxvars.cfg_sound {
        beep(g, 20, 100);
    }
    status_draw_weapon(g);
}

/// `cycle_weapon` (38b5:13c0)
pub fn cycle_weapon(g: &mut Game, step: i16) {
    let count = g.game.weapon_count;
    let p = g.game.current_player;
    let q = &mut g[p];
    loop {
        q.weapon += step;
        if q.weapon == count {
            q.weapon = 0;
        } else if q.weapon == -1 {
            q.weapon = count - 1;
        }
        if q.inventory[q.weapon] != 0 {
            break;
        }
    }
    let weapon = q.weapon;
    if weapon != g.game.current_weapon {
        g.game.current_weapon = weapon;
        new_weapon(g);
    }
}

/// `select_weapon` (38b5:145b)
pub fn select_weapon(g: &mut Game, item: i16) {
    let p = g.game.current_player;
    if g[p].inventory[item] <= 0 {
        beep(g, 200, 40);
        let weapon = g.game.current_weapon;
        if g[p].inventory[weapon] <= 0 {
            if weapon == 0 {
                g[p].inventory[weapon] = 99;
            }
            select_weapon(g, 0);
        }
        return;
    }
    g.game.current_weapon = item;
    if g[p].weapon != item {
        g[p].weapon = item;
        new_weapon(g);
    }
}

/// `cycle_shield` (38b5:1505): to the next kind that the player has
pub fn cycle_shield(g: &mut Game) {
    let p = g.game.current_player;
    let old = g.game.current_shield;
    let count: i16 = g.exe.get(&G_SHIELD_KIND_COUNT);
    let mut kind = old;
    loop {
        kind = if kind >= count { 0 } else { kind + 1 };
        if kind == old || kind == 0 || g[p].inventory[g.shield.shield_types[kind].item] > 0 {
            break;
        }
    }
    if kind == old {
        beep(g, 200, 40);
    } else {
        g.game.current_shield = kind;
        status_draw_shield(g, p);
    }
}

/// `cycle_guidance` (38b5:15a0): to the next kind that the player has
pub fn cycle_guidance(g: &mut Game) {
    let p = g.game.current_player;
    let (none, last) = (g.game.item_no_guidance, g.game.item_lazy_boy);
    let mut item = g[p].guidance;
    loop {
        item = if item >= last { none } else { item + 1 };
        if item == g[p].guidance || item == none || g[p].inventory[item] > 0 {
            break;
        }
    }
    player_set_guidance(g, p, item);
}
