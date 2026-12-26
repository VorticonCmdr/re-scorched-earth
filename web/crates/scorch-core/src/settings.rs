//! Reads and writes the settings in `SCORCH.CFG` (`settings.cpp`, segment 22a5).
//!
//! The original means to keep the numbers in range, but `limit` changes only its own copy: every number is taken as it is.

use crate::choices::{BlastScale, BombIcon, FlySound, PlayMode, PlayOrder, Scoring, Sky, Talking, TeamMode, Walls};
use crate::config::{config_close, config_create, config_get_value, config_open};
use crate::draw3d::draw_raised_box;
use crate::exe::addresses::messages as msg;
use crate::exe::addresses::settings as at;
use crate::exe::{At, Text};
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::mainmenu::{
    G_NAMES_BOMB_ICON, G_NAMES_FLIGHT_SOUNDS, G_NAMES_PLAY_MODE, G_NAMES_PLAY_ORDER, G_NAMES_SCALE, G_NAMES_SCORING,
    G_NAMES_TALKING, G_NAMES_TEAMS, G_NAMES_WALLS, G_SKY_NAMES, Names, air_drag,
};
use crate::platform::num::{index, int, low_word};
use crate::platform::printf::{Arg, format};
use crate::platform::x87::x87;
use crate::pointer::{pointer_hide, pointer_show};
use crate::savearea::{restore_screen_area, save_screen_area};
use crate::state::Game;

/// C: `atol`. A number that does not fit into 32 bits wraps.
fn atol(text: &[u8]) -> i32 {
    let text = text.trim_ascii_start();
    let (negative, digits) = match text {
        [b'-', rest @ ..] => (true, rest),
        [b'+', rest @ ..] => (false, rest),
        _ => (false, text),
    };
    let n = digits
        .iter()
        .take_while(|c| c.is_ascii_digit())
        .fold(0_i32, |n, c| n.wrapping_mul(10).wrapping_add(i32::from(c - b'0')));
    if negative { n.wrapping_neg() } else { n }
}

/// C: `atoi`, the low 16 bits of `atol`
fn atoi(text: &[u8]) -> i16 {
    low_word(atol(text).into())
}

/// C: `atof`. The library of the original may be wrong in the last bit if there are more than 16 digits.
fn atof(text: &[u8]) -> f64 {
    let text = text.trim_ascii_start();
    let end = text.iter().position(|c| !b"+-.0123456789eE".contains(c)).unwrap_or(text.len());
    let parse = |n: usize| std::str::from_utf8(&text[..n]).ok()?.parse().ok();
    (0..=end).rev().find_map(parse).unwrap_or_default()
}

/// What a setting is, or the default if it is not in the file.
fn config_int(g: &mut Game, key: &At<Text>, def: i16) -> i16 {
    let s = config_get_value(g, g.exe.text(key));
    if s.is_empty() { def } else { atoi(&s) }
}

fn config_long(g: &mut Game, key: &At<Text>, def: i32) -> i32 {
    let s = config_get_value(g, g.exe.text(key));
    if s.is_empty() { def } else { atol(&s) }
}

fn config_double(g: &mut Game, key: &At<Text>, def: f64) -> f64 {
    let s = config_get_value(g, g.exe.text(key));
    if s.is_empty() { def } else { atof(&s) }
}

fn config_flag(g: &mut Game, key: &At<Text>, def: bool) -> bool {
    match config_name(g, key, &[msg::G_MSG_ON, msg::G_MSG_OFF]) {
        Some(0) => true,
        Some(_) => false,
        None => def,
    }
}

/// Which of the names the value of a setting is. Capital and small letters are the same.
fn config_name(g: &mut Game, key: &At<Text>, names: &Names) -> Option<i16> {
    let s = config_get_value(g, g.exe.text(key));
    names.iter().position(|n| g.exe.pointed(n).eq_ignore_ascii_case(&s)).map(int)
}

/// Mouse or joystick. A device that is missing is replaced by the other one, if that is there.
fn load_pointer(g: &mut Game) {
    let s = config_get_value(g, g.exe.text(&at::LIT_07));
    let is = |name| g.exe.text(name).eq_ignore_ascii_case(&s);
    let (mouse, joystick) = (s.is_empty() || is(&at::LIT_08), is(&at::LIT_09));
    let c = &mut g.gfxvars;
    (c.use_mouse, c.use_joystick) = (mouse, joystick);
    if c.use_mouse && !c.mouse_present {
        c.use_mouse = false;
        c.use_joystick |= c.joystick_present;
    }
    if c.use_joystick && !c.joystick_present {
        c.use_joystick = false;
        c.use_mouse |= c.mouse_present;
    }
}

