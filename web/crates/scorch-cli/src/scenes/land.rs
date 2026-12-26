//! Functions of `tools/scenes/land.py`.

use super::{Res, calls};
use scorch_core::clearpath::{
    barrel_clear_distance, barrel_is_clear, clear_path_length, count_enemies_by_side, count_tanks_by_side,
};
use scorch_core::dirt::{dirt_ball_hit, dirt_charge_hit};
use scorch_core::dirtcolumns::{earth_disrupter_hit, mark_dirt_columns, mark_dirt_radius, settle_dirt};
use scorch_core::disc::{distance_squared, draw_disc_ring, walk_disc, walk_disc_ring, walk_ring};
use scorch_core::droptanks::{drop_tanks, fall_step, find_unsupported_tanks, predict_fall_damage};
use scorch_core::environment::{
    Land, LandGenerator, draw_dirt_pixel, draw_field_frame, draw_wind, pick_dirt_color, set_dirt_color_mask,
    set_wall_color, setup_play_field, setup_round_environment,
};
use scorch_core::hangdirt::drop_dirt;
use scorch_core::lightning::{lightning_strike, thunder};
use scorch_core::meteor::{meteor_fly, meteor_hit, meteor_strike};
use scorch_core::plasma::make_plasma_texture;
use scorch_core::player::PlayerId;
use scorch_core::ranges::mountain_count;
use scorch_core::screenwipe as wipe;
use scorch_core::sineland::{SineLand, sine_land_choose_waves};
use scorch_core::sky::{black_sky_show, draw_sky_pixel, free_sky, hostile_sky_event, setup_sky};
use scorch_core::state::Game;
use scorch_core::walkline::{death_static_ball, tank_dies, tank_fly_apart};

/// The offset of `g_scanned_land`; the other land is `g_random_land`.
const SCANNED_LAND: i16 = 0xd4ce_u16.cast_signed();

fn paint(g: &mut Game, this: i16, left: i16, bottom: i16, right: i16, top: i16) {
    if this == SCANNED_LAND {
        let mut land = g.environment.scanned_land.clone();
        land.paint(g, left, bottom, right, top);
        g.environment.scanned_land = land;
    } else {
        let mut land = g.environment.random_land;
        land.paint(g, left, bottom, right, top);
        g.environment.random_land = land;
    }
}

fn choose_random(g: &mut Game) {
    let mut land = g.environment.scanned_land.clone();
    land.choose_random(g);
    g.environment.scanned_land = land;
}

fn draw_sines(g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
    let land: Land = g.environment.random_land.land;
    SineLand { land }.draw(g, left, bottom, right, top);
}

