//! Functions of `tools/scenes/economy.py`.

use super::{Arg, Res, arg, base, bytes, calls};
use scorch_core::award::{award_damage, award_kill, award_money, award_round_win, award_survivors};
use scorch_core::cash::{
    pay_interest, player_add_cash, player_get_cash, player_get_interest, team_get_cash, team_get_interest,
};
use scorch_core::config::{config_close, config_create, config_free, config_get_value, config_open, config_open_file};
use scorch_core::items::{set_item_names, setup_items};
use scorch_core::market::{load_market, save_market, update_market};
use scorch_core::player;
use scorch_core::state::Game;
use scorch_core::teams;

calls! { g;
    "player_init" (p: Player, i: Int) => player::player_init(g, p, i);
    "player_set_name" (p: Player, name: Text) => player::player_set_name(g, p, &name);
    "player_start_round" (p: Player) => player::player_start_round(g, p);
    "player_update_max_power" (p: Player) => player::player_update_max_power(g, p);
    "player_change_power" (p: Player, d: Int) => player::player_change_power(g, p, d);
    "player_set_power" (p: Player, power: Int) => player::player_set_power(g, p, power);
    "player_fuel" (p: Player) => player::player_fuel(g, p);
    "player_use_fuel" (p: Player, n: Int) => player::player_use_fuel(g, p, n);
    "tank_can_move" (p: Player) => player::tank_can_move(g, p);
    "player_use_magnet" (p: Player) => player::player_use_magnet(g, p);
    "player_get_mag_charge" (p: Player) => player::player_get_mag_charge(g, p);
    "player_set_mag_charge" (p: Player, n: Int) => player::player_set_mag_charge(g, p, n);
    "player_shield_percent" (p: Player) => player::player_shield_percent(g, p);
    "player_use_guidance" (p: Player) => player::player_use_guidance(g, p);
    "player_set_guidance" (p: Player, item: Int) => player::player_set_guidance(g, p, item);
    "player_set_palette" () => player::player_set_palette(g);
    "tank_falls_dead" (p: Player) => player::tank_falls_dead(g, p);
    "player_compare_rank" (a: Player, b: Player) => player::player_compare_rank(g, a, b);
    "player_damage" (p: Player, n: Int, shot: Int) => player::player_damage(g, p, n, shot != 0);
    "player_draw_max_power" (p: Player) => player::player_draw_max_power(g, p);
    "player_turn_barrel" (p: Player, d: Int) => player::player_turn_barrel(g, p, d);
    "player_set_angle" (p: Player, facing: Int, angle: Int) => player::player_set_angle(g, p, facing, angle);
    "contrast_check_pixel" (x: Int, y: Int) => player::contrast_check_pixel(g, x, y);
    "adjust_tank_contrast" () => player::adjust_tank_contrast(g);
    "count_living_teams" () => player::count_living_teams(g);
    "is_enemy" (a: Player, b: Player) => player::is_enemy(g, a, b);
    "init_teams" () => teams::init_teams(g);
    "teams_valid" () => teams::teams_valid(g);
    "count_team_members" () => teams::count_team_members(g);
    "team_set_name" (t: Team, name: Text) => teams::team_set_name(g, t, &name);
    "team_compare_rank" (a: Team, b: Team) => teams::team_compare_rank(g, a, b);
    "award_damage" (a: Player, b: Player, n: Long, kind: Int) => award_damage(g, a, b, n, kind);
    "award_kill" (a: Player, b: Player) => award_kill(g, a, b);
    "award_money" (p: Player, n: Long) => award_money(g, p, n);
    "award_survivors" () => award_survivors(g);
    "award_round_win" () => award_round_win(g);
    "player_add_cash" (p: Player, n: Long) => player_add_cash(g, p, n);
    "pay_interest" () => pay_interest(g);
    "set_item_names" () => set_item_names(g);
    "setup_items" () => setup_items(g);
    "load_market" () => load_market(g);
    "save_market" () => save_market(g);
    "update_market" () => update_market(g);
    "config_close" () => config_close(g);
    "config_free" () => config_free(g);
    "config_open_file" (_mode: Text) => config_open_file(g, "rt");
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|b| format!("{b:02x}")).collect()
}

/// Files, big numbers and texts. Returns what is different.
pub fn check(g: &mut Game, words: &[&str], right: &str) -> Res<Option<String>> {
    let ours = match words {
        ["put", name, "none"] => {
            g.machine.unlink(name.as_bytes());
            return Ok(None);
        }
        ["put", name, data] => {
            g.machine.files.insert(name, bytes(data.trim_start_matches('$'))?);
            return Ok(None);
        }
        ["file", name] => g.machine.files.get(name).map_or("none".into(), |f| format!("${}", hex(f))),
        ["big", name, who] => {
            let n = match (*name, arg(who)?) {
                ("player_get_cash", Arg::Player(p)) => player_get_cash(g, p),
                ("player_get_interest", Arg::Player(p)) => player_get_interest(g, p),
                ("player_get_score", Arg::Player(p)) => player::player_get_score(g, p),
                ("team_get_cash", Arg::Team(t)) => team_get_cash(g, t),
                ("team_get_interest", Arg::Team(t)) => team_get_interest(g, t),
                ("team_get_score", Arg::Team(t)) => teams::team_get_score(g, t),
                _ => return Err(format!("unknown function: {name}").into()),
            };
            hex(&n.words().iter().flat_map(|w| w.to_le_bytes()).collect::<Vec<_>>())
        }
        ["text", "player_type_name", who, reveal] => {
            let Arg::Player(p) = arg(who)? else { return Err("a player expected".into()) };
            format!("${}", hex(&player::player_type_name(g, p, *reveal == "1")))
        }
        [name @ ("player_save" | "player_load"), who, file] => {
            let Arg::Player(p) = arg(who)? else { return Err("a player expected".into()) };
            let save = *name == "player_save";
            let mut f = g.machine.fopen(file.as_bytes(), if save { "ab" } else { "rb" }).ok_or("no file")?;
            if save {
                player::player_save(g, p, &mut f);
            } else {
                player::player_load(g, p, &mut f);
            }
            g.machine.fclose(f);
            return Ok(None);
        }
        ["config_open", name] => i16::from(config_open(g, &bytes(name.trim_start_matches('$'))?)).to_string(),
        ["config_get_value", key] => {
            format!("${}", hex(&config_get_value(g, &bytes(key.trim_start_matches('$'))?)))
        }
        ["config_create"] => {
            let f = config_create(g);
            let result = i16::from(f.is_some()).to_string();
            f.into_iter().for_each(|f| g.machine.fclose(f));
            result
        }
        _ => return base::check(g, words, right),
    };
    Ok((ours != right).then_some(ours))
}
