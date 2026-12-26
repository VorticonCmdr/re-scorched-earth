//! The dialog that gives the tanks to other players (`reassign.c`, segment 3e76).

use crate::dialog::{
    DialogId, Outcome, dialog_add_button, dialog_add_label, dialog_align_buttons, dialog_center, dialog_center_widget,
    dialog_create, dialog_destroy, dialog_dim_others, dialog_fit_size, dialog_ok, dialog_reopen, dialog_run,
};
use crate::exe::Exe;
use crate::exe::addresses::computer::G_AI_TYPE_COUNT;
use crate::exe::addresses::game::G_STATUS_Y;
use crate::exe::addresses::messages as msg;
use crate::exe::addresses::reassign as at;
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::platform::printf::format;
use crate::player::{PlayerId, next_player, player_type_name};
use crate::playersetup::player_setup_edit;
use crate::state::Game;

pub struct State {
    pub type_width_known: bool,
    pub name_width: i16,
    pub type_width: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { type_width_known: exe.get(&at::G_TYPE_WIDTH_KNOWN) != 0, name_width: 0, type_width: 0 }
    }
}

// max_int (3e76:000c) is `max`.

/// `reassign_type_width` (3e76:002e): widest computer type name, once
pub fn reassign_type_width(g: &mut Game) {
    if g.reassign.type_width_known {
        return;
    }
    g.reassign.type_width_known = true;
    let unknown = [&msg::G_MSG_SENTIENT, &msg::G_MSG_SENTIENT_Q].map(|name| g.exe.pointed(name));
    let types = (0..g.exe.get(&G_AI_TYPE_COUNT)).map(|i| g.computer.ai_types[i].name);
    let widest = unknown.into_iter().chain(types).map(|name| text_width(g, name)).max();
    g.reassign.type_width = widest.unwrap_or_default();
}

/// `reassign_measure_columns` (3e76:00b2): widths of the names and of the types
pub fn reassign_measure_columns(g: &mut Game) -> (i16, i16) {
    reassign_type_width(g);
    let mut widths = (text_width(g, g.exe.text(&at::LIT_00)), 0);
    let mut i = 0;
    while let Some(p) = next_player(g, &mut i) {
        widths.0 = widths.0.max(text_width(g, &g[p].name));
        widths.1 = widths.1.max(text_width(g, &player_type_name(g, p, false)));
    }
    widths
}

/// Name and type of a player beside the button
fn row_place(g: &Game, w: DialogId, i: i16) -> (i16, i16, i16) {
    let (x, y) = (g.widget(w, i).x2 + g[w].x1, g[w].y1 + g.widget(w, i).y1 + 2);
    (x + 5, x + g.reassign.name_width + 10, y)
}

/// `reassign_player_button` (3e76:0157): edit player i, redraw what changed
pub fn reassign_player_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    let p = PlayerId::new(i);
    let old_type = player_type_name(g, p, false);
    let old_name = g[p].name.clone();
    dialog_dim_others(g, w, i, true);
    player_setup_edit(g, p);
    dialog_dim_others(g, w, i, false);
    let (name_x, type_x, y) = row_place(g, w, i);
    let (name, color) = (g[p].name.clone(), g[p].color);
    if old_name != name {
        if p == g.game.current_player {
            let (x, top) = (g.play.status_x[4], g.exe.get(&G_STATUS_Y));
            g.fill_rect(x, top, g.play.status_x[5] - 1, top + 11, g.gfxvars.color_panel);
            set_draw_color(g, color);
            draw_text(g, x, top, &name);
        }
        let width = text_width(g, &name);
        set_draw_color(g, g.gfxvars.color_panel);
        draw_text(g, name_x, y, &old_name);
        if width > g.reassign.name_width {
            g.reassign.name_width = width;
            reassign_resize(g, w);
            dialog_reopen(g, w);
            return Outcome::Stay;
        }
        set_draw_color(g, color);
        draw_text(g, name_x, y, &name);
    }
    let new_type = player_type_name(g, p, false);
    if old_type != new_type {
        set_draw_color(g, g.gfxvars.color_panel);
        draw_text(g, type_x, y, &old_type);
        set_draw_color(g, g.gfxvars.color_text);
        draw_text(g, type_x, y, &new_type);
    }
    Outcome::Stay
}

/// `reassign_draw` (3e76:0436)
pub fn reassign_draw(g: &mut Game, w: DialogId) {
    let count = g.game.cfg_maxplayers;
    let (x1, x2, y) = (g[w].x1, g[w].x2, g[w].y1 + g.widget(w, count).y2);
    g.hline(x1 + 5, x2 - 5, y + 2, g.gfxvars.color_light_edge);
    g.hline(x1 + 5, x2 - 5, y + 3, g.gfxvars.color_dark_edge);
    for i in 0..count {
        let p = PlayerId::new(i);
        let (name_x, type_x, y) = row_place(g, w, i);
        set_draw_color(g, g[p].color);
        let name = g[p].name.clone();
        draw_text(g, name_x, y, &name);
        set_draw_color(g, g.gfxvars.color_text);
        let kind = player_type_name(g, p, false);
        draw_text(g, type_x, y, &kind);
    }
}

/// `reassign_resize` (3e76:059a)
pub fn reassign_resize(g: &mut Game, w: DialogId) {
    let title = g.game.cfg_maxplayers;
    let width = text_width(g, &g.widget(w, title).label).max(g.reassign.name_width + g.reassign.type_width);
    g[w].x2 = g[w].x1 + width + 40;
    dialog_center_widget(g, w, title);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    dialog_align_buttons(g, w);
}

/// `reassign_players_dialog` (3e76:0650)
pub fn reassign_players_dialog(g: &mut Game) {
    let w = dialog_create(g, 0, 0, 0, 0);
    (g.reassign.name_width, _) = reassign_measure_columns(g);
    let count = g.game.cfg_maxplayers;
    for i in 0..count {
        let key =
            if i == 9 { g.exe.text(&at::LIT_01).to_vec() } else { format(g.exe.text(&at::LIT_02), &[(i + 1).into()]) };
        dialog_add_button(g, w, 10, i * 18 + 25, -1, -1, &key, Some(dialog_ok), i, reassign_player_button);
    }
    dialog_add_label(g, w, 0, 5, g.exe.pointed(&msg::G_MSG_REASSIGN_TITLE), Some(dialog_ok));
    dialog_fit_size(g, w, 10);
    if g[w].y2 - g[w].y1 > g.gfxvars.field_bottom {
        for i in 0..count {
            let button = g.widget_mut(w, i);
            button.y1 -= i + 1;
            button.y2 -= i + 1;
        }
        dialog_fit_size(g, w, 4);
    }
    reassign_resize(g, w);
    g[w].on_draw = Some(reassign_draw);
    dialog_run(g, w, true);
    dialog_destroy(g, w);
}
