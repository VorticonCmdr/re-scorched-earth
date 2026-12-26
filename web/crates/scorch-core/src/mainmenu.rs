//! The main menu and its seven submenus (`mainmenu.cpp`, segment 44ed).

use crate::choices::{BlastScale, BombIcon, FlySound, PlayMode, PlayOrder, Scoring, Sky, Talking, TeamMode, Walls};
use crate::dbgprintf::debug_printf;
use crate::dialog::{
    Action, DialogId, Enabled, Kind, OK, Outcome, dialog_add_button, dialog_add_checkbox, dialog_add_choice,
    dialog_add_spinner, dialog_add_text_field, dialog_align_right_column, dialog_align_text_fields, dialog_center,
    dialog_create, dialog_destroy, dialog_dim_others, dialog_fit_size, dialog_ok, dialog_run, dialog_update_enabled,
    right_edge,
};
use crate::draw3d::{draw_raised_box, draw_sunken_frame};
use crate::environment::{DefaultLand, LandGenerator, pick_dirt_color, set_dirt_color_mask};
use crate::exe::addresses::mainmenu as at;
use crate::exe::addresses::messages as msg;
use crate::exe::{At, Exe, FarPtr};
use crate::font::{draw_text, draw_title_text, text_width};
use crate::initgfx::set_draw_color;
use crate::keyboard::kb_set_mode;
use crate::platform::num::int;
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::pointer::pointer_enable;
use crate::ranges::ScannedMountain;
use crate::settings::save_config;
use crate::sky::sky_restore_random;
use crate::state::Game;

/// The names of the values of a setting. The original has tables of pointers, which its start fills. Some searches look one
/// entry too far there, into the next table; where that matters the list here has this entry too.
pub type Names = [At<FarPtr>];

pub const G_NAMES_OFF_ON: &Names = &[msg::G_MSG_OFF, msg::G_MSG_ON];
pub const G_NAMES_SCORING: &Names = &[msg::G_MSG_BASIC, msg::G_MSG_STANDARD, msg::G_MSG_GREEDY];
pub const G_NAMES_WALLS: &Names = &[
    msg::G_MSG_NONE,
    msg::G_MSG_WRAP,
    msg::G_MSG_PADDED,
    msg::G_MSG_RUBBER,
    msg::G_MSG_SPRING,
    msg::G_MSG_CONCRETE,
    msg::G_MSG_RANDOM,
    msg::G_MSG_ERRATIC,
];
pub const G_NAMES_FLIGHT_SOUNDS: &Names = &[msg::G_MSG_OFF, msg::G_MSG_VEL, msg::G_MSG_POS];
pub const G_NAMES_BOMB_ICON: &Names = &[msg::G_MSG_SMALL, msg::G_MSG_BIG, msg::G_MSG_INVISIBLE];
pub const G_NAMES_SCALE: &Names = &[msg::G_MSG_NORMAL, msg::G_MSG_MEDIUM, msg::G_MSG_LARGE];
pub const G_NAMES_TALKING: &Names = &[msg::G_MSG_OFF, msg::G_MSG_COMPUTERS, msg::G_MSG_ALL];
/// The last one belongs to `G_NAMES_PLAY_MODE`.
pub const G_NAMES_PLAY_ORDER: &Names = &[
    msg::G_MSG_RANDOM,
    msg::G_MSG_LOSERS_FIRST,
    msg::G_MSG_WINNERS_FIRST,
    msg::G_MSG_ROUND_ROBIN,
    msg::G_MSG_SEQUENTIAL,
];
/// The last one belongs to `G_NAMES_TEAMS`.
pub const G_NAMES_PLAY_MODE: &Names =
    &[msg::G_MSG_SEQUENTIAL, msg::G_MSG_SIMULTANEOUS, msg::G_MSG_SYNCHRONOUS, msg::G_MSG_NONE];
pub const G_NAMES_TEAMS: &Names = &[msg::G_MSG_NONE, msg::G_MSG_STANDARD, msg::G_MSG_CORPORATE, msg::G_MSG_VICIOUS];
/// `g_sky_names` of `sky.cpp`
pub const G_SKY_NAMES: &Names = &[
    msg::G_MSG_SKY_PLAIN,
    msg::G_MSG_SKY_SHADED,
    msg::G_MSG_SKY_STARS,
    msg::G_MSG_SKY_STORM,
    msg::G_MSG_SKY_SUNSET,
    msg::G_MSG_SKY_CAVERN,
    msg::G_MSG_SKY_BLACK,
    msg::G_MSG_RANDOM,
];

