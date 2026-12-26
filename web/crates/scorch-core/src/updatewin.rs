//! The Update window and the "no kibitzing" box (`updatewin.cpp`, segment 4c2f).

use crate::bigintio::bigint_to_string;
use crate::cash::player_get_interest;
use crate::dialog::{
    DialogId, OK, dialog_add_label, dialog_center_on_screen, dialog_center_widget, dialog_create, dialog_destroy,
    dialog_run, draw_title_line,
};
use crate::exe::Exe;
use crate::exe::addresses::messages::{
    G_MSG_DOLLARS, G_MSG_INTEREST, G_MSG_NO_KIBITZING, G_MSG_ROUND_OF, G_MSG_UPDATE_TITLE, G_MSG_WALLS,
};
use crate::exe::addresses::updatewin as at;
use crate::font::{draw_text, draw_title_text};
use crate::initgfx::set_draw_color;
use crate::mainmenu::G_NAMES_WALLS;
use crate::platform::num::index;
use crate::platform::printf::{Arg, format};
use crate::state::Game;

pub struct State {
    /// -1 = in the middle; the window stays where the player has left it
    pub update_x: i16,
    pub update_in_shop: bool,
    pub update_y: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { update_x: exe.get(&at::G_UPDATE_X), update_in_shop: false, update_y: 0 }
    }
}

/// `update_window_draw` (4c2f:0025): round, walls and mountain name; in the shop the round and the earned interest.
fn update_window_draw(g: &mut Game, w: DialogId) {
    draw_title_line(g, w, 0);
    let (x, y) = (g[w].x1 + 5, g[w].y1 + g.widget(w, 0).y2 + 3);
    set_draw_color(g, g.gfxvars.color_text);
    let line = |g: &mut Game, y: i16, fmt: &[u8], args: &[Arg<'_>]| {
        g.game.text_buffer = format(fmt, args);
        draw_text(g, x, y, &g.game.text_buffer.clone());
    };
    line(g, y + 5, g.exe.pointed(&G_MSG_ROUND_OF), &[g.game.round.into(), g.game.cfg_maxrounds.into()]);
    if g.updatewin.update_in_shop {
        let interest = bigint_to_string(&player_get_interest(g, g.game.current_player));
        let interest = format(g.exe.pointed(&G_MSG_DOLLARS), &[interest.as_bytes().into()]);
        g.game.text_buffer2.clone_from(&interest);
        line(g, y + 17, g.exe.text(&at::LIT_02), &[g.exe.pointed(&G_MSG_INTEREST).into(), (&interest).into()]);
    } else {
        let walls = g.exe.pointed(&G_NAMES_WALLS[index(g.game.wall_type.to_int())]);
        line(g, y + 17, g.exe.text(&at::LIT_00), &[g.exe.pointed(&G_MSG_WALLS).into(), walls.into()]);
        if let Some(name) = g.environment.terrain_name().map(<[u8]>::to_vec) {
            line(g, y + 29, g.exe.text(&at::LIT_01), &[(&name).into()]);
        }
    }
}

/// `show_update` (4c2f:0230): during play (key U) or in the shop.
pub fn show_update(g: &mut Game, in_shop: bool) {
    let height = if !in_shop && g.environment.terrain_name().is_some() { 72 } else { 55 };
    g.updatewin.update_in_shop = in_shop;
    let (x, y) = (g.updatewin.update_x, g.updatewin.update_y);
    let w = if x == -1 {
        let w = dialog_create(g, 0, 0, 150, height);
        dialog_center_on_screen(g, w);
        w
    } else {
        dialog_create(g, x, y, x + 150, y + height)
    };
    let title = dialog_add_label(g, w, 0, 5, g.exe.pointed(&G_MSG_UPDATE_TITLE), OK);
    dialog_center_widget(g, w, title);
    g[w].on_draw = Some(update_window_draw);
    dialog_run(g, w, true);
    (g.updatewin.update_x, g.updatewin.update_y) = (g[w].x1, g[w].y1);
    dialog_destroy(g, w);
}

/// `kibitzing_draw` (4c2f:035b)
fn kibitzing_draw(g: &mut Game, w: DialogId) {
    draw_title_text(g, g[w].x1 + 30, g[w].y1 + 70, g.exe.pointed(&G_MSG_NO_KIBITZING));
}

/// `show_no_kibitzing` (4c2f:0390): window for key K.
pub fn show_no_kibitzing(g: &mut Game) {
    let w = dialog_create(g, 0, 0, 200, 155);
    dialog_center_on_screen(g, w);
    g[w].on_draw = Some(kibitzing_draw);
    dialog_run(g, w, true);
    dialog_destroy(g, w);
}
