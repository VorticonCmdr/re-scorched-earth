//! The panel that moves the tank (`tankpanel.c`, segment 3667).

use crate::choosetarget::{wait_for_no_button, wait_for_no_key};
use crate::draw3d::draw_raised_box;
use crate::drawtank::{draw_all_tanks, draw_tank, erase_tank, update_barrel};
use crate::droptanks::drop_tanks;
use crate::exe::addresses::{messages, tankpanel as at};
use crate::exe::{At, Exe, Text};
use crate::font::draw_text;
use crate::initgfx::set_draw_color;
use crate::keyboard::{NO_KEY, kb_poll_scan};
use crate::platform::printf::format;
use crate::player::{PlayerId, player_fuel, player_set_angle, player_use_fuel, tank_can_move};
use crate::pointer::{pointer_get, pointer_hide, pointer_show, pointer_update};
use crate::projectiles::settle_after_shot;
use crate::savearea::{SaveArea, restore_screen_area, save_screen_area};
use crate::speaker::{beep, speaker_off};
use crate::state::Game;
use crate::statshld::status_draw_fuel;

pub struct State {
    pub move_dirty: bool,
    pub panel_x: i16,
    pub saved_area: Option<SaveArea>,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { move_dirty: exe.get(&at::G_MOVE_DIRTY) != 0, panel_x: 0, saved_area: None }
    }
}

/// The fuel, also into `g_text_buffer`
fn draw_fuel(g: &mut Game, fmt: &At<Text>) {
    let fuel = player_fuel(g, g.game.current_player);
    let text = format(g.exe.text(fmt), &[g.exe.pointed(&messages::G_MSG_FUEL).into(), fuel.into()]);
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, g.tankpanel.panel_x + 0x18, g.gfxvars.field_top + 5, &text);
    g.game.text_buffer = text;
}

fn remove_panel(g: &mut Game) {
    pointer_hide(g);
    if let Some(area) = g.tankpanel.saved_area.take() {
        restore_screen_area(g, area);
    }
}

/// The scan code for a click: the middle is Esc, the sides are the arrow keys.
fn key_of_click(g: &Game, x: i16, y: i16) -> i16 {
    let x = x - g.tankpanel.panel_x;
    if !(0..=0x14).contains(&(y - g.gfxvars.field_top)) {
        return 0;
    }
    match x {
        0x50..=0x64 => 0x4d,
        0..=0x14 => 0x4b,
        0x15..0x50 => 1,
        _ => 0,
    }
}

/// `tank_move_panel` (3667:0004): moves the tank with the arrow keys until Esc or D
pub fn tank_move_panel(g: &mut Game) {
    let p = g.game.current_player;
    if !tank_can_move(g, p) || player_fuel(g, p) == 0 {
        return;
    }
    let (x, y, panel) = ((g.gfxvars.screen_right - 100) >> 1, g.gfxvars.field_top, g.gfxvars.color_panel);
    g.tankpanel.panel_x = x;
    g.tankpanel.move_dirty = false;
    g.tankpanel.saved_area = Some(save_screen_area(g, x, y, x + 0x70, y + 0x14));
    draw_raised_box(g, x, y, 0x12, 0x14, panel);
    draw_raised_box(g, x + 0x5c, y, 0x12, 0x14, panel);
    draw_raised_box(g, x + 0x13, y, 0x48, 0x14, panel);
    draw_fuel(g, &at::LIT_00);
    draw_move_arrow(g, x + 5, y + 10, -1);
    draw_move_arrow(g, x + 0x69, y + 10, 1);
    pointer_show(g);
    loop {
        wait_for_no_key(g);
        wait_for_no_button(g);
        let key = loop {
            pointer_update(g);
            let key = kb_poll_scan(g);
            if key != NO_KEY && key != 0 {
                break key;
            }
            let (buttons, x, y) = pointer_get(g);
            let key = if buttons == 0 { 0 } else { key_of_click(g, x, y) };
            if key != 0 {
                break key;
            }
        };
        let dir = match key {
            // Esc and D
            1 | 0x20 => {
                remove_panel(g);
                if g.tankpanel.move_dirty {
                    tank_settle_after_move(g);
                }
                draw_all_tanks(g);
                return;
            }
            0x4b => -1,
            0x4d => 1,
            _ => continue,
        };
        let (left, right) = (g.gfxvars.field_left + 9, g.gfxvars.field_right - 9);
        let at_wall = if dir == -1 { g[p].x < left } else { g[p].x > right };
        if player_fuel(g, p) == 0 || at_wall {
            beep(g, 200, 40);
        } else if tank_move_step(g, dir) {
            return;
        }
    }
}