pub struct State {
    /// no box while the sky is made
    pub quiet_sky: bool,
    /// what the menu shows; `g.gfxvars.graphics_mode` is the one in use
    pub cfg_graphics_mode_saved: i16,
    pub settings_unsaved: bool,
    pub menu_ecd4: i16,
    pub menu_ecd6: i16,
    pub cfg_attack_comments: Vec<u8>,
    pub cfg_die_comments: Vec<u8>,
    /// 1 on screens with 200 lines
    pub small_menu: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            quiet_sky: exe.get(&at::G_QUIET_SKY) != 0,
            cfg_graphics_mode_saved: exe.get(&at::CFG_GRAPHICS_MODE_SAVED),
            settings_unsaved: exe.get(&at::G_SETTINGS_UNSAVED) != 0,
            menu_ecd4: 0,
            menu_ecd6: 0,
            cfg_attack_comments: Vec::new(),
            cfg_die_comments: Vec::new(),
            small_menu: 0,
        }
    }
}

/// `pointer_option_enabled` (44ed:0000)
fn pointer_option_enabled(g: &mut Game) -> bool {
    g.gfxvars.mouse_present || g.gfxvars.joystick_present
}

/// `mouse_present` (44ed:0027)
fn mouse_present(g: &mut Game) -> bool {
    g.gfxvars.mouse_present
}

// joystick_present (44ed:003c) and get_unused_flag_50f4 (44ed:0051) have no caller.

/// `is_filename_char` (44ed:0066)
pub fn is_filename_char(_: &mut Game, key: i16) -> bool {
    u8::try_from(key).is_ok_and(|c| c.is_ascii_alphanumeric() || c == b'.')
}

/// The numbers of a dialog go into settings: `value` is what a widget shows, and the result tells whether it is new.
fn set<T: PartialEq>(value: T, setting: &mut T) -> bool {
    let new = value != *setting;
    *setting = value;
    new
}

/// The same for a spinner of a whole number
fn set_int(number: f64, setting: &mut i16) -> bool {
    let new = number != f64::from(*setting);
    if new {
        *setting = x87(number).trunc_to_i16();
    }
    new
}

/// C: `if (changed != 0 && g_settings_unsaved == 0)`: "Save Changes" can be pressed now.
fn note_change(g: &mut Game, menu: DialogId, changed: bool) {
    if changed && !g.mainmenu.settings_unsaved {
        g.mainmenu.settings_unsaved = true;
        dialog_update_enabled(g, menu);
    }
}

/// `main_menu_changed` (44ed:0090)
fn main_menu_changed(g: &mut Game, menu: DialogId) -> Outcome {
    let (players, rounds) = (g.widget(menu, 1).number, g.widget(menu, 2).number);
    let changed = set_int(players, &mut g.game.cfg_maxplayers) | set_int(rounds, &mut g.game.cfg_maxrounds);
    note_change(g, menu, changed);
    Outcome::Stay
}

/// `menu_start_clicked` (44ed:014c)
fn menu_start_clicked(_: &mut Game, _: DialogId, _: i16) -> Outcome {
    Outcome::Close
}

/// `menu_save_clicked` (44ed:0161)
fn menu_save_clicked(g: &mut Game, menu: DialogId, _: i16) -> Outcome {
    save_config(g);
    g.mainmenu.settings_unsaved = false;
    dialog_update_enabled(g, menu);
    Outcome::Stay
}

/// `sky_option_enabled` (44ed:018e)
fn sky_option_enabled(g: &mut Game) -> bool {
    g.gfxvars.color_count >= 256
}

/// Adds the widgets of a submenu, one below the other.
struct Rows<'a> {
    g: &'a mut Game,
    w: DialogId,
    y: i16,
}

