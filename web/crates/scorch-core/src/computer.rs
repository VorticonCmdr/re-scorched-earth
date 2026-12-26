//! `computer.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::aisolve::spoiler_after_shot;
use crate::aisolve::spoiler_aim;
use crate::chooser::chooser_after_shot;
use crate::chooser::chooser_aim;
use crate::exe::Exe;
use crate::lineoff::shooter_after_shot;
use crate::lineoff::shooter_aim;
use crate::moronai::moron_aim;
use crate::moronai::moron_buy;
use crate::player::PlayerId;
use crate::poolaim::poolshark_after_shot;
use crate::poolaim::poolshark_aim;
use crate::state::Game;
use crate::table::Table;
use crate::tanksbtw::cyborg_after_shot;
use crate::tanksbtw::cyborg_aim;
use crate::tosser::tosser_after_shot;
use crate::tosser::tosser_aim;

/// One kind of computer player (C: `AiType`).
#[derive(Clone, Copy, Debug)]
pub struct AiMethod {
    pub name: &'static [u8],
    pub buy: fn(&mut Game, PlayerId),
    pub aim: fn(&mut Game, PlayerId),
    pub after_shot: Option<fn(&mut Game, PlayerId)>,
}

impl AiMethod {
    fn table() -> Table<Self> {
        let method = |buy, aim, after_shot| Self { name: b"", buy, aim, after_shot };
        Table::from(vec![
            method(moron_buy, moron_aim, None),
            method(ai_buy, shooter_aim, Some(shooter_after_shot)),
            method(ai_buy, poolshark_aim, Some(poolshark_after_shot)),
            method(ai_buy, tosser_aim, Some(tosser_after_shot)),
            method(ai_buy, chooser_aim, Some(chooser_after_shot)),
            method(ai_buy, spoiler_aim, Some(spoiler_after_shot)),
            method(ai_buy, cyborg_aim, Some(cyborg_after_shot)),
        ])
    }
}

pub struct State {
    pub ai_types: Table<AiMethod>,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self { ai_types: AiMethod::table() }
    }
}

/// `computer_turn` (21b5:0003)
pub fn computer_turn(g: &mut Game) {
    todo!()
}

/// `computer_buy` (21b5:04df)
pub fn computer_buy(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `ai_buy` (21b5:05f7)
pub fn ai_buy(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `ai_pick_weapon` (21b5:0abc)
pub fn ai_pick_weapon(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `debug_check_ai_aim` (21b5:0b3b)
pub fn debug_check_ai_aim(g: &mut Game) {
    todo!()
}

/// `set_ai_type_names` (21b5:0bab)
pub fn set_ai_type_names(g: &mut Game) {
    todo!()
}
