//! The "Choose Target" box (`choosetarget.c`, segment 1a69).

use crate::dialog::{
    dialog_add_label, dialog_center, dialog_center_widget, dialog_create, dialog_destroy, dialog_fit_size, dialog_ok,
    dialog_open, dialog_restore_background,
};
use crate::exe::addresses::messages;
use crate::intdist::nearest_tank;
use crate::keyboard::{NO_KEY, kb_poll_scan};
use crate::keytables::scancode_to_char;
use crate::player::{PlayerId, Target};
use crate::pointer::{pointer_get, pointer_hide, pointer_show, pointer_update};
use crate::speaker::beep;
use crate::state::Game;

/// Waits until no key is held.
pub fn wait_for_no_key(g: &mut Game) {
    while kb_poll_scan(g) != NO_KEY {}
}

/// Waits until no button is held.
pub fn wait_for_no_button(g: &mut Game) {
    while pointer_get(g).0 != 0 {}
}

fn aim_at(g: &mut Game, target: Option<Target>, x: i16, y: i16) {
    let p = g.game.current_player;
    (g[p].target, g[p].target_x, g[p].target_y) = (target, x, y);
}

/// `choose_target_dialog` (1a69:0002): the left button sets a point, the right one takes the nearest tank, a digit the
/// tank with that number.
pub fn choose_target_dialog(g: &mut Game) {
    let p = g.game.current_player;
    g[p].target = None;
    let w = dialog_create(g, 0, 0, 0, 0);
    let label = dialog_add_label(g, w, 0, 8, g.exe.pointed(&messages::G_MSG_CHOOSE_TARGET), Some(dialog_ok));
    dialog_fit_size(g, w, 8);
    dialog_center_widget(g, w, label);
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    let top = g.gfxvars.field_top;
    g[w].y2 += top - g[w].y1;
    g[w].y1 = top;
    dialog_open(g, w);
    pointer_show(g);
    wait_for_no_key(g);
    wait_for_no_button(g);
    while !read_target(g) {}
    pointer_hide(g);
    dialog_restore_background(g, w);
    dialog_destroy(g, w);
    if g[p].target.is_none() && g.get_pixel(g[p].target_x, g[p].target_y) < 0x50 {
        g[p].target = Some(Target::Ground);
    }
}

/// One turn of the loop, true if there is a target
fn read_target(g: &mut Game) -> bool {
    pointer_update(g);
    let key = kb_poll_scan(g);
    if key != NO_KEY {
        let c = scancode_to_char(g, key, g.keyboard.key_modifiers);
        let mut found = false;
        if (0x30..=0x39).contains(&c) {
            found = target_nth_tank(g, c - 0x31).is_some();
            if !found {
                beep(g, 200, 40);
            }
        }
        wait_for_no_key(g);
        return found;
    }
    let (buttons, x, y) = pointer_get(g);
    let c = &g.gfxvars;
    if buttons == 0 || !(c.field_left..=c.field_right).contains(&x) || !(c.field_top..=c.field_bottom).contains(&y) {
        return false;
    }
    if buttons & 1 != 0 {
        aim_at(g, None, x, y);
        return true;
    }
    let tank = nearest_tank(g, x, y, 100);
    if let Some(q) = tank {
        aim_at(g, Some(Target::Player(q)), g[q].x, g[q].y);
    } else {
        beep(g, 200, 40);
    }
    tank.is_some()
}

/// `target_nth_tank` (1a69:02b1): the n-th living tank from the left becomes the target. `None` if there is none, or if
/// it is the player's own.
pub fn target_nth_tank(g: &mut Game, n: i16) -> Option<PlayerId> {
    let mut tanks: Vec<_> = (0..g.game.cfg_maxplayers)
        .map(PlayerId::new)
        .filter(|p| g[*p].alive && g[*p].x <= g.gfxvars.field_right)
        .collect();
    tanks.sort_by_key(|p| g[*p].x);
    let q = *tanks.get(usize::try_from(n).ok()?)?;
    if n >= g.game.living_players || q == g.game.current_player {
        return None;
    }
    aim_at(g, Some(Target::Player(q)), g[q].x, g[q].y);
    Some(q)
}
