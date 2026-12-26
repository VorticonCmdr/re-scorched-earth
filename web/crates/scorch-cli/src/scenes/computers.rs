//! Functions of `tools/scenes/computers.py`.

use super::{Res, calls};
use scorch_core::aiplayer::random_name;
use scorch_core::aisolve::{spoiler_after_shot, spoiler_aim};
use scorch_core::bigint::BigInt;
use scorch_core::choices::{PlayMode, Scoring, TeamMode, Walls};
use scorch_core::chooser::{chooser_after_shot, chooser_aim};
use scorch_core::computer::{computer_buy, computer_turn};
use scorch_core::lineoff::{line_of_fire_clear, shooter_after_shot, shooter_aim};
use scorch_core::moronai::{moron_aim, moron_buy};
use scorch_core::platform::num::low_word;
use scorch_core::player::{PlayerId, Target};
use scorch_core::poolaim::{poolshark_after_shot, poolshark_aim};
use scorch_core::state::Game;
use scorch_core::table::Table;
use scorch_core::tanksbtw::{choose_target, cyborg_after_shot, cyborg_aim, tanks_between};
use scorch_core::tosser::{ai_correct_aim, tosser_after_shot, tosser_aim};
use std::fmt::Write;

/// The offset of a player in the original, which is what AX has after a function that returns a pointer.
fn pointer(p: PlayerId) -> i16 {
    low_word(0xd568 + 0xca * i64::from(p.index()))
}

calls! { g;
    "moron_buy" (p: Player) => moron_buy(g, p);
    "moron_aim" (p: Player) => moron_aim(g, p);
    "shooter_aim" (p: Player) => shooter_aim(g, p);
    "poolshark_aim" (p: Player) => poolshark_aim(g, p);
    "tosser_aim" (p: Player) => tosser_aim(g, p);
    "chooser_aim" (p: Player) => chooser_aim(g, p);
    "spoiler_aim" (p: Player) => spoiler_aim(g, p);
    "cyborg_aim" (p: Player) => cyborg_aim(g, p);
    "shooter_after_shot" (p: Player) => shooter_after_shot(g, p);
    "poolshark_after_shot" (p: Player) => poolshark_after_shot(g, p);
    "tosser_after_shot" (p: Player) => tosser_after_shot(g, p);
    "chooser_after_shot" (p: Player) => chooser_after_shot(g, p);
    "spoiler_after_shot" (p: Player) => spoiler_after_shot(g, p);
    "cyborg_after_shot" (p: Player) => cyborg_after_shot(g, p);
    "ai_correct_aim" (p: Player) => ai_correct_aim(g, p);
    "choose_target" (p: Player) => pointer(choose_target(g, p));
    "tanks_between" (a: Player, b: Player, _nearest: Int, _segment: Int) => tanks_between(g, a, b).0;
    "line_of_fire_clear" (x1: Int, y1: Int, x2: Int, y2: Int) => line_of_fire_clear(g, x1, y1, x2, y2);
    "computer_buy" (p: Player) => computer_buy(g, p);
    "computer_turn" () => computer_turn(g);
}

/// The lines of `check`.
pub const CHECKS: [&str; 3] = ["change", "aims", "name"];

/// Checks that are not a call with a simple result. The answer is the difference.
pub fn check(g: &mut Game, words: &[&str], right: &str) -> Res<Option<String>> {
    match words {
        ["change", "-", values @ ..] => {
            for v in values {
                let (name, v) = v.split_once(':').ok_or("a value is missing")?;
                put_game(g, name, v)?;
            }
        }
        ["change", player, values @ ..] => {
            for v in values {
                let (name, v) = v.split_once(':').ok_or("a value is missing")?;
                put_player(g, PlayerId::new(player.parse()?), name, v)?;
            }
        }
        ["aims"] => {
            let ours = aims(g);
            let differences: Vec<String> = ours
                .iter()
                .zip(right.split(' '))
                .enumerate()
                .filter(|(_, (a, b))| a != b)
                .map(|(i, (a, b))| format!("player {i}: {a} instead of {b}"))
                .collect();
            return Ok((!differences.is_empty()).then(|| differences.join("\n    ")));
        }
        ["name"] => {
            let ours = random_name(g);
            let equal = super::bytes(right.trim_start_matches('$'))? == ours;
            return Ok((!equal).then(|| String::from_utf8_lossy(&ours).into_owned()));
        }
        _ => return Err(format!("unknown line {}", words.join(" ")).into()),
    }
    Ok(None)
}

