//! Retreat (`retreat.c`, segment 3ef5).

use crate::choices::PlayMode;
use crate::dialog::{
    DialogId, Outcome, dialog_add_button, dialog_add_label, dialog_center, dialog_center_widget, dialog_create,
    dialog_destroy, dialog_fit_size, dialog_ok, dialog_run, dialog_spread_widgets,
};
use crate::drawtank::erase_tank;
use crate::exe::Exe;
use crate::exe::addresses::messages;
use crate::exe::addresses::retreat as at;
use crate::platform::num::index;
use crate::platform::x87::x87;
use crate::player::{PlayerId, player_turn_barrel};
use crate::pointer::{pointer_hide, pointer_is_visible, pointer_show};
use crate::projectiles::settle_after_shot;
use crate::sky::draw_sky_pixel;
use crate::speaker::beep;
use crate::state::Game;
use crate::statshld::status_y;
use crate::tracer::explode;
use crate::vgacolor::set_vga_color;

/// Colour of the figure's pixels with value 0
const FIGURE: i16 = 199;

pub struct State {
    pub retreat_answer: i16,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { retreat_answer: 0 }
    }
}

/// `retreat_answer_button` (3ef5:0006)
fn retreat_answer_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    g.retreat.retreat_answer = g.widget(w, i).value;
    Outcome::Close
}

/// `retreat_dialog` (3ef5:0031)
pub fn retreat_dialog(g: &mut Game) {
    let exe = g.exe;
    let w = dialog_create(g, 0, 0, 0, 0);
    let lines = [&messages::G_MSG_RETREAT1, &messages::G_MSG_RETREAT2, &messages::G_MSG_RETREAT3];
    for (text, y) in lines.into_iter().zip([5, 19, 33]) {
        dialog_add_label(g, w, 0, y, exe.pointed(text), Some(dialog_ok));
    }
    let button = |g: &mut Game, x, text, value| {
        dialog_add_button(g, w, x, 49, -1, -1, exe.pointed(text), Some(dialog_ok), value, retreat_answer_button)
    };
    let yes = button(g, 0, &messages::G_MSG_YES, 1);
    let no = button(g, g.widget(w, yes).x2 + 20, &messages::G_MSG_NO, 0);
    g[w].f0c = true;
    dialog_fit_size(g, w, 10);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    for i in 0..3 {
        dialog_center_widget(g, w, i);
    }
    dialog_spread_widgets(g, w, &[yes, no]);
    dialog_run(g, w, true);
    dialog_destroy(g, w);
    if g.retreat.retreat_answer != 0 {
        player_retreat(g, g.game.current_player);
    }
}

fn in_field(g: &Game, x: i16, y: i16) -> bool {
    let c = &g.gfxvars;
    (c.field_top..=c.field_bottom).contains(&y) && (c.field_left..=c.field_right).contains(&x)
}

/// `retreat_plot_pixel` (3ef5:01f0): only over sky
fn retreat_plot_pixel(g: &mut Game, x: i16, y: i16, color: i16) {
    if in_field(g, x, y) && (0x69..0xff).contains(&g.get_pixel(x, y)) {
        g.put_pixel(x, y, color);
    }
}

/// `retreat_erase_pixel` (3ef5:024c)
fn retreat_erase_pixel(g: &mut Game, x: i16, y: i16, color: i16) {
    if in_field(g, x, y) && g.get_pixel(x, y) == color {
        draw_sky_pixel(g, x, y);
    }
}