calls! { g;
    "setup_play_field" () => setup_play_field(g);
    "draw_field_frame" () => draw_field_frame(g);
    "setup_round_environment" () => setup_round_environment(g);
    "draw_wind" () => draw_wind(g);
    "set_wall_color" () => set_wall_color(g);
    "pick_dirt_color" () => pick_dirt_color(g);
    "set_dirt_color_mask" (mask: Int) => set_dirt_color_mask(g, mask);
    "draw_dirt_pixel" (x: Int, y: Int) => draw_dirt_pixel(g, x, y);
    "landscape_draw" (this: Int, _segment: Int, l: Int, b: Int, r: Int, t: Int) => paint(g, this, l, b, r, t);
    "mountain_set_file" (_this: Int, _segment: Int, name: Text) => g.environment.scanned_land.file_name = Some(name);
    "mountain_choose_random" (_this: Int, _segment: Int) => choose_random(g);
    "mountain_count" () => mountain_count(g);
    "sine_land_choose_waves" (w: Int, h: Int) => sine_land_choose_waves(g, w, h);
    "land_draw_sines" (_this: Int, _segment: Int, l: Int, b: Int, r: Int, t: Int) => draw_sines(g, l, b, r, t);
    "setup_sky" () => setup_sky(g);
    "free_sky" () => free_sky(g);
    "draw_sky_pixel" (x: Int, y: Int) => draw_sky_pixel(g, x, y);
    "black_sky_show" (show: Int) => black_sky_show(g, show != 0);
    "hostile_sky_event" (e: Int) => hostile_sky_event(g, e);
    "draw_ring_colored" (x: Int, y: Int, r: Int, c: Int) => {
        g.disc.disc_color = c;
        walk_ring(g, x, y, r, |g, x, y| g.put_pixel(x, y, c));
    };
    "draw_disc_colored" (x: Int, y: Int, r: Int, c: Int) => {
        g.disc.disc_color = c;
        walk_disc(g, x, y, r, |g, x, y| g.put_pixel(x, y, c));
    };
    "draw_disc_ring" (x: Int, y: Int, r: Int, low: Int, high: Int, c: Int) => draw_disc_ring(g, x, y, r, low, high, c);
    "walk_ring" (x: Int, y: Int, r: Int, _offset: Int, _segment: Int) => walk_ring(g, x, y, r, draw_sky_pixel);
    "walk_disc" (x: Int, y: Int, r: Int, _offset: Int, _segment: Int) => walk_disc(g, x, y, r, draw_sky_pixel);
    "walk_disc_ring" (x: Int, y: Int, r: Int, low: Int, high: Int, _offset: Int, _segment: Int)
        => walk_disc_ring(g, x, y, r, low, high, draw_dirt_pixel);
    "mark_dirt_radius" (x: Int, r: Int) => mark_dirt_radius(g, x, r);
    "mark_dirt_columns" (a: Int, b: Int) => mark_dirt_columns(g, a, b);
    "drop_dirt" () => drop_dirt(g);
    "settle_dirt" () => settle_dirt(g);
    "earth_disrupter_hit" (x: Int, y: Int) => earth_disrupter_hit(g, x, y);
    "dirt_ball_hit" (x: Int, y: Int) => dirt_ball_hit(g, x, y);
    "dirt_charge_hit" (x: Int, y: Int) => dirt_charge_hit(g, x, y);
    "drop_tanks" () => drop_tanks(g);
    "find_unsupported_tanks" () => find_unsupported_tanks(g);
    "fall_step" () => fall_step(g);
    "predict_fall_damage" (p: Player) => predict_fall_damage(g, p);
    "clear_path_length" (x1: Int, y1: Int, x2: Int, y2: Int) => clear_path_length(g, x1, y1, x2, y2).unwrap_or(-1);
    "barrel_clear_distance" (p: Player) => barrel_clear_distance(g, p).unwrap_or(-1);
    "thunder" () => thunder(g);
    "lightning_strike" () => lightning_strike(g);
    "meteor_strike" () => meteor_strike(g);
    "meteor_fly" (x1: Int, y1: Int, x2: Int, y2: Int, mx: Int, my: Int) => meteor_fly(g, x1, y1, x2, y2, mx, my);
    "meteor_hit" (x: Int, y: Int) => meteor_hit(g, x, y);
    "tank_dies" (p: Player) => tank_dies(g, p);
    "tank_fly_apart" (p: Player) => tank_fly_apart(g, p);
    "death_static_ball" (x: Int, y: Int) => death_static_ball(g, x, y);
    "screen_wipe" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::screen_wipe(g, x1, y1, x2, y2);
    "wipe_blocks_ordered" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_blocks_ordered(g, x1, y1, x2, y2);
    "wipe_blocks_random" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_blocks_random(g, x1, y1, x2, y2);
    "wipe_radial" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_radial(g, x1, y1, x2, y2);
    "wipe_from_centre" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_from_centre(g, x1, y1, x2, y2);
    "wipe_blinds" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_blinds(g, x1, y1, x2, y2);
    "wipe_columns" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_columns(g, x1, y1, x2, y2);
    "wipe_shrinking_frames" (x1: Int, y1: Int, x2: Int, y2: Int) => wipe::wipe_shrinking_frames(g, x1, y1, x2, y2);
}

/// Checks that are not a call with a simple result; `None` if the line is for another area, else what is different.
pub fn check(g: &mut Game, words: &[&str], right: &str) -> Res<Option<Option<String>>> {
    let ours = match words {
        ["distance", x1, y1, x2, y2] => {
            let (mantissa, exponent) =
                distance_squared(g, x1.parse()?, y1.parse()?, x2.parse()?, y2.parse()?).to_bits();
            g.disc.distance_wrapped = false;
            format!("{mantissa:016x} {exponent:04x}")
        }
        ["plasma", w, h, range] => {
            let texture = make_plasma_texture(g, w.parse()?, h.parse()?, range.parse()?);
            let step = |h: u32, b: &u8| h.wrapping_mul(16_777_619).wrapping_add(u32::from(*b));
            format!("{:08x}", texture.iter().fold(0x811c_9dc5, step))
        }
        ["barrel", p] => {
            let p = PlayerId::new(p.parse()?);
            barrel_is_clear(g, p).map_or_else(|| "no".into(), |distance| distance.to_string())
        }
        ["sides", which, p] => {
            let p = PlayerId::new(p.parse()?);
            let count = if *which == "tanks" { count_tanks_by_side } else { count_enemies_by_side };
            let (left, right, direction) = count(g, p);
            format!("{left} {right} {direction}")
        }
        _ => return Ok(None),
    };
    Ok(Some((ours != right).then_some(ours)))
}