impl Rows<'_> {
    /// `y` of the next row
    fn next(&mut self) -> i16 {
        self.y += 15;
        self.y - 15
    }

    fn choice_of(&mut self, label: &At<FarPtr>, on: Enabled, value: i16, count: i16, names: &[&'static [u8]]) {
        let y = self.next();
        let label = self.g.exe.pointed(label);
        dialog_add_choice(self.g, self.w, 10, y, label, Some(on), value, count, names);
    }

    fn choice(&mut self, label: &At<FarPtr>, value: i16, count: i16, names: &Names) {
        self.choice_of(label, dialog_ok, value, count, &texts(self.g, names));
    }

    fn check(&mut self, label: &At<FarPtr>, value: bool) {
        let y = self.next();
        let label = self.g.exe.pointed(label);
        dialog_add_checkbox(self.g, self.w, 10, y, label, OK, value.into());
    }

    fn spinner(&mut self, label: &[u8], on: Enabled, value: impl Into<f64>, range: [f64; 3], decimals: i16) {
        let y = self.next();
        let [low, high, step] = range;
        dialog_add_spinner(self.g, self.w, 10, y, label, Some(on), value.into(), low, high, step, decimals);
    }

    /// `range`: lowest, highest, step
    fn number(&mut self, label: &At<FarPtr>, value: impl Into<f64>, range: [f64; 3], decimals: i16) {
        self.spinner(self.g.exe.pointed(label), dialog_ok, value, range, decimals);
    }

    fn file_name(&mut self, label: &At<FarPtr>, name: &[u8]) {
        let y = self.next();
        let label = self.g.exe.pointed(label);
        dialog_add_text_field(self.g, self.w, 10, y, label, OK, name, Some(is_filename_char), 12);
    }
}

fn texts(g: &Game, names: &Names) -> Vec<&'static [u8]> {
    let exe = g.exe;
    names.iter().map(|n| exe.pointed(n)).collect()
}

/// The devices for "Pointer" in the hardware menu, and which one is in use
fn pointer_names(g: &Game) -> (Vec<&'static [u8]>, i16) {
    let c = &g.gfxvars;
    let mut names = vec![msg::G_MSG_NONE];
    if c.mouse_present {
        names.push(msg::G_MSG_MOUSE);
    }
    if c.joystick_present {
        names.push(msg::G_MSG_JOYSTICK);
    }
    let used = if c.use_joystick { int(names.len()) - 1 } else { c.use_mouse.into() };
    (texts(g, &names), used)
}

