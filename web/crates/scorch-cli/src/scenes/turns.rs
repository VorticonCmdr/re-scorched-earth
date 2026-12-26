//! Functions of `tools/scenes/turns.py`.

use super::{Res, calls};
use scorch_core::choosetarget::{choose_target_dialog, target_nth_tank};
use scorch_core::comments::{say_attack_comment, say_die_comment};
use scorch_core::controlpanel::tank_control_panel;
use scorch_core::drawtank;
use scorch_core::game;
use scorch_core::intdist::{identify_tank, int_distance, nearest_tank};
use scorch_core::play;
use scorch_core::retreat::{player_retreat, retreat_dialog};
use scorch_core::shield;
use scorch_core::simround;
use scorch_core::state::Game;
use scorch_core::statshld;
use scorch_core::syncround;
use scorch_core::tankicon;
use scorch_core::tankpanel::tank_move_panel;

calls! { g;
    "draw_all_tanks" () => drawtank::draw_all_tanks(g);
    "draw_tank" (p: Player, barrel: Int, erase: Int) => drawtank::draw_tank(g, p, barrel == 1, erase != 0);
    "erase_tank" (p: Player) => drawtank::erase_tank(g, p);
    "update_barrel" (p: Player) => drawtank::update_barrel(g, p);
    "current_aim_angle" () => drawtank::current_aim_angle(g);
    "hit_tank" (p: Player, damage: Int, hurt: Int) => drawtank::hit_tank(g, p, damage, hurt != 0);
    "draw_parachute" (x: Int, y: Int, color: Int, old: Int) => drawtank::draw_parachute(g, x, y, color, old);
    "draw_barrel_line" (x1: Int, y1: Int, x2: Int, y2: Int, old: Int, color: Int) => drawtank::draw_barrel_line(g, x1, y1, x2, y2, old, color);
    "draw_shield" (p: Player, erase: Int) => drawtank::draw_shield(g, p, erase != 0);
    "draw_tank_at" (p: Player, x: Int, y: Int, facing: Int, angle: Int) => drawtank::draw_tank_at(g, p, x, y, facing, angle);
    "draw_tank_body" (p: Player, erase: Int) => tankicon::draw_tank_body(g, p, erase != 0);
    "put_pixel_wrap" (x: Int, y: Int, color: Int) => tankicon::put_pixel_wrap(g, x, y, color);
    "draw_sky_pixel_wrap" (x: Int, y: Int) => tankicon::draw_sky_pixel_wrap(g, x, y);
    "has_magnetic_shield" (p: Player) => shield::has_magnetic_shield(g, p);
    "shield_absorb" (p: Player, damage: Int) => shield::shield_absorb(g, p, damage);
    "shield_recharge" (p: Player, amount: Int) => shield::shield_recharge(g, p, amount);
    "shield_activate" (p: Player, kind: Shield, _skip: Int, _segment: Int) => shield::shield_activate(g, p, kind, None);
    "shield_prepare_dirt_fall" (p: Player) => shield::shield_prepare_dirt_fall(g, p);
    "is_shield_item" (item: Int) => shield::is_shield_item(g, item);
    "status_draw_shield" (p: Player) => statshld::status_draw_shield(g, p);
    "status_draw_guidance" (p: Player) => statshld::status_draw_guidance(g, p);
    "status_draw_trigger" (p: Player) => statshld::status_draw_trigger(g, p);
    "status_draw_fuel" (p: Player, erase: Int) => statshld::status_draw_fuel(g, p, erase != 0);
    "status_draw_parachute" (p: Player) => statshld::status_draw_parachute(g, p);
    "status_draw_battery" (p: Player) => statshld::status_draw_battery(g, p);
    "status_draw_power_bar" (p: Player) => simround::status_draw_power_bar(g, p);
    "status_draw_shield_bar" (p: Player) => simround::status_draw_shield_bar(g, p);
    "status_draw_health_bar" (p: Player) => simround::status_draw_health_bar(g, p);
    "layout_status_bar" () => play::layout_status_bar(g);
    "layout_status_simultaneous" () => play::layout_status_simultaneous(g);
    "draw_status_simultaneous" () => play::draw_status_simultaneous(g);
    "draw_player_status" (p: Player) => play::draw_player_status(g, p);
    "status_draw_weapon" () => play::status_draw_weapon(g);
    "cycle_weapon" (step: Int) => play::cycle_weapon(g, step);
    "select_weapon" (item: Int) => play::select_weapon(g, item);
    "cycle_shield" () => play::cycle_shield(g);
    "cycle_guidance" () => play::cycle_guidance(g);
    "human_turn" () => play::human_turn(g);
    "apply_guidance" () => play::apply_guidance(g);
    "int_distance" (x1: Int, y1: Int, x2: Int, y2: Int) => int_distance(x1, y1, x2, y2);
    "identify_tank" (x: Int, y: Int) => identify_tank(g, x, y);
    "tank_control_panel" () => tank_control_panel(g);
    "tank_move_panel" () => tank_move_panel(g);
    "choose_target_dialog" () => choose_target_dialog(g);
    "retreat_dialog" () => retreat_dialog(g);
    "player_retreat" (p: Player) => player_retreat(g, p);
    "say_die_comment" (p: Player) => say_die_comment(g, p);
    "say_attack_comment" (p: Player) => say_attack_comment(g, p);
    "sequential_round_loop" () => game::sequential_round_loop(g);
    "play_round_simultaneous" () => simround::play_round_simultaneous(g);
    "play_round_synchronous" (start: Int) => syncround::play_round_synchronous(g, start);
    "place_tanks" () => game::place_tanks(g);
    "round_is_over" () => game::round_is_over(g);
    "human_is_alive" () => game::human_is_alive(g);
    "prepare_weapon_settings" () => game::prepare_weapon_settings(g);
    "mass_kill_everyone" () => game::mass_kill_everyone(g);
    "auto_defense_setup" () => game::auto_defense_setup(g);
}

/// Functions that return a player
pub fn check(g: &mut Game, words: &[&str], right: &str) -> Res<Option<String>> {
    let ours = match words {
        ["nearest", x, y, most] => nearest_tank(g, x.parse()?, y.parse()?, most.parse()?),
        ["nth", n] => target_nth_tank(g, n.parse()?),
        _ => return Err(format!("unknown line: {}", words.join(" ")).into()),
    };
    let ours = ours.map_or("nobody".into(), |p| format!("p{}", p.index()));
    Ok((ours != right).then_some(ours))
}
