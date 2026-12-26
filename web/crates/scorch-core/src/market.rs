//! Prices that follow supply and demand (`market.c`, segment 34e0), kept in `SCORCH.MKT`.

use crate::exe::addresses::market as at;
use crate::items::Weapon;
use crate::platform::clock::Work;
use crate::platform::x87::x87;
use crate::state::Game;

const VERSION: i16 = 2;

fn reset_price(w: &mut Weapon) {
    w.price = w.base_price.into();
}

/// `reset_market` (34e0:000a): clear every item's market state to its defaults. Used when scorch.mkt is missing or
/// invalid, or when FREE_MARKET is off.
pub fn reset_market(g: &mut Game) {
    for w in g.items.weapons.iter_mut() {
        reset_price(w);
        w.sold = 0;
        w.field_22 = 0;
        w.price_term = 0.1;
        w.market_price = 0.1;
    }
}

/// `load_market` (34e0:0073): read scorch.mkt into the market state. Falls back to `reset_market` when FREE_MARKET is
/// off, the file is missing, or it is invalid.
pub fn load_market(g: &mut Game) {
    let file = if g.game.cfg_free_market { g.machine.fopen(g.exe.text(&at::LIT_00), "rb") } else { None };
    let Some(mut f) = file else { return reset_market(g) };
    let (version, count) = (f.read_int(), f.read_int());
    (0..2).for_each(|_| g.spend(Work::FileRead));
    if version != VERSION || count != g.items.item_count {
        g.machine.fclose(f);
        return reset_market(g);
    }
    for i in 0..count {
        let w = &mut g.items.weapons[i];
        w.price = f.read_long();
        if x87(w.price) < x87(w.base_price) * x87(0.1) || w.price > i32::from(w.base_price) * 100 {
            reset_price(w);
        }
        w.sold = 0;
        w.field_22 = f.read_int().max(0);
        w.price_term = f.read_double();
        w.market_price = f.read_double();
        (0..4).for_each(|_| g.spend(Work::FileRead));
    }
    g.machine.fclose(f);
}

/// `save_market` (34e0:0252): write the market state to scorch.mkt.
pub fn save_market(g: &mut Game) {
    if !g.game.cfg_free_market {
        return;
    }
    let name = g.exe.text(&at::LIT_02);
    g.machine.unlink(name);
    let Some(mut f) = g.machine.fopen(name, "ab") else { return };
    f.write(&VERSION.to_le_bytes());
    f.write(&g.items.item_count.to_le_bytes());
    for w in g.items.weapons.iter() {
        f.write(&w.price.to_le_bytes());
        f.write(&w.field_22.to_le_bytes());
        f.write(&w.price_term.to_le_bytes());
        f.write(&w.market_price.to_le_bytes());
    }
    g.machine.fclose(f);
}

/// `update_market` (34e0:035e): after a shopping round, recompute each on-sale item's price, price term and demand
/// from how much was bought.
pub fn update_market(g: &mut Game) {
    if !g.game.cfg_free_market {
        return;
    }
    let smooth = x87(g.exe.get(&at::G_MARKET_SMOOTH));
    let rest = x87(1.0) - smooth;
    let (players, rate) = (x87(g.game.cfg_maxplayers), x87(g.game.cfg_interest_rate));
    for w in g.items.weapons.iter_mut().filter(|w| w.available) {
        w.field_22 = if w.sold == 0 { w.field_22 + 1 } else { 0 };
        w.market_price = (x87(w.market_price) * smooth + x87(w.sold) * rest / players).into();
        let ratio = f64::from(x87(w.price) / x87(w.base_price));
        let ratio = f64::from(x87(ratio) * x87(ratio) * rest / x87(10.0));
        w.price_term = (x87(w.price_term) * smooth + x87(ratio)).into();
        let growth = (x87(w.market_price) - x87(w.price_term)) * rate + x87(1.0);
        w.price = (growth * x87(w.price)).trunc_to_i32();
        w.sold = 0;
    }
}