/// `player_retreat` (3ef5:029a): a white flag, then the player flies off and the tank explodes. Original bug: the
/// bars of player 3 are erased, whoever retreats, because the loop variable is used instead of the player's index.
pub fn player_retreat(g: &mut Game, p: PlayerId) {
    let visible = pointer_is_visible(g);
    if visible {
        pointer_hide(g);
    }
    let (red, green, blue) = (g[p].red, g[p].green, g[p].blue);
    let dark = |c: i16| (x87(c) * x87(0.3)).trunc_to_i16();
    set_vga_color(g, 255, 63, 63, 63);
    set_vga_color(g, 200, 60, 60, 60);
    set_vga_color(g, 201, dark(red), dark(green), dark(blue));
    set_vga_color(g, 202, red, green, blue);
    set_vga_color(g, 203, 40, 40, 40);
    while g[p].angle != 90 {
        let step = if g[p].facing == 1 { 1 } else { -1 };
        player_turn_barrel(g, p, step);
    }
    let dir = if g.game.wind < 0 { -1 } else { 1 };
    let flag = (g[p].barrel_x, g[p].barrel_y);
    for i in 1..3 {
        for j in 1..3 {
            g.put_pixel(flag.0 + j * dir, flag.1 + i, 255);
        }
    }
    g[p].alive = false;
    if g.gfxvars.cfg_sound {
        for ms in (7..=25).rev().step_by(2) {
            beep(g, 20, 0);
            g.delay(ms);
        }
    }
    let mut x = g[p].x;
    for y in (g.gfxvars.field_top - 7..=g[p].y).rev() {
        let side = g.random.random_below(3) - 1;
        x += side;
        let figure = |g: &mut Game| {
            retreat_draw_sprite(g, x, y);
            beep(g, 20, 0);
        };
        figure(g);
        retreat_erase_trail(g, x - side, y + 1, side, -1);
        for _ in 0..3 {
            figure(g);
            retreat_erase_trail(g, x, y, 0, 0);
        }
    }
    for i in 1..3 {
        for j in 1..4 {
            draw_sky_pixel(g, flag.0 + j * dir, flag.1 + i);
        }
    }
    erase_tank(g, p);
    if g.game.cfg_play_mode == PlayMode::Simultaneous {
        const PLAYER: i16 = 3; // see above
        let y = status_y(g);
        let bar = |g: &mut Game, left: i16, line: i16| {
            let x = PLAYER * 6 + left;
            erase_player_bar(g, x, y + line + 1, x + 5, y + line + 10, PLAYER);
        };
        bar(g, g.play.status_x[1], 0);
        let icon = PLAYER * 11 + g.play.status_x[3];
        g.fill_rect(icon, y, icon + 10, y + 11, g.gfxvars.color_panel);
        if g.game.cfg_status_bar {
            bar(g, g.play.status2_x[1], 12);
            bar(g, g.play.status2_x[3], 12);
        }
    }
    let radius = g.items.weapons[0].scaled_radius;
    explode(g, g[p].x, g[p].y, radius, true);
    g.game.living_players -= 1;
    settle_after_shot(g);
    if visible {
        pointer_show(g);
    }
}

/// `g_retreat_sprite[j + 1][i + 3]`: the figure has 6x5 pixels with a border, `i` starts at -2.
fn sprite(g: &Game, i: i16, j: i16) -> i16 {
    g.exe.raw(&at::G_RETREAT_SPRITE)[index((j + 1) * 8 + i + 3)].into()
}

/// `retreat_draw_sprite` (3ef5:067b)
fn retreat_draw_sprite(g: &mut Game, x: i16, y: i16) {
    for i in -2..4 {
        for j in 0..5 {
            let c = sprite(g, i, j);
            if c != 0 {
                retreat_plot_pixel(g, x + i, y + j, c + FIGURE);
            }
        }
    }
}

/// `retreat_erase_trail` (3ef5:06d4): pixels that the figure at (+dx,+dy) leaves
fn retreat_erase_trail(g: &mut Game, x: i16, y: i16, dx: i16, dy: i16) {
    for i in -2..4 {
        for j in 0..5 {
            let c = sprite(g, i, j);
            if c != 0 && sprite(g, i - dx, j - dy) == 0 {
                retreat_erase_pixel(g, x + i, y + j, c + FIGURE);
            }
        }
    }
}

/// `erase_player_bar` (3ef5:0742): and repair the frame next to living players
pub fn erase_player_bar(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16, i: i16) {
    let panel = g.gfxvars.color_panel;
    let alive = |g: &Game, i: i16| g[PlayerId::new(i)].alive;
    g.fill_rect(x1, y1 - 1, x2, y2 + 1, panel);
    if i == 0 || !alive(g, i - 1) {
        g.vline(x1 - 1, y1 - 1, y2 + 1, panel);
    } else {
        g.put_pixel(x1, y1 - 1, g.gfxvars.color_shadow_edge);
        g.vline(x1, y1, y2 + 1, g.gfxvars.color_white);
    }
    if g.game.cfg_maxplayers - 1 == i || !alive(g, i + 1) {
        g.vline(x2 + 1, y1 - 1, y2 + 1, panel);
    } else {
        g.vline(x2, y1 - 1, y2, g.gfxvars.color_dark_edge);
        g.put_pixel(x2, y2 + 1, g.gfxvars.color_light_edge);
    }
}
