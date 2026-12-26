//! Whole distances and the Identify Tank panel (`intdist.cpp`, segment 2fa0).

use crate::bigintio::bigint_to_string;
use crate::choices::TeamMode;
use crate::dialog::{
    DialogId, dialog_add_label, dialog_center, dialog_center_widget, dialog_create, dialog_destroy, dialog_ok,
    dialog_run,
};
use crate::draw3d::draw_sunken_frame;
use crate::exe::Exe;
use crate::exe::addresses::intdist as at;
use crate::exe::addresses::messages;
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::player::{PlayerId, next_living_player, player_get_score, player_type_name};
use crate::state::Game;
use crate::tankicon::draw_tank_icon;

pub struct State {
    /// Where the player dragged the panel, -1: in the middle
    pub id_win_x: i16,
    pub identified_player: Option<PlayerId>,
    pub id_win_y: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self { id_win_x: exe.get(&at::G_ID_WIN_X), identified_player: None, id_win_y: 0 }
    }
}

/// `int_distance` (2fa0:000f): rounded down
#[must_use]
pub fn int_distance(x1: i16, y1: i16, x2: i16, y2: i16) -> i16 {
    // the differences are int, so they wrap
    let (dx, dy) = (x87(x1.wrapping_sub(x2)), x87(y1.wrapping_sub(y2)));
    x87(f64::from(dx * dx + dy * dy)).sqrt().trunc_to_i16()
}

/// `nearest_tank` (2fa0:0091): the living player nearest to a point, but closer than `maxdist`
pub fn nearest_tank(g: &mut Game, x: i16, y: i16, maxdist: i16) -> Option<PlayerId> {
    let (mut cursor, mut limit, mut best) = (0, maxdist, None);
    while let Some(p) = next_living_player(g, &mut cursor) {
        let d = int_distance(x, y, g[p].x, g[p].y);
        if d < limit {
            (limit, best) = (d, Some(p));
        }
    }
    best
}

/// `identify_tank_draw` (2fa0:0123): name bar, tank, energy, score, type, team
fn identify_tank_draw(g: &mut Game, w: DialogId) {
    let Some(p) = g.intdist.identified_player else { return };
    let (x1, y1, x2) = (g[w].x1, g[w].y1, g[w].x2);
    let y = y1 + g.widget(w, 0).y2 + 3;
    let (tank, name, color) = (g[p].clone(), g[p].name.clone(), g[p].color);
    g.hline(x1 + 5, x2 - 5, y - 1, g.gfxvars.color_light_edge);
    g.hline(x1 + 5, x2 - 5, y, g.gfxvars.color_dark_edge);
    draw_tank_icon(g, &tank, x2 - 10, y1 + 17, g.gfxvars.color_black);
    let dx = (x2 - x1 - 8 - text_width(g, &name)) >> 1;
    g.fill_rect(x1 + 4, y + 5, x1 + dx, y + 16, color);
    g.fill_rect(x2 - dx, y + 5, x2 - 4, y + 16, color);
    draw_sunken_frame(g, x1 + 4, y + 5, x1 + dx, y + 16);
    draw_sunken_frame(g, x2 - dx, y + 5, x2 - 4, y + 16);
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, x1 + dx + 4, y + 5, &name);
    let power = format(g.exe.text(&at::LIT_00), &[g.exe.pointed(&messages::G_MSG_POWER).into(), tank.health.into()]);
    draw_text(g, x1 + 6, y + 17, &power);
    let money = bigint_to_string(&player_get_score(g, p));
    let score = format(g.exe.pointed(&messages::G_MSG_DOLLARS), &[money.as_bytes().into()]);
    let line = format(g.exe.text(&at::LIT_01), &[g.exe.pointed(&messages::G_MSG_SCORE).into(), (&score).into()]);
    g.game.text_buffer = score;
    draw_text(g, x1 + 6, y + 29, &line);
    let kind = player_type_name(g, p, false);
    draw_text(g, x1 + 6, y + 41, &kind);
    if g.game.cfg_team_mode != TeamMode::None {
        let team = format(g.exe.text(&at::LIT_02), &[(tank.team + 1).into()]);
        draw_text(g, x1 + 6, y + 53, &team);
        g.game.text_buffer = team;
    }
}

/// `identify_tank` (2fa0:041d): the Identify Tank panel for the tank nearest to a point
pub fn identify_tank(g: &mut Game, x: i16, y: i16) {
    g.intdist.identified_player = nearest_tank(g, x, y, 10);
    if g.intdist.identified_player.is_none() {
        return;
    }
    let h = if g.game.cfg_team_mode == TeamMode::None { 75 } else { 90 };
    let (x, y) = (g.intdist.id_win_x, g.intdist.id_win_y);
    let w = if x == -1 {
        let w = dialog_create(g, 0, 0, 100, h);
        dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
        w
    } else {
        dialog_create(g, x, y, x + 100, y + h)
    };
    let label = dialog_add_label(g, w, 0, 5, g.exe.pointed(&messages::G_MSG_IDENTIFY_TANK), Some(dialog_ok));
    dialog_center_widget(g, w, label);
    g[w].on_draw = Some(identify_tank_draw);
    dialog_run(g, w, true);
    (g.intdist.id_win_x, g.intdist.id_win_y) = (g[w].x1, g[w].y1);
    dialog_destroy(g, w);
}