/// `load_config` (22a5:0005). `graphics`: take the graphics mode from the file too.
///
/// The search in the file goes on where the last key was, so the order of the keys counts.
pub fn load_config(g: &mut Game, file: &[u8], graphics: bool) {
    config_open(g, file);
    g.game.cfg_maxplayers = config_int(g, &at::LIT_00, 2);
    g.game.cfg_maxrounds = config_int(g, &at::LIT_01, 10);
    g.gfxvars.cfg_sound = config_flag(g, &at::LIT_02, true);
    g.game.cfg_fly_sound = match config_name(g, &at::LIT_03, &[msg::G_MSG_POS, msg::G_MSG_VEL]) {
        Some(0) => FlySound::Position,
        Some(_) => FlySound::Velocity,
        None => FlySound::None,
    };
    if graphics {
        let s = config_get_value(g, g.exe.text(&at::LIT_04));
        if let Some(mode) = g.videomodes.video_modes.iter().rposition(|m| m.name.eq_ignore_ascii_case(&s)) {
            g.gfxvars.graphics_mode = int(mode);
        }
    }
    g.keyboard.cfg_bios_keyboard = config_flag(g, &at::LIT_05, false);
    g.game.cfg_lowmem = config_flag(g, &at::LIT_06, false);
    load_pointer(g);
    g.gfxvars.cfg_mouse_rate = config_double(g, &at::LIT_10, 0.5);
    g.gfxvars.mouse_scale_x = (x87(g.gfxvars.cfg_mouse_rate) * x87(g.gfxvars.pixel_aspect)).into();
    g.gfxvars.joy_dead_zone = 32;
    g.game.cfg_fire_delay = config_int(g, &at::LIT_11, 100);
    g.game.cfg_falling_delay = config_int(g, &at::LIT_12, 10);
    g.game.cfg_interest_rate = config_double(g, &at::LIT_13, 0.05);
    g.game.cfg_initial_cash = config_long(g, &at::LIT_14, 0);
    g.game.cfg_computers_buy = config_flag(g, &at::LIT_15, true);
    g.game.cfg_free_market = config_flag(g, &at::LIT_16, false);
    g.game.cfg_scoring = match config_name(g, &at::LIT_17, &[msg::G_MSG_BASIC, msg::G_MSG_GREEDY]) {
        Some(0) => Scoring::Basic,
        Some(_) => Scoring::Greedy,
        None => Scoring::Standard,
    };
    let s = config_get_value(g, g.exe.text(&at::LIT_18));
    if !s.is_empty() {
        g.game.cfg_air_viscosity = x87(atof(&s)).trunc_to_i16();
        g.game.air_drag = air_drag(g.game.cfg_air_viscosity);
    }
    g.game.cfg_gravity = config_double(g, &at::LIT_19, 0.2);
    // any number may be in the file
    g.game.cfg_suspend_dirt_inv = 100_i16.wrapping_sub(config_int(g, &at::LIT_20, 0));
    g.game.cfg_falling_tanks = config_flag(g, &at::LIT_21, true);
    g.game.cfg_edges_extend = config_int(g, &at::LIT_22, 75);
    if let Some(i) = config_name(g, &at::LIT_23, G_NAMES_WALLS) {
        g.game.cfg_elastic = Walls::from_int(i);
    }
    g.game.cfg_sky = if g.gfxvars.color_count < 256 {
        Sky::Plain
    } else {
        config_name(g, &at::LIT_24, G_SKY_NAMES).map_or(Sky::Random, Sky::from_int)
    };
    g.game.cfg_max_wind = config_int(g, &at::LIT_25, 200);
    g.game.cfg_changing_wind = config_flag(g, &at::LIT_26, false);
    g.game.cfg_hostile_environment = config_flag(g, &at::LIT_27, true);
    g.game.cfg_land1 = config_int(g, &at::LIT_28, 20);
    g.game.cfg_land2 = config_int(g, &at::LIT_29, 20);
    g.game.cfg_flatland = config_flag(g, &at::LIT_30, false);
    g.game.cfg_random_land = config_flag(g, &at::LIT_31, false);
    g.game.cfg_mtn_percent = config_double(g, &at::LIT_32, 20.0);
    g.game.cfg_fast_computers = config_flag(g, &at::LIT_33, false);
    let s = config_get_value(g, g.exe.text(&at::LIT_34));
    g.game.cfg_talking_tanks = if g.exe.text(&at::LIT_35).eq_ignore_ascii_case(&s) {
        Talking::Computers
    } else if g.exe.text(&at::LIT_36).eq_ignore_ascii_case(&s) {
        Talking::All
    } else {
        Talking::Off
    };
    g.game.cfg_talk_probability = config_int(g, &at::LIT_37, 100);
    g.game.cfg_talk_delay = config_int(g, &at::LIT_38, 18);
    g.mainmenu.cfg_attack_comments = config_file_name(g, &at::LIT_39, &at::LIT_40);
    g.mainmenu.cfg_die_comments = config_file_name(g, &at::LIT_41, &at::LIT_42);
    g.game.cfg_play_mode =
        config_name(g, &at::LIT_43, G_NAMES_PLAY_MODE).map_or(PlayMode::Sequential, PlayMode::from_int);
    g.game.cfg_status_bar = config_flag(g, &at::LIT_44, false);
    g.game.cfg_play_order =
        config_name(g, &at::LIT_45, G_NAMES_PLAY_ORDER).map_or(PlayOrder::Random, PlayOrder::from_int);
    // here the entry behind the table is no pointer to a name, and nothing matches it
    g.game.cfg_team_mode = config_name(g, &at::LIT_46, G_NAMES_TEAMS).map_or(TeamMode::None, TeamMode::from_int);
    g.game.cfg_arms = config_int(g, &at::LIT_47, 4);
    g.game.cfg_bomb_icon = match config_name(g, &at::LIT_48, &[msg::G_MSG_SMALL, msg::G_MSG_INVISIBLE]) {
        Some(0) => BombIcon::Small,
        Some(_) => BombIcon::Invisible,
        None => BombIcon::Big,
    };
    g.game.cfg_tunnelling = config_flag(g, &at::LIT_49, true);
    g.game.cfg_explosion_scale =
        config_name(g, &at::LIT_50, G_NAMES_SCALE).map_or(BlastScale::Small, BlastScale::from_int);
    g.game.cfg_trace = config_flag(g, &at::LIT_51, false);
    g.game.cfg_extra_dirt = config_flag(g, &at::LIT_52, false);
    g.game.cfg_useless_items = config_flag(g, &at::LIT_53, false);
    g.game.cfg_damage_tanks_on_impact = config_flag(g, &at::LIT_54, true);
    config_close(g);
}