/// The widgets of submenu `n`
fn add_settings(g: &mut Game, w: DialogId, n: i16) {
    let r = &mut Rows { g, w, y: 5 };
    match n {
        0 => {
            r.choice(&msg::G_MSG_SOUND, r.g.gfxvars.cfg_sound.into(), 2, G_NAMES_OFF_ON);
            r.choice(&msg::G_MSG_FLIGHT_SOUNDS, r.g.game.cfg_fly_sound.to_int(), 3, G_NAMES_FLIGHT_SOUNDS);
        }
        1 => {
            let modes: Vec<&[u8]> = r.g.videomodes.video_modes.iter().map(|m| m.name).collect();
            let mode = r.g.mainmenu.cfg_graphics_mode_saved;
            r.choice_of(&msg::G_MSG_GRAPHICS_MODE, dialog_ok, mode, int(modes.len()), &modes);
            r.check(&msg::G_MSG_BIOS_KEYBOARD, r.g.keyboard.cfg_bios_keyboard);
            r.check(&msg::G_MSG_SMALL_MEMORY, r.g.game.cfg_lowmem);
            let (names, used) = pointer_names(r.g);
            r.choice_of(&msg::G_MSG_POINTER, pointer_option_enabled, used, int(names.len()), &names);
            let rate = r.g.gfxvars.cfg_mouse_rate;
            r.spinner(r.g.exe.pointed(&msg::G_MSG_MOUSE_RATE), mouse_present, rate, [0.1, 5.0, 0.5], 1);
            r.number(&msg::G_MSG_FIRING_DELAY, r.g.game.cfg_fire_delay, [0.0, 500.0, 5.0], 0);
            r.number(&msg::G_MSG_FALLING_DELAY, r.g.game.cfg_falling_delay, [0.0, 1000.0, 5.0], 0);
        }
        2 => {
            r.number(&msg::G_MSG_INTEREST_RATE, r.g.game.cfg_interest_rate, [0.0, 0.3, 0.01], 2);
            r.number(&msg::G_MSG_INITIAL_CASH, r.g.game.cfg_initial_cash, [0.0, 1_000_000.0, 5000.0], 0);
            r.check(&msg::G_MSG_COMPUTERS_BUY, r.g.game.cfg_computers_buy);
            r.check(&msg::G_MSG_FREE_MARKET, r.g.game.cfg_free_market);
            r.choice(&msg::G_MSG_SCORING_MODE, r.g.game.cfg_scoring.to_int(), 3, G_NAMES_SCORING);
        }
        3 => {
            r.number(&msg::G_MSG_AIR_VISCOSITY, r.g.game.cfg_air_viscosity, [0.0, 20.0, 1.0], 0);
            r.number(&msg::G_MSG_GRAVITY, r.g.game.cfg_gravity, [0.05, 10.0, 0.1], 1);
            let suspend = 100.0 - f64::from(r.g.game.cfg_suspend_dirt_inv);
            r.number(&msg::G_MSG_SUSPEND_DIRT, suspend, [0.0, 100.0, 5.0], 0);
            r.check(&msg::G_MSG_TANKS_FALL, r.g.game.cfg_falling_tanks);
            r.number(&msg::G_MSG_BORDERS_EXTEND, r.g.game.cfg_edges_extend, [0.0, 10000.0, 5.0], 0);
            r.choice(&msg::G_MSG_EFFECT_OF_WALLS, r.g.game.cfg_elastic.to_int(), 8, G_NAMES_WALLS);
        }
        4 => {
            let sky = r.g.game.cfg_sky.to_int();
            r.choice_of(&msg::G_MSG_SKY, sky_option_enabled, sky, 8, &texts(r.g, G_SKY_NAMES));
            r.number(&msg::G_MSG_MAX_WIND, r.g.game.cfg_max_wind, [0.0, 500.0, 5.0], 0);
            r.check(&msg::G_MSG_CHANGING_WIND, r.g.game.cfg_changing_wind);
            r.check(&msg::G_MSG_HOSTILE, r.g.game.cfg_hostile_environment);
            r.number(&msg::G_MSG_BUMPINESS, r.g.game.cfg_land1, [0.0, 100.0, 2.0], 0);
            r.number(&msg::G_MSG_SLOPE, r.g.game.cfg_land2, [0.0, 100.0, 2.0], 0);
            r.check(&msg::G_MSG_FLATTEN, r.g.game.cfg_flatland);
            r.check(&msg::G_MSG_RANDOM_LAND, r.g.game.cfg_random_land);
            r.spinner(r.g.exe.text(&at::LIT_01), dialog_ok, r.g.game.cfg_mtn_percent, [0.0, 100.0, 2.0], 0);
        }
        5 => {
            r.choice(&msg::G_MSG_MODE, r.g.game.cfg_play_mode.to_int(), 3, G_NAMES_PLAY_MODE);
            r.choice(&msg::G_MSG_TEAMS, r.g.game.cfg_team_mode.to_int(), 4, G_NAMES_TEAMS);
            r.check(&msg::G_MSG_STATUS_BAR, r.g.game.cfg_status_bar);
            r.choice(&msg::G_MSG_PLAY_ORDER, r.g.game.cfg_play_order.to_int(), 4, G_NAMES_PLAY_ORDER);
            r.check(&msg::G_MSG_FAST_COMPUTERS, r.g.game.cfg_fast_computers);
            r.choice(&msg::G_MSG_TALKING_TANKS, r.g.game.cfg_talking_tanks.to_int(), 3, G_NAMES_TALKING);
            r.number(&msg::G_MSG_TALK_PROBABILITY, r.g.game.cfg_talk_probability, [0.0, 100.0, 5.0], 0);
            r.file_name(&msg::G_MSG_ATTACK_FILE, &r.g.mainmenu.cfg_attack_comments.clone());
            r.file_name(&msg::G_MSG_DIE_FILE, &r.g.mainmenu.cfg_die_comments.clone());
            dialog_align_text_fields(r.g, w);
        }
        6 => {
            r.number(&msg::G_MSG_ARMS_LEVEL, r.g.game.cfg_arms, [0.0, 4.0, 1.0], 0);
            r.choice(&msg::G_MSG_BOMB_ICON, r.g.game.cfg_bomb_icon.to_int(), 3, G_NAMES_BOMB_ICON);
            r.check(&msg::G_MSG_TUNNELING, r.g.game.cfg_tunnelling);
            r.choice(&msg::G_MSG_SCALE, r.g.game.cfg_explosion_scale.to_int(), 3, G_NAMES_SCALE);
            r.check(&msg::G_MSG_TRACE_PATHS, r.g.game.cfg_trace);
            r.check(&msg::G_MSG_EXTRA_DIRT, r.g.game.cfg_extra_dirt);
            r.check(&msg::G_MSG_USELESS_ITEMS, r.g.game.cfg_useless_items);
        }
        _ => {}
    }
}

