//! The Moron (`moronai.cpp`, segment 362c).

use crate::bigint::BigInt;
use crate::cash::player_get_cash;
use crate::clearpath::{barrel_is_clear, count_enemies_by_side};
use crate::exe::addresses::moronai as at;
use crate::platform::num::{index, int, low_word};
use crate::platform::x87::x87;
use crate::player::PlayerId;
use crate::random::{normalize_weights, pick_weighted};
use crate::shop::buy_item;
use crate::state::Game;

/// `moron_buy` (362c:004e): 10 random purchases among the items that it does not have and can pay now. Because of the
/// fault of `pick_weighted` it always gets the item after the one with the weight.
pub fn moron_buy(g: &mut Game, p: PlayerId) {
    let cash = player_get_cash(g, p);
    let mut sum = 0.0;
    let mut weights = g.exe.all(&at::G_MORON_BUY_WEIGHTS);
    for (i, w) in (0..).zip(&mut weights) {
        let item = &g.items.weapons[i];
        if cash > BigInt::from(item.price) && item.available && g[p].inventory[i] == 0 {
            sum = f64::from(x87(sum) + x87(*w));
        } else {
            *w = 0.0;
        }
    }
    if sum == 0.0 {
        return;
    }
    normalize_weights(&mut weights);
    for _ in 0..10 {
        let i = int(pick_weighted(&mut g.machine.rand, &weights));
        if player_get_cash(g, p) > BigInt::from(g.items.weapons[i].price) && g.items.weapons[i].available {
            buy_item(g, p, i);
        }
    }
}

/// `moron_aim` (362c:0241): random power, random angle to a side with enemies, random weapon.
pub fn moron_aim(g: &mut Game, p: PlayerId) {
    let health = low_word(g[p].health.into());
    g[p].aim_power = (g.random.random_below(health) + 1) * 10;
    let (left, right, _) = count_enemies_by_side(g, p);
    g[p].aim_angle = loop {
        let angle = g.random.random_below(181);
        if !(angle > 90 && left == 0 || angle < 90 && right == 0) {
            break angle;
        }
    };
    moron_pick_weapon(g, p);
}

/// `moron_pick_weapon` (362c:02d1): any weapon that it has. One time in five, or if the barrel seems to be blocked, a
/// Baby Missile.
fn moron_pick_weapon(g: &mut Game, p: PlayerId) {
    let owned: Vec<i16> = (0..g.game.weapon_count).filter(|&i| g[p].inventory[i] > 0).collect();
    let chosen = g.random.random_below(int(owned.len()));
    let chosen = owned.get(index(chosen)).copied().unwrap_or(0);
    let clear = barrel_is_clear(g, p).is_some();
    g[p].aim_weapon = if !clear || g.random.random_below(5) == 1 { 0 } else { chosen };
}
