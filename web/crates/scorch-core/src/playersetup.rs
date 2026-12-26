//! The setup screen of each player (`playersetup.cpp`, segment 3014).

use crate::aiplayer::random_name;
use crate::choices::{PlayMode, Sky, TeamMode};
use crate::dialog::{
    DialogId, Enabled, Outcome, dialog_add_button, dialog_add_key, dialog_add_key_field, dialog_add_radio,
    dialog_add_slider, dialog_add_text_field, dialog_borrow_widget, dialog_center, dialog_center_widget_exact,
    dialog_close_action, dialog_copy_rect, dialog_create, dialog_destroy, dialog_fit_size, dialog_ok, dialog_push_key,
    dialog_run, dialog_spread_widgets, dialog_switch_to, dialog_update_enabled, slider_animate_knob, widget_draw,
};
use crate::draw3d::draw_sunken_frame;
use crate::drawicon::draw_small_icon;
use crate::drawtank::{draw_tank, erase_tank, update_barrel};
use crate::exe::addresses::game::G_REGISTERED;
use crate::exe::addresses::messages as msg;
use crate::exe::addresses::playersetup as at;
use crate::exe::{At, Exe, FarPtr};
use crate::font::{draw_text, font_has_char, text_width};
use crate::initgfx::set_draw_color;
use crate::keyboard::kb_set_mode;
use crate::palette::{palette_buffer_set, palette_rotate, palette_write};
use crate::platform::num::{byte, index, int};
use crate::platform::printf::format;
use crate::player::{HIDDEN, Player, PlayerId, next_player, player_init, player_set_angle, player_set_name};
use crate::screenwipe::screen_wipe;
use crate::sky::set_shadow_color;
use crate::speaker::beep;
use crate::state::{Game, Place};
use crate::strutil::print;
use crate::table::Table;
use crate::tankicon::{TankType, draw_tank_icon, tank_type, tank_type_count};
use crate::teams::{configure_teams_dialog, init_teams};
use crate::vgacolor::set_vga_color;

/// Keys of a player in simultaneous play
const KEYS: i16 = 6;
/// The computer types and "Unknown"
const TYPES: i16 = 8;
/// Colour of the tanks in the slider
const TANK_COLOR: i16 = 0xa4;

pub struct State {
    pub setup_last_tank_type: i16,
    pub setup_last_page: i16,
    pub setup_last_computer_type: i16,
    pub setup_done_enabled: bool,
    pub setup_idle_count: i16,
    pub setup_first_page: i16,
    pub setup_is_edit: bool,
    pub setup_done: i16,
    pub setup_height: i16,
    pub setup_type: i16,
    pub setup_keys: Table<i16>,
    pub setup_tank: i16,
    pub setup_page_slider: i16,
    pub setup_name: i16,
    pub setup_dialogs: [Option<DialogId>; 3],
    /// 0 = computer, 1 = human
    pub setup_page: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            setup_last_tank_type: exe.get(&at::G_SETUP_LAST_TANK_TYPE),
            setup_last_page: exe.get(&at::G_SETUP_LAST_PAGE),
            setup_last_computer_type: exe.get(&at::G_SETUP_LAST_COMPUTER_TYPE),
            setup_done_enabled: exe.get(&at::G_SETUP_DONE_ENABLED) != 0,
            setup_idle_count: exe.get(&at::G_SETUP_IDLE_COUNT),
            setup_first_page: exe.get(&at::G_SETUP_FIRST_PAGE),
            setup_is_edit: exe.get(&at::G_SETUP_IS_EDIT) != 0,
            setup_done: 0,
            setup_height: 0,
            setup_type: 0,
            setup_keys: Table::new(6),
            setup_tank: 0,
            setup_page_slider: 0,
            setup_name: 0,
            setup_dialogs: [None; 3],
            setup_page: 0,
        }
    }
}

/// The window of a page
fn page(g: &Game, page: i16) -> DialogId {
    g.playersetup.setup_dialogs[index(page)].expect("the setup screen is open")
}