/// Takes the settings from the widgets of submenu `n`; true if one of them has changed.
fn take_settings(g: &mut Game, w: DialogId, n: i16) -> bool {
    let widgets: Vec<_> = g[w].widgets.iter().map(|i| g[*i].clone()).collect();
    let value = |i: usize| widgets[i].value;
    let flag = |i: usize| widgets[i].value != 0;
    let number = |i: usize| widgets[i].number;
    let c = &mut g.game;
    match n {
        0 => set(flag(0), &mut g.gfxvars.cfg_sound) | set(FlySound::from_int(value(1)), &mut c.cfg_fly_sound),
        1 => {
            let used = pointer_names(g).1;
            let (c, v) = (&mut g.game, &mut g.gfxvars);
            let mut changed = set(value(0), &mut g.mainmenu.cfg_graphics_mode_saved)
                | set(flag(1), &mut g.keyboard.cfg_bios_keyboard)
                | set(flag(2), &mut c.cfg_lowmem)
                | set(number(4), &mut v.cfg_mouse_rate)
                | set_int(number(5), &mut c.cfg_fire_delay)
                | set_int(number(6), &mut c.cfg_falling_delay);
            v.mouse_scale_x = (x87(v.cfg_mouse_rate) * x87(v.pixel_aspect)).into();
            if value(3) != used {
                changed = true;
                v.use_mouse = value(3) == 1 && v.mouse_present;
                v.use_joystick = value(3) > 0 && !v.use_mouse;
                pointer_enable(g, value(3) > 0);
            }
            changed
        }
        2 => {
            let cash = number(1) != f64::from(c.cfg_initial_cash);
            if cash {
                c.cfg_initial_cash = i32::try_from(x87(number(1)).trunc()).unwrap_or(i32::MIN);
            }
            cash | set(number(0), &mut c.cfg_interest_rate)
                | set(flag(2), &mut c.cfg_computers_buy)
                | set(flag(3), &mut c.cfg_free_market)
                | set(Scoring::from_int(value(4)), &mut c.cfg_scoring)
        }
        3 => {
            let viscosity = set_int(number(0), &mut c.cfg_air_viscosity);
            if viscosity {
                c.air_drag = air_drag(c.cfg_air_viscosity);
            }
            // whole numbers up to 100: the difference is exact
            viscosity
                | set(number(1), &mut c.cfg_gravity)
                | set_int(100.0 - number(2), &mut c.cfg_suspend_dirt_inv)
                | set(flag(3), &mut c.cfg_falling_tanks)
                | set_int(number(4), &mut c.cfg_edges_extend)
                | set(Walls::from_int(value(5)), &mut c.cfg_elastic)
        }
        4 => {
            set(Sky::from_int(value(0)), &mut c.cfg_sky)
                | set_int(number(1), &mut c.cfg_max_wind)
                | set(flag(2), &mut c.cfg_changing_wind)
                | set(flag(3), &mut c.cfg_hostile_environment)
                | set_int(number(4), &mut c.cfg_land1)
                | set_int(number(5), &mut c.cfg_land2)
                | set(flag(6), &mut c.cfg_flatland)
                | set(flag(7), &mut c.cfg_random_land)
                | set(number(8), &mut c.cfg_mtn_percent)
        }
        5 => {
            set(PlayMode::from_int(value(0)), &mut c.cfg_play_mode)
                | set(TeamMode::from_int(value(1)), &mut c.cfg_team_mode)
                | set(flag(2), &mut c.cfg_status_bar)
                | set(PlayOrder::from_int(value(3)), &mut c.cfg_play_order)
                | set(flag(4), &mut c.cfg_fast_computers)
                | set(Talking::from_int(value(5)), &mut c.cfg_talking_tanks)
                | set_int(number(6), &mut c.cfg_talk_probability)
                | set(widgets[7].text.clone(), &mut g.mainmenu.cfg_attack_comments)
                | set(widgets[8].text.clone(), &mut g.mainmenu.cfg_die_comments)
        }
        6 => {
            set_int(number(0), &mut c.cfg_arms)
                | set(BombIcon::from_int(value(1)), &mut c.cfg_bomb_icon)
                | set(flag(2), &mut c.cfg_tunnelling)
                | set(BlastScale::from_int(value(3)), &mut c.cfg_explosion_scale)
                | set(flag(4), &mut c.cfg_trace)
                | set(flag(5), &mut c.cfg_extra_dirt)
                | set(flag(6), &mut c.cfg_useless_items)
        }
        _ => false,
    }
}