fn put_game(g: &mut Game, name: &str, v: &str) -> Res<()> {
    let c = &mut g.game;
    if let Some(gravity) = v.strip_prefix('d') {
        assert_eq!(name, "cfg_gravity");
        c.cfg_gravity = f64::from_bits(u64::from_str_radix(gravity, 16)?);
        return Ok(());
    }
    let v: i16 = v.parse()?;
    let player = (v >= 0).then(|| PlayerId::new(v));
    match name {
        "wall_type" => c.wall_type = Walls::from_int(v),
        "wind" => c.wind = v,
        "cfg_air_viscosity" => c.cfg_air_viscosity = v,
        "living_players" => c.living_players = v,
        "impact_x" => c.impact_x = v,
        "impact_y" => c.impact_y = v,
        "hit_player" => c.hit_player = player,
        "deflecting_player" => c.deflecting_player = player,
        "shot_deflected" => c.shot_deflected = v != 0,
        "is_cavern" => c.is_cavern = v != 0,
        "round" => c.round = v,
        "cfg_team_mode" => c.cfg_team_mode = TeamMode::from_int(v),
        "cfg_play_mode" => c.cfg_play_mode = PlayMode::from_int(v),
        "cfg_scoring" => c.cfg_scoring = Scoring::from_int(v),
        "cfg_computers_buy" => c.cfg_computers_buy = v != 0,
        "current_player" => c.current_player = PlayerId::new(v),
        _ => return Err(format!("unknown variable {name}").into()),
    }
    Ok(())
}

fn put_player(g: &mut Game, p: PlayerId, name: &str, v: &str) -> Res<()> {
    let p = &mut g[p];
    let list = || v.split(',').map(str::parse).collect::<Result<Vec<i16>, _>>().map(Table::from);
    match name {
        "health" => p.health = v.parse()?,
        "max_health" => p.max_health = v.parse()?,
        "score" => p.score = BigInt::from(v.parse::<i32>()?),
        "cash" => p.cash = BigInt::from(v.parse::<i32>()?),
        "grudge_game" => p.grudge_game = list()?,
        "grudge_round" => p.grudge_round = list()?,
        "not_a_target" => p.not_a_target = list()?,
        _ => {
            let v: i16 = v.parse()?;
            if let Some(item) = name.strip_prefix("item") {
                p.inventory[item.parse::<i16>()?] = v;
                return Ok(());
            }
            match name {
                "x" => p.x = v,
                "y" => p.y = v,
                "barrel_x" => p.barrel_x = v,
                "barrel_y" => p.barrel_y = v,
                "alive" => p.alive = v != 0,
                "computer_type" => p.computer_type = v,
                "team" => p.team = v,
                "aim_angle" => p.aim_angle = v,
                "aim_power" => p.aim_power = v,
                "aim_weapon" => p.aim_weapon = v,
                "shots_at_target" => p.shots_at_target = v,
                "target_x" => p.target_x = v,
                "target_y" => p.target_y = v,
                "weapon" => p.weapon = v,
                "angle" => p.angle = v,
                "facing" => p.facing = v,
                "power" => p.power = v,
                "max_power" => p.max_power = v,
                "shield" => p.shield = v,
                "shield_energy" => p.shield_energy = v,
                "target" => p.target = (v >= 0).then(|| Target::Player(PlayerId::new(v))),
                "ai_method" => p.ai_method = (v >= 0).then_some(v),
                _ => return Err(format!("unknown field {name}").into()),
            }
        }
    }
    Ok(())
}

/// What each player wants to do.
fn aims(g: &Game) -> Vec<String> {
    let one = |i| {
        let p = &g.game.players[i];
        let mut s = format!(
            "{},{},{},{},{},{}",
            p.aim_angle, p.aim_power, p.aim_weapon, p.shots_at_target, p.target_x, p.target_y
        );
        let target = match p.target {
            Some(Target::Player(t)) => t.index(),
            Some(Target::Ground) => i16::MAX,
            None => -1,
        };
        for v in p.not_a_target.iter().chain(&[target, p.ai_method.unwrap_or(-1)]) {
            write!(s, ",{v}").expect("a text takes everything");
        }
        s
    };
    (0..10).map(one).collect()
}