/// A key of the player, as a `char` of C
fn player_key(g: &Game, p: i16, i: i16) -> i16 {
    g.game.player_keys[p][index(i)].cast_signed().into()
}

/// `key_has_glyph` (3014:000e)
pub fn key_has_glyph(g: &mut Game, key: i16) -> bool {
    font_has_char(g, key)
}

/// `set_setup_background_palette` (3014:0029)
pub fn set_setup_background_palette(g: &mut Game, p: PlayerId) {
    let (red, green, blue) = (g[p].red, g[p].green, g[p].blue);
    for i in 0..40 {
        let level = if i < 20 { i + 5 } else { 44 - i };
        palette_buffer_set(g, i, red * level / 24, green * level / 24, blue * level / 24);
    }
}

/// The size of a tank type. barrel_scale_stub (3014:1bb4), a factor for the barrel, is always 1.0.
const fn set_tank_size(p: &mut Player, t: &TankType) {
    p.barrel_length = t.barrel_length;
    p.turret_dx = t.turret_dx;
    p.turret_dy = t.turret_dy;
    p.half_width = t.half_width;
    p.height = t.height;
}

/// `setup_players` (3014:00d2)
pub fn setup_players(g: &mut Game) {
    for i in 0..g.game.cfg_maxplayers {
        player_init(g, PlayerId::new(i), i);
    }
    set_all_player_palettes(g);
    set_setup_background_palette(g, PlayerId::new(0));
    palette_rotate(g, 180, 40);
    let (right, bottom) = (g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    for (x, color) in (0..=right).step_by(9).zip((180..220).cycle()) {
        g.fill_rect(x, 0, (x + 8).min(right), bottom, color);
    }
    let mut i = 0;
    while let Some(p) = next_player(g, &mut i) {
        let keys = &mut g.game.player_keys[p.index()];
        keys[..index(KEYS)].fill(0);
    }
    let mut i = 0;
    while let Some(p) = next_player(g, &mut i) {
        if g[p].index > 0 {
            set_setup_background_palette(g, p);
        }
        g.game.current_player = p;
        if g[p].tank_type == tank_type_count(g.exe) - 1 {
            g[p].tank_type = 3;
        }
        if !g.visit(Place::PlayerSetup) {
            player_setup_run(g);
        }
        if g.game.leave_game != 0 {
            return;
        }
        let size = tank_type(g.exe, g[p].tank_type);
        set_tank_size(&mut g[p], &size);
    }
    let mut i = 0;
    while let Some(p) = next_player(g, &mut i) {
        while g[p].computer_type > 0 && player_name_taken(g, p) {
            let name = random_name(g);
            player_set_name(g, p, &name);
        }
    }
    if g.game.cfg_team_mode != TeamMode::None {
        g.fill_rect(0, 0, right, bottom, g.gfxvars.color_disabled);
        init_teams(g);
        configure_teams_dialog(g);
    }
}

/// `player_setup_done_enabled` (3014:02fe)
pub fn player_setup_done_enabled(g: &mut Game) -> bool {
    g.playersetup.setup_done_enabled
}

/// `player_setup_draw` (3014:0330)
pub fn player_setup_draw(g: &mut Game, w: DialogId) {
    let p = g.game.current_player;
    set_draw_color(g, g.gfxvars.color_text);
    let of_players = format(g.exe.pointed(&msg::G_MSG_OF_PLAYERS), &[g.game.cfg_maxplayers.into()]);
    g.game.text_buffer2.clone_from(&of_players);
    let player = g.exe.pointed(&msg::G_MSG_PLAYER);
    let number = g[p].index + 1;
    let text = print(g, g.exe.text(&at::LIT_00), &[player.into(), number.into(), (&of_players).into()]);
    let (x1, y1, x2) = (g[w].x1, g[w].y1, g[w].x2);
    draw_text(g, ((x2 - x1 - text_width(g, &text)) >> 1) + x1, y1 + 2, &text);
    draw_sunken_frame(g, x1 + 10, y1 + 15, x2 - 10, y1 + g.playersetup.setup_height);
    if g.playersetup.setup_page == 1 && g.game.cfg_play_mode == PlayMode::Simultaneous {
        let first = g.widget(w, g.playersetup.setup_keys[0]);
        let (x, y) = (first.x1 + x1 - 8, y1 + first.y1);
        draw_text(g, x, y + 1, g.exe.text(&at::LIT_01));
        for i in 0..KEYS {
            let (x, y) = (g.widget(w, g.playersetup.setup_keys[i]).x1 + x1 - 2, y - 14);
            draw_sunken_frame(g, x, y, x + 13, y + 12);
            g.fill_rect(x + 1, y + 1, x + 12, y + 11, g.gfxvars.color_black);
            draw_small_icon(g, x + 2, y + 2, i, g.gfxvars.color_white);
        }
    }
    draw_tank_slider(g, w, p);
    draw_page_slider(g, w);
}

/// All tank types with the barrel at 45 degrees. The original draws a copy of the player; here the player gets the
/// values of the copy, and its own back at the end.
///
/// `player_assign` does not copy the place of the tank and of its barrel, so the first `player_set_angle` removes a barrel
/// at a place that the stack happens to hold. That place was outside the field each time, and then nothing is removed;
/// without a barrel it is the same here.
fn draw_tank_slider(g: &mut Game, w: DialogId, p: PlayerId) {
    let saved = g[p].clone();
    let in_round = std::mem::replace(&mut g.game.in_round, false);
    (g[p].barrel_x, g[p].barrel_y) = (0, 0);
    player_set_angle(g, p, 1, 45);
    g.game.in_round = in_round;
    let slider = g.widget(w, g.playersetup.setup_tank);
    let (left, top, positions) = (g[w].x1, g[w].y1 + slider.y1, slider.positions.clone());
    draw_text(g, slider.x1 + left - 8, top + 15, g.exe.text(&at::LIT_02));
    set_vga_color(g, TANK_COLOR, saved.red, saved.green, saved.blue);
    let count = tank_type_count(g.exe);
    for i in 0..count {
        let (x, y) = (positions[i] + left, top + 11);
        draw_sunken_frame(g, x - 6, y - 12, x + 7, y + 2);
        let allowed = positions[count + i] == 1;
        let color = if allowed { g.gfxvars.color_black } else { g.gfxvars.color_disabled };
        g.fill_rect(x - 5, y - 11, x + 6, y + 1, color);
        let size = tank_type(g.exe, i);
        let tank = &mut g[p];
        (tank.x, tank.y, tank.barrel_x, tank.barrel_y, tank.tank_type) = (x, y, 0, 0, i);
        set_tank_size(tank, &size);
        update_barrel(g, p);
        let tank = g[p].clone();
        draw_tank_icon(g, &tank, x, y, TANK_COLOR);
    }
    g[p] = saved;
}

/// The pictures for "computer" and "human"
fn draw_page_slider(g: &mut Game, w: DialogId) {
    let slider = g.widget(w, g.playersetup.setup_page_slider);
    let (left, y, positions) = (g[w].x1, g[w].y1 + slider.y1 + 12, slider.positions.clone());
    let (black, white, disabled) = (g.gfxvars.color_black, g.gfxvars.color_white, g.gfxvars.color_disabled);
    for (i, icon) in [(0, 11), (1, 10)] {
        let x = positions[i] + left;
        draw_sunken_frame(g, x - 7, y - 12, x + 7, y + 2);
        let (back, color) = if positions[i + 2] != 0 { (black, white) } else { (disabled, black) };
        g.fill_rect(x - 6, y - 11, x + 6, y + 1, back);
        draw_small_icon(g, x - 5, y - 10, icon, color);
    }
}

/// `player_setup_idle` (3014:0860)
pub fn player_setup_idle(g: &mut Game) -> bool {
    g.playersetup.setup_idle_count += 1;
    if g.playersetup.setup_idle_count > 100 || g.gfxvars.use_joystick {
        palette_rotate(g, 180, 40);
        g.playersetup.setup_idle_count = 0;
    }
    false
}

/// What is in the key fields of the page for humans
fn chosen_keys(g: &Game) -> impl Iterator<Item = i16> {
    let w = page(g, 1);
    (0..KEYS).map(move |i| g.widget(w, g.playersetup.setup_keys[i]).value)
}

/// `player_setup_keys_complete` (3014:0899)
#[must_use]
pub fn player_setup_keys_complete(g: &Game) -> bool {
    chosen_keys(g).all(|key| key != 0)
}

/// `is_unregistered` (3014:08d8): humans cannot take the last tank type then
#[must_use]
pub fn is_unregistered(g: &Game) -> bool {
    g.exe.get(&G_REGISTERED) == 0
}

/// `player_setup_after_action` (3014:08f8)
pub fn player_setup_after_action(g: &mut Game, w: DialogId) -> Outcome {
    let mut w = w;
    let new_page = g.widget(w, g.playersetup.setup_page_slider).value;
    if new_page != g.playersetup.setup_page {
        let old_page = std::mem::replace(&mut g.playersetup.setup_page, new_page);
        w = page(g, new_page);
        let old = &g[page(g, old_page)];
        let (x1, y1, x2, y2) = (old.x1, old.y1, old.x2, old.y2);
        let d = &mut g[w];
        (d.x1, d.y1, d.x2, d.y2) = (x1, y1, x2, y2);
        if is_unregistered(g) {
            allow_last_tank(g, w, old_page);
        }
        g.fill_rect(x1 + 11, y1 + 14, x2 - 11, y1 + g.playersetup.setup_height - 1, g.gfxvars.color_panel);
        dialog_switch_to(g, w);
        player_setup_draw(g, w);
        for i in 0..int(g[w].widgets.len()) {
            let enabled = g.widget(w, i).is_enabled.is_none_or(|is_enabled| is_enabled(g));
            g.widget_mut(w, i).enabled = enabled;
            widget_draw(g, w, i);
        }
    }
    let enabled = g.playersetup.setup_page != 1
        || (!g.widget(w, g.playersetup.setup_name).text.is_empty()
            && (g.game.cfg_play_mode != PlayMode::Simultaneous || player_setup_keys_complete(g)));
    if enabled != g.playersetup.setup_done_enabled {
        g.playersetup.setup_done_enabled = enabled;
        dialog_update_enabled(g, w);
    }
    Outcome::Stay
}

/// The last tank type is only for computer players. A human who has it gets the one before it.
fn allow_last_tank(g: &mut Game, w: DialogId, old_page: i16) {
    let count = tank_type_count(g.exe);
    let (left, top, human) = (g[w].x1, g[w].y1, g.playersetup.setup_page == 1);
    let slider = g.playersetup.setup_tank;
    let tank = g.widget_mut(w, slider);
    let was_allowed = std::mem::replace(&mut tank.positions[count + count - 1], i16::from(!human)) == 1;
    if human && was_allowed && tank.value == count - 1 {
        let (from, to, y) = (tank.positions[count - 1], tank.positions[count - 2], tank.y2);
        if old_page == 0 {
            slider_animate_knob(g, from + left, to + left, top + y - 7);
        }
        g.widget_mut(w, slider).value = count - 2;
    }
}

/// `player_setup_key_allowed` (3014:0c11): refuses a key that is in use
pub fn player_setup_key_allowed(g: &mut Game, key: i16) -> bool {
    let of_others = (0..g.game.cfg_maxplayers)
        .filter(|p| g.game.players[*p].computer_type == 0)
        .any(|p| (0..KEYS).any(|i| player_key(g, p, i) == key));
    let used = of_others || chosen_keys(g).any(|k| k == key);
    if used {
        beep(g, 200, 40);
    }
    !used
}

/// `widest_computer_type_name` (3014:0ca5)
#[must_use]
pub fn widest_computer_type_name(g: &Game, names: &[&[u8]]) -> i16 {
    names.iter().map(|name| text_width(g, name)).max().unwrap_or_default().max(0)
}

/// Both pages, as wide as the wider one
fn create_pages(g: &mut Game, f0c: bool) {
    let width = |g: &Game, w: DialogId| g[w].x2 - g[w].x1;
    for i in 0..2 {
        let w = player_setup_create(g, i);
        g.playersetup.setup_dialogs[index(i)] = Some(w);
        g[w].f0c |= f0c;
    }
    let (first, second) = (page(g, 0), page(g, 1));
    let widest = if width(g, second) > width(g, first) { second } else { first };
    dialog_copy_rect(g, first, widest);
    dialog_copy_rect(g, second, widest);
    dialog_center_widget_exact(g, first, g.playersetup.setup_tank);
    let pair = [g.playersetup.setup_page_slider, g.playersetup.setup_done];
    dialog_spread_widgets(g, first, &pair);
    if g.game.cfg_play_mode == PlayMode::Simultaneous {
        let keys = g.playersetup.setup_keys.clone();
        dialog_spread_widgets(g, second, &keys);
    }
}

fn destroy_pages(g: &mut Game) {
    dialog_destroy(g, page(g, 0));
    dialog_destroy(g, page(g, 1));
}

/// The value of a slider or the radio buttons of page 0
fn chosen(g: &Game, widget: i16) -> i16 {
    g.widget(page(g, 0), widget).value
}

/// Takes the computer type. "Unknown" is a random one. A fault of the original: with `keep`, a player who was
/// "Unknown" already gets type 8, which does not exist.
fn take_computer_type(g: &mut Game, p: PlayerId, keep: bool) {
    let kind = chosen(g, g.playersetup.setup_type) + 1;
    g[p].computer_type = kind;
    if kind != TYPES {
        g[p].type_hidden = kind - 1;
    } else if !keep || g[p].type_hidden != HIDDEN {
        g[p].type_hidden = HIDDEN;
        g[p].computer_type = g.random.random_below(7) + 1;
    }
}

fn take_human(g: &mut Game, p: PlayerId) {
    g[p].computer_type = 0;
    if g.game.cfg_play_mode == PlayMode::Simultaneous {
        let keys: Vec<u8> = chosen_keys(g).map(byte).collect();
        let i = g[p].index;
        g.game.player_keys[i][..keys.len()].copy_from_slice(&keys);
    }
}

/// `player_setup_run` (3014:0cee)
pub fn player_setup_run(g: &mut Game) {
    let p = g.game.current_player;
    g.playersetup.setup_height = 73;
    g.playersetup.setup_done_enabled = g.playersetup.setup_first_page == 0;
    g.playersetup.setup_page = g.playersetup.setup_first_page;
    create_pages(g, true);
    let name_field = g.playersetup.setup_name;
    if g.playersetup.setup_page == 1 {
        dialog_push_key(g, g.widget(page(g, 1), name_field).hotkey);
    }
    let old_mode = kb_set_mode(g, 1);
    dialog_run(g, page(g, g.playersetup.setup_page), false);
    kb_set_mode(g, old_mode);
    let d = &g[page(g, 0)];
    let (x1, y1, x2, y2) = (d.x1, d.y1, d.x2, d.y2);
    screen_wipe(g, x1 + 3, y1 + 3, x2 - 3, y2 - 3);
    g.playersetup.setup_first_page = g.playersetup.setup_page;
    let mut name = g.widget(page(g, 1), name_field).text.clone();
    if g.playersetup.setup_page == 0 {
        take_computer_type(g, p, false);
        if name.is_empty() {
            name = random_name(g);
        }
        player_set_name(g, p, &name);
        g[p].target = None;
        g.playersetup.setup_last_computer_type = chosen(g, g.playersetup.setup_type);
    } else {
        player_set_name(g, p, &name);
        take_human(g, p);
    }
    let tank = chosen(g, g.playersetup.setup_tank);
    g[p].tank_type = tank;
    g.playersetup.setup_last_tank_type = tank;
    g.playersetup.setup_last_page = chosen(g, g.playersetup.setup_page_slider);
    destroy_pages(g);
}

/// `player_setup_edit` (3014:10bd): the same screen for reassigning players. The original never clears
/// `g_setup_is_edit`, so the setup of the next game shows the values that the players have.
pub fn player_setup_edit(g: &mut Game, p: PlayerId) {
    let old = std::mem::replace(&mut g.game.current_player, p);
    g.playersetup.setup_is_edit = true;
    g.playersetup.setup_height = 73;
    g.playersetup.setup_done_enabled = true;
    g.playersetup.setup_page = i16::from(g[p].computer_type == 0);
    create_pages(g, false);
    kb_set_mode(g, 1);
    dialog_run(g, page(g, g.playersetup.setup_page), true);
    kb_set_mode(g, 0);
    let name = g.widget(page(g, 1), g.playersetup.setup_name).text.clone();
    player_set_name(g, p, &name);
    if g.playersetup.setup_page == 0 {
        g.playersetup.setup_last_computer_type = chosen(g, g.playersetup.setup_type);
        take_computer_type(g, p, true);
        g[p].target = None;
    } else {
        take_human(g, p);
    }
    let tank = chosen(g, g.playersetup.setup_tank);
    if tank != g[p].tank_type && g[p].alive && g.game.in_round {
        erase_tank(g, p);
        let size = tank_type(g.exe, tank);
        g[p].tank_type = tank;
        set_tank_size(&mut g[p], &size);
        g[p].barrel_x = 0;
        g[p].barrel_y = 0;
        update_barrel(g, p);
        draw_tank(g, p, true, false);
    }
    destroy_pages(g);
    g.game.current_player = old;
}

/// `player_setup_create` (3014:14cb): page 1 borrows the shared widgets of page 0
pub fn player_setup_create(g: &mut Game, page: i16) -> DialogId {
    let p = g.game.current_player;
    let edit = g.playersetup.setup_is_edit;
    let w = dialog_create(g, 0, 0, 0, 0);
    g[w].after_action = Some(player_setup_after_action);
    g[w].f0a = true;
    if page == 0 {
        add_page_slider(g, w);
        let (y, done) = (g.playersetup.setup_height + 47, g.exe.pointed(&msg::G_MSG_DONE));
        let enabled: Option<Enabled> = Some(player_setup_done_enabled);
        g.playersetup.setup_done = dialog_add_button(g, w, 100, y, -1, -1, done, enabled, 1, dialog_close_action);
    } else {
        borrow(g, w, g.playersetup.setup_page_slider);
        borrow(g, w, g.playersetup.setup_done);
    }
    dialog_add_key(g, w, 13, Some(player_setup_done_enabled), g.playersetup.setup_done, dialog_close_action);
    dialog_add_key(g, w, 9, Some(dialog_ok), g.playersetup.setup_page_slider, dialog_close_action);
    if page == 0 {
        add_tank_slider(g, w);
        add_types(g, w);
    } else {
        borrow(g, w, g.playersetup.setup_tank);
        let label = print(g, g.exe.text(&at::LIT_05), &[g.exe.pointed(&msg::G_MSG_NAME).into()]);
        let name = if edit { g[p].name.clone() } else { Vec::new() };
        let ok: Option<Enabled> = Some(dialog_ok);
        g.playersetup.setup_name = dialog_add_text_field(g, w, 15, 20, &label, ok, &name, Some(key_has_glyph), 15);
        if g.game.cfg_play_mode == PlayMode::Simultaneous {
            for i in 0..KEYS {
                let key = if edit { player_key(g, g[p].index, i) } else { 0 };
                let field = dialog_add_key_field(g, w, i * 19 + 15, 55, ok, key, Some(player_setup_key_allowed));
                g.playersetup.setup_keys[i] = field;
            }
            let first = g.playersetup.setup_keys[0];
            g.widget_mut(w, first).hotkey = b's'.into();
        }
    }
    g[w].on_draw = Some(player_setup_draw);
    if !edit {
        g[w].on_idle = Some(player_setup_idle);
    }
    dialog_fit_size(g, w, 10);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    w
}

fn borrow(g: &mut Game, w: DialogId, i: i16) {
    dialog_borrow_widget(g, w, page(g, 0), i);
}

fn add_page_slider(g: &mut Game, w: DialogId) {
    let s = &g.playersetup;
    let (y, value) = (s.setup_height + 55, if s.setup_is_edit { s.setup_page } else { s.setup_last_page });
    let i = dialog_add_slider(g, w, 2, &[10, 35, 1, 1], y, Some(dialog_ok), value, g.exe.text(&at::LIT_03));
    g.widget_mut(w, i).y1 -= 17;
    g.playersetup.setup_page_slider = i;
}

fn add_tank_slider(g: &mut Game, w: DialogId) {
    let s = &g.playersetup;
    let count = tank_type_count(g.exe);
    let without_last = s.setup_page == 1 && is_unregistered(g);
    let allowed = (0..count).map(|i| i16::from(i != count - 1 || !without_last));
    let positions: Vec<i16> = (0..count).map(|i| i * 25 + 10).chain(allowed).collect();
    let value = if s.setup_is_edit { g[g.game.current_player].tank_type } else { s.setup_last_tank_type };
    let (y, label) = (s.setup_height + 27, g.exe.text(&at::LIT_04));
    let i = dialog_add_slider(g, w, count, &positions, y, Some(dialog_ok), value, label);
    g.widget_mut(w, i).y1 -= 16;
    g.playersetup.setup_tank = i;
}

fn add_types(g: &mut Game, w: DialogId) {
    const NAMES: [&At<FarPtr>; 8] = [
        &msg::G_MSG_MORON_BUTTON,
        &msg::G_MSG_SHOOTER_BUTTON,
        &msg::G_MSG_POOLSHARK_BUTTON,
        &msg::G_MSG_TOSSER_BUTTON,
        &msg::G_MSG_CHOOSER_BUTTON,
        &msg::G_MSG_SPOILER_BUTTON,
        &msg::G_MSG_CYBORG_BUTTON,
        &msg::G_MSG_UNKNOWN_BUTTON,
    ];
    let names = NAMES.map(|name| g.exe.pointed(name));
    let column = widest_computer_type_name(g, &names) + 10;
    let positions: Vec<i16> = (0..TYPES).flat_map(|i| [i / 3 * column + 20, i % 3 * 15 + 20]).collect();
    let q = &g[g.game.current_player];
    let value = if !g.playersetup.setup_is_edit || q.computer_type == 0 {
        g.playersetup.setup_last_computer_type
    } else if q.type_hidden == HIDDEN {
        TYPES - 1
    } else {
        q.type_hidden
    };
    let i = dialog_add_radio(g, w, TYPES, &positions, &names, Some(dialog_ok), value);
    g.playersetup.setup_type = i;
}

/// Colour `i` of the 8 colours of a player
const fn player_color(p: &Player, i: i16) -> [i16; 3] {
    match i {
        5 => [63, 63, 63],
        7 => [30, 30, 30],
        _ => [p.red, p.green, p.blue],
    }
}

/// `set_player_palette` (3014:19e5)
pub fn set_player_palette(g: &mut Game, p: PlayerId) {
    for i in 0..8 {
        let [red, green, blue] = player_color(&g[p], i);
        palette_buffer_set(g, i, red, green, blue);
    }
    palette_write(g, g[p].color, 8);
}

/// `set_all_player_palettes` (3014:1a52)
pub fn set_all_player_palettes(g: &mut Game) {
    for i in 0..80 {
        if g.game.cfg_sky == Sky::Black {
            palette_buffer_set(g, i, 0, 0, 0);
        } else {
            let [red, green, blue] = player_color(&g.game.players[i / 8], i % 8);
            set_shadow_color(g, i, red, green, blue, 0);
            palette_buffer_set(g, i, red, green, blue);
        }
    }
    palette_write(g, 0, 80);
}

/// `player_name_taken` (3014:1b47)
#[must_use]
pub fn player_name_taken(g: &Game, p: PlayerId) -> bool {
    (0..g.game.cfg_maxplayers)
        .map(PlayerId::new)
        .any(|other| other != p && g[other].name.eq_ignore_ascii_case(&g[p].name))
}