/// How much of its speed a shot keeps: C `1.0 - cfg_air_viscosity / 10000.0`
pub fn air_drag(viscosity: i16) -> f64 {
    (x87(1.0) - x87(viscosity) / x87(10000.0)).into()
}

/// `run_settings_submenu` (44ed:01af)
pub fn run_settings_submenu(g: &mut Game, menu: DialogId, button: i16) -> Outcome {
    let n = g.widget(menu, button).value;
    dialog_dim_others(g, menu, button, true);
    let w = dialog_create(g, 110, 50, 310, 140);
    add_settings(g, w, n);
    dialog_fit_size(g, w, 10);
    dialog_center(g, w, 100, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    dialog_align_right_column(g, w);
    g[w].f0c = true;
    dialog_run(g, w, true);
    let changed = take_settings(g, w, n);
    dialog_destroy(g, w);
    dialog_dim_others(g, menu, button, false);
    note_change(g, menu, changed);
    if g.mainmenu.cfg_graphics_mode_saved != g.gfxvars.graphics_mode {
        debug_printf(g, g.exe.text(&at::LIT_02));
    }
    Outcome::Stay
}

/// `settings_unsaved` (44ed:16ec)
fn settings_unsaved(g: &mut Game) -> bool {
    g.mainmenu.settings_unsaved
}

// icon_grid_draw (44ed:1701) and icon_grid_dialog (44ed:1789) have no caller.

/// The widgets of the main menu
fn add_main_menu(g: &mut Game, menu: DialogId, left: i16, top: i16) {
    let row = g.exe.all(&at::G_MENU_SPACING)[usize::from(g.mainmenu.small_menu != 0)];
    dialog_add_button(g, menu, left, top, 80, -1, g.exe.pointed(&msg::G_MSG_START), OK, 1, menu_start_clicked);
    let players = f64::from(g.game.cfg_maxplayers);
    let label = g.exe.pointed(&msg::G_MSG_PLAYERS);
    dialog_add_spinner(g, menu, left, row + top, label, OK, players, 2.0, 10.0, 1.0, 0);
    let rounds = f64::from(g.game.cfg_maxrounds);
    let label = g.exe.pointed(&msg::G_MSG_ROUNDS);
    dialog_add_spinner(g, menu, left, row * 2 + top, label, OK, rounds, 5.0, 1000.0, 5.0, 0);
    let submenus = [
        msg::G_MSG_SOUND_MENU,
        msg::G_MSG_HARDWARE_MENU,
        msg::G_MSG_ECONOMICS_MENU,
        msg::G_MSG_PHYSICS_MENU,
        msg::G_MSG_LANDSCAPE_MENU,
        msg::G_MSG_OPTIONS_MENU,
        msg::G_MSG_WEAPONS_MENU,
    ];
    let open: Action = run_settings_submenu;
    for (n, text) in (0..).zip(&submenus) {
        dialog_add_button(g, menu, left, row * (n + 3) + top, -1, -1, g.exe.pointed(text), OK, n, open);
    }
    let text = g.exe.pointed(&msg::G_MSG_SAVE_CHANGES);
    dialog_add_button(g, menu, left, row * 10 + top, -1, -1, text, Some(settings_unsaved), 1, menu_save_clicked);
}

/// The land in the frame beside the menu. The original sets `LAND1`, `LAND2` and `FLATLAND` for it, but no land uses them.
fn paint_land(g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
    let mut mountain = None;
    if g.game.mountains_available != 0 {
        mountain.insert(ScannedMountain::default()).choose_random(g);
    } else {
        pick_dirt_color(g);
        set_dirt_color_mask(g, 0);
    }
    let sky = g.game.cfg_sky;
    if g.gfxvars.color_count >= 256 {
        g.game.cfg_sky = Sky::Sunset;
    }
    g.mainmenu.quiet_sky = true;
    match mountain {
        Some(mut land) => land.paint(g, left, bottom, right, top),
        None => DefaultLand::default().paint(g, left, bottom, right, top),
    }
    g.game.cfg_sky = sky;
    g.mainmenu.quiet_sky = false;
    sky_restore_random(g);
}

/// Title, version and copyright, in the middle of the part right of `x`
fn draw_main_menu_texts(g: &mut Game, x: i16) {
    let right = g.gfxvars.screen_right;
    let middle = |width: i16| (right - x - width) / 2 + x;
    let centered = |g: &mut Game, y: i16, text: &[u8]| {
        let x = middle(text_width(g, text));
        draw_text(g, x, y, text);
    };
    let low = g.gfxvars.screen_bottom < 210;
    let title = g.exe.pointed(&msg::G_MSG_PROGRAM);
    let width = text_width(g, title) * 2 + 4;
    draw_title_text(g, middle(width), if g.gfxvars.screen_bottom < 200 { 2 } else { 11 }, title);
    centered(g, if low { 27 } else { 41 }, g.exe.pointed(&msg::G_MSG_SUBTITLE));
    centered(g, if low { 52 } else { 71 }, g.exe.text(&at::LIT_05));
    set_draw_color(g, g.gfxvars.color_black);
    let mut y = g.gfxvars.screen_bottom - 20;
    let copyright = g.exe.text(&at::LIT_07);
    if right - x - 10 < text_width(g, copyright) {
        y -= 13;
        centered(g, y, g.exe.text(&at::LIT_08));
        centered(g, y + 13, g.exe.text(&at::LIT_09));
    } else {
        centered(g, y, copyright);
    }
    let version = [g.exe.pointed(&msg::G_MSG_VERSION).into(), g.exe.text(&at::LIT_11).into()];
    g.game.text_buffer = format(g.exe.text(&at::LIT_10), &version);
    centered(g, y - 13, &g.game.text_buffer.clone());
}

/// `run_main_menu` (44ed:1870)
pub fn run_main_menu(g: &mut Game) {
    let (right, bottom) = (g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    let small = bottom <= 200;
    g.mainmenu.small_menu = small.into();
    (g.mainmenu.menu_ecd4, g.mainmenu.menu_ecd6) = if small { (4, 0) } else { (5, 4) };
    let (left, top) = if small { (5, 5) } else { (12, 15) };
    g.mainmenu.cfg_graphics_mode_saved = g.gfxvars.graphics_mode;
    let menu = dialog_create(g, 0, 0, 100, bottom);
    g[menu].f0e = false;
    g[menu].after_action = Some(main_menu_changed);
    add_main_menu(g, menu, left, top);
    let x = right_edge(g, menu, &[Kind::Button, Kind::Spinner]) + left;
    g[menu].x2 = x;
    let two_lines = text_width(g, g.exe.text(&at::LIT_04)) > right - x - 10;
    let foot = if two_lines { 50 } else { 36 };
    draw_raised_box(g, 0, 0, right, bottom, g.gfxvars.color_panel);
    draw_sunken_frame(g, x, 6, right - 6, bottom - foot);
    paint_land(g, x + 1, bottom - foot - 1, right - 7, 7);
    draw_main_menu_texts(g, x);
    g[menu].f0c = true;
    g[menu].f0a = true;
    let old_mode = kb_set_mode(g, 1);
    dialog_run(g, menu, false);
    kb_set_mode(g, old_mode);
    dialog_destroy(g, menu);
    if !g.gfxvars.cfg_sound {
        g.game.cfg_fly_sound = FlySound::None;
    }
    if g.game.cfg_bomb_icon == BombIcon::Invisible {
        g.game.cfg_bomb_icon = BombIcon::Small;
        g.game.invisible_shots = true;
    }
}

// init_option_strings (44ed:2058) fills the tables of names at the start; the compiler has made it.