fn config_file_name(g: &mut Game, key: &At<Text>, def: &At<Text>) -> Vec<u8> {
    let s = config_get_value(g, g.exe.text(key));
    if s.is_empty() { g.exe.text(def).to_vec() } else { s }
}

/// The text of `SCORCH.CFG`
fn config_text(g: &Game) -> Vec<u8> {
    let (c, v, exe) = (&g.game, &g.gfxvars, g.exe);
    let name = |names: &Names, i: i16| Arg::Text(exe.pointed(&names[index(i)]));
    let flag = |on: bool| Arg::Text(exe.pointed(if on { &msg::G_MSG_ON } else { &msg::G_MSG_OFF }));
    let pointer = if v.use_mouse {
        &at::LIT_75
    } else if v.use_joystick {
        &at::LIT_76
    } else {
        &at::LIT_77
    };
    let mode = g.videomodes.video_modes[g.mainmenu.cfg_graphics_mode_saved].name;
    let comments = [at::LIT_55, at::LIT_56, at::LIT_57, at::LIT_59, at::LIT_60, at::LIT_61]
        .into_iter()
        .chain([at::LIT_62, at::LIT_63, at::LIT_64, at::LIT_65, at::LIT_66])
        .map(|line| (line, exe.text(&at::LIT_58).into()));
    let settings: [(At<Text>, Arg<'_>); _] = [
        (at::LIT_67, c.cfg_maxplayers.into()),
        (at::LIT_68, c.cfg_maxrounds.into()),
        (at::LIT_69, flag(v.cfg_sound)),
        (at::LIT_70, name(G_NAMES_FLIGHT_SOUNDS, c.cfg_fly_sound.to_int())),
        (at::LIT_71, mode.into()),
        (at::LIT_72, flag(g.keyboard.cfg_bios_keyboard)),
        (at::LIT_73, flag(c.cfg_lowmem)),
        (at::LIT_74, exe.text(pointer).into()),
        (at::LIT_78, v.cfg_mouse_rate.into()),
        (at::LIT_79, c.cfg_fire_delay.into()),
        (at::LIT_80, c.cfg_falling_delay.into()),
        (at::LIT_81, c.cfg_interest_rate.into()),
        (at::LIT_82, c.cfg_initial_cash.into()),
        (at::LIT_83, flag(c.cfg_computers_buy)),
        (at::LIT_84, flag(c.cfg_free_market)),
        (at::LIT_85, name(G_NAMES_SCORING, c.cfg_scoring.to_int())),
        (at::LIT_86, c.cfg_air_viscosity.into()),
        (at::LIT_87, c.cfg_gravity.into()),
        (at::LIT_88, 100_i16.wrapping_sub(c.cfg_suspend_dirt_inv).into()),
        (at::LIT_89, flag(c.cfg_falling_tanks)),
        (at::LIT_90, c.cfg_edges_extend.into()),
        (at::LIT_91, name(G_NAMES_WALLS, c.cfg_elastic.to_int())),
        (at::LIT_92, name(G_SKY_NAMES, c.cfg_sky.to_int())),
        (at::LIT_93, c.cfg_max_wind.into()),
        (at::LIT_94, flag(c.cfg_changing_wind)),
        (at::LIT_95, flag(c.cfg_hostile_environment)),
        (at::LIT_96, c.cfg_land1.into()),
        (at::LIT_97, c.cfg_land2.into()),
        (at::LIT_98, flag(c.cfg_flatland)),
        (at::LIT_99, flag(c.cfg_random_land)),
        (at::LIT_100, c.cfg_mtn_percent.into()),
        (at::LIT_101, flag(c.cfg_fast_computers)),
        (at::LIT_102, name(G_NAMES_TALKING, c.cfg_talking_tanks.to_int())),
        (at::LIT_103, c.cfg_talk_probability.into()),
        (at::LIT_104, c.cfg_talk_delay.into()),
        (at::LIT_105, (&g.mainmenu.cfg_attack_comments).into()),
        (at::LIT_106, (&g.mainmenu.cfg_die_comments).into()),
        (at::LIT_107, name(G_NAMES_PLAY_MODE, c.cfg_play_mode.to_int())),
        (at::LIT_108, flag(c.cfg_status_bar)),
        (at::LIT_109, name(G_NAMES_PLAY_ORDER, c.cfg_play_order.to_int())),
        (at::LIT_110, name(G_NAMES_TEAMS, c.cfg_team_mode.to_int())),
        (at::LIT_111, c.cfg_arms.into()),
        (at::LIT_112, name(G_NAMES_BOMB_ICON, c.cfg_bomb_icon.to_int())),
        (at::LIT_113, flag(c.cfg_tunnelling)),
        (at::LIT_114, name(G_NAMES_SCALE, c.cfg_explosion_scale.to_int())),
        (at::LIT_115, flag(c.cfg_trace)),
        (at::LIT_116, flag(c.cfg_extra_dirt)),
        (at::LIT_117, flag(c.cfg_useless_items)),
        (at::LIT_118, flag(c.cfg_damage_tanks_on_impact)),
    ];
    comments.chain(settings).flat_map(|(line, value)| format(exe.text(&line), &[value])).collect()
}

/// `save_config` (22a5:141a). If the file cannot be made, the arrow stays hidden: a fault of the original.
pub fn save_config(g: &mut Game) {
    pointer_hide(g);
    let (saving, wait) = (g.exe.pointed(&msg::G_MSG_SAVING_CONFIGURATION), g.exe.pointed(&msg::G_MSG_PLEASE_WAIT));
    let height = 65;
    let text = text_width(g, saving);
    let width = text + 40;
    let (x, y) = ((g.gfxvars.screen_right - width) >> 1, (g.gfxvars.screen_bottom - height) >> 1);
    let Some(mut f) = config_create(g) else { return };
    let area = save_screen_area(g, x, y, x + width, y + height);
    draw_raised_box(g, x, y, width, height, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, ((width - text) >> 1) + x, y + 12, saving);
    draw_text(g, ((width - text_width(g, wait)) >> 1) + x, y + 29, wait);
    f.write(&config_text(g));
    g.machine.fclose(f);
    restore_screen_area(g, area);
    pointer_show(g);
}
