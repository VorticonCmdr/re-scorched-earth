//! Functions of `tools/scenes/weapons.py`.

use super::calls;
use scorch_core::deathmelt::death_melt;
use scorch_core::deathstar::death_star_burst;
use scorch_core::drawtank::draw_shield;
use scorch_core::flame::death_flames;
use scorch_core::funky::funky_explode;
use scorch_core::fuzzyblast::fuzzy_blast_death;
use scorch_core::guidance::is_guidance_item;
use scorch_core::laser::laser_fire;
use scorch_core::plasmafx::plasma_fire;
use scorch_core::projectiles::{
    compute_step_rates, fire_shot, projectile_apex_y, refresh_all_magnets, remove_all_projectiles, settle_after_shot,
    teleport_shot, update_projectiles,
};
use scorch_core::tracer::explode;
use scorch_core::walkline::tank_dies;

calls! { g;
    "fire_shot" (x: Int, y: Int, power: Int, angle: Int) => fire_shot(g, x, y, power, angle);
    "update_projectiles" () => update_projectiles(g);
    "remove_all_projectiles" () => remove_all_projectiles(g);
    "compute_step_rates" () => compute_step_rates(g);
    "projectile_apex_y" (y: Int, angle: Int, power: Int) => projectile_apex_y(g, y, angle, power);
    "refresh_all_magnets" () => refresh_all_magnets(g);
    "settle_after_shot" () => settle_after_shot(g);
    "is_guidance_item" (item: Int) => is_guidance_item(g, item);
    "laser_fire" (x: Int, y: Int, power: Int, angle: Double) => laser_fire(g, x, y, power, angle);
    "plasma_fire" (x: Int, y: Int) => plasma_fire(g, x, y);
    "explode" (x: Int, y: Int, size: Int, settle: Int) => explode(g, x, y, size, settle != 0);
    "death_flames" (x: Int, y: Int) => death_flames(g, x, y);
    "death_melt" (p: Player) => death_melt(g, p);
    "fuzzy_blast_death" (x: Int, y: Int) => fuzzy_blast_death(g, x, y);
    "death_star_burst" (x: Int, y: Int) => death_star_burst(g, x, y);
    "funky_explode" (x: Int, y: Int, spread: Int) => funky_explode(g, x, y, spread);
    "draw_shield" (p: Player, show: Int) => draw_shield(g, p, show != 0);
    "teleport_shot" (p: Player, _shot: Int) => teleport_shot(g, p);
    "tank_dies" (p: Player) => tank_dies(g, p);
}