/// `draw_move_arrow` (3667:02dc): from the tip backwards; dir 1 = right
fn draw_move_arrow(g: &mut Game, x: i16, y: i16, dir: i16) {
    for (i, half) in (0..).zip([0, 1, 2, 1, 1, 1, 1]) {
        for dy in -half..=half {
            g.put_pixel(x - i * dir, y + dy, g.gfxvars.color_text);
        }
    }
}

/// The tank at another place
fn place_tank(g: &mut Game, p: PlayerId, x: i16, y: i16, dir: Option<i16>) {
    erase_tank(g, p);
    (g[p].barrel_x, g[p].barrel_y) = (0, 0);
    (g[p].x, g[p].y) = (x, y);
    if let Some(dir) = dir {
        player_set_angle(g, p, dir, g[p].angle);
    }
    update_barrel(g, p);
    draw_tank(g, p, true, false);
}

/// Is there something to stand on? Colours 150 to 169 count too.
fn is_ground(color: i16) -> bool {
    color < 0x69 || (0x96..=0xa9).contains(&color)
}

/// `tank_move_step` (3667:0443): one pixel to the side, up to 3 up or down; true if the tank fell off a ledge.
fn tank_move_step(g: &mut Game, dir: i16) -> bool {
    let p = g.game.current_player;
    let (x, start, half) = (g[p].x + dir, g[p].y, g[p].half_width);
    let edge = g[p].x + half * dir;
    let mut y = start;
    let mut fell = false;
    if g.get_pixel(edge, y) < 0x69 {
        let mut climb = 1;
        y -= 1;
        while g.get_pixel(edge, y) < 0x69 {
            climb += 1;
            y -= 1;
            if climb == 4 {
                return false;
            }
        }
        player_use_fuel(g, p, climb);
    } else {
        while !fell && (-half..=half).filter(|i| is_ground(g.get_pixel(x + i, y + 1))).count() == 0 {
            if y == start + 3 {
                (fell, y) = (true, start);
            } else {
                y += 1;
            }
        }
    }
    player_use_fuel(g, p, 1);
    g.tankpanel.move_dirty = true;
    place_tank(g, p, x, y, Some(dir));
    if g.gfxvars.cfg_sound {
        g.machine.sound(20);
    }
    let (left, top, panel) = (g.tankpanel.panel_x, g.gfxvars.field_top, g.gfxvars.color_panel);
    g.fill_rect(left + 0x18, top + 5, left + 0x59, top + 0x10, panel);
    draw_fuel(g, &at::LIT_01);
    if g.game.cfg_status_bar {
        status_draw_fuel(g, p, true);
    }
    if g.gfxvars.cfg_sound {
        speaker_off(g);
    }
    if fell {
        remove_panel(g);
        drop_tanks(g);
        settle_after_shot(g);
    }
    fell
}

/// `tank_settle_after_move` (3667:06d1): lower the tank until it rests on at least 4 pixels, with a click for each
/// step.
fn tank_settle_after_move(g: &mut Game) {
    let p = g.game.current_player;
    let mut moved = false;
    while g[p].y != g.gfxvars.field_bottom {
        let (x, y, half) = (g[p].x, g[p].y, g[p].half_width);
        if (-half..=half).filter(|i| g.get_pixel(x + i, y + 1) < 0x69).count() >= 4 {
            if moved {
                beep(g, 20, 5);
            }
            return;
        }
        moved = true;
        beep(g, 30, 0);
        place_tank(g, p, x, y + 1, None);
    }
}
