//! `game.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::choices::BlastScale;
use crate::choices::BombIcon;
use crate::choices::FlySound;
use crate::choices::PlayMode;
use crate::choices::PlayOrder;
use crate::choices::Scoring;
use crate::choices::Sky;
use crate::choices::Talking;
use crate::choices::TeamMode;
use crate::choices::Walls;
use crate::exe::Exe;
use crate::exe::addresses::game as at;
use crate::player::Player;
use crate::player::PlayerId;
use crate::state::Game;
use crate::table::Table;
use crate::teams::Team;

pub struct State {
    pub cfg_maxplayers: i16,
    pub turn_active: bool,
    pub is_cavern: bool,
    pub explosion_scale: f64,
    pub in_round: bool,
    pub team_count: i16,
    pub cfg_team_mode: TeamMode,
    pub dirt_settling: bool,
    pub cfg_fast_computers: bool,
    pub fast_mode: bool,
    pub mayhem: bool,
    pub unused_50f4: bool,
    pub leave_game: i16,
    pub traces_on_screen: bool,
    pub cfg_changing_wind: bool,
    pub cfg_extra_dirt: bool,
    pub cfg_useless_items: bool,
    pub blast_texture: Table<i8>,
    pub auto_defense_panel: bool,
    pub cfg_lowmem: bool,
    pub walls_wrap: bool,
    pub cfg_sky: Sky,
    pub cfg_explosion_scale: BlastScale,
    pub cfg_damage_tanks_on_impact: bool,
    pub cfg_falling_delay: i16,
    pub cfg_talking_tanks: Talking,
    pub cfg_talk_probability: i16,
    pub cfg_talk_delay: i16,
    pub cfg_gravity: f64,
    pub cfg_mtn_percent: f64,
    pub cfg_tunnelling: bool,
    pub cfg_hostile_environment: bool,
    pub cfg_edges_extend: i16,
    pub cfg_fire_delay: i16,
    pub cfg_status_bar: bool,
    pub cfg_fly_sound: FlySound,
    pub cfg_scoring: Scoring,
    pub cfg_free_market: bool,
    pub dirt_settle_defer: bool,
    pub invisible_shots: bool,
    pub cfg_random_land: bool,
    pub wall_type: Walls,
    pub cfg_elastic: Walls,
    pub cfg_suspend_dirt_inv: i16,
    pub wind: i16,
    pub cfg_max_wind: i16,
    pub cfg_computers_buy: bool,
    pub cfg_maxrounds: i16,
    pub cfg_falling_tanks: bool,
    pub cfg_trace: bool,
    pub cfg_initial_cash: i32,
    pub cfg_land1: i16,
    pub cfg_land2: i16,
    pub cfg_flatland: bool,
    pub dirt_min_x: i16,
    pub dirt_max_x: i16,
    pub air_drag: f64,
    pub cfg_air_viscosity: i16,
    /// `PlayerId::NOBODY` between the turns
    pub current_player: PlayerId,
    pub cfg_play_mode: PlayMode,
    pub cfg_arms: i16,
    pub cfg_interest_rate: f64,
    pub cfg_play_order: PlayOrder,
    pub can_reassign: bool,
    pub game_running: bool,
    pub cfg_bomb_icon: BombIcon,
    pub last_first_player: i16,
    pub plasma_radius: i16,
    pub in_key_hook: bool,
    pub item_smoke_tracer: i16,
    pub item_no_guidance: i16,
    pub item_heat_guidance: i16,
    pub item_bal_guidance: i16,
    pub item_horz_guidance: i16,
    pub item_vert_guidance: i16,
    pub item_lazy_boy: i16,
    pub item_parachute: i16,
    pub item_battery: i16,
    pub item_mag_deflector: i16,
    pub item_shield: i16,
    pub item_force_shield: i16,
    pub item_heavy_shield: i16,
    pub item_super_mag: i16,
    pub item_auto_defense: i16,
    pub item_fuel_tank: i16,
    pub item_contact_trigger: i16,
    pub players: Table<Player>,
    pub dirt_red: i16,
    pub dirt_green: i16,
    pub dirt_blue: i16,
    pub shot_deflected: bool,
    pub deflecting_player: Option<PlayerId>,
    pub dying_tank: Option<PlayerId>,
    pub tanks_settling: bool,
    pub shadow_palette: Table<[u8; 3]>,
    pub text_buffer: Vec<u8>,
    pub text_buffer2: Vec<u8>,
    pub current_shield: i16,
    pub mass_kill: bool,
    pub hit_player: Option<PlayerId>,
    pub hit_was_shield: bool,
    pub mountains_available: i16,
    pub teams: Table<Team>,
    pub player_keys: Table<[u8; 12]>,
    pub living_players: i16,
    pub round: i16,
    pub current_weapon: i16,
    pub impact_x: i16,
    pub impact_y: i16,
    pub shot_drawn_x: Table<i16>,
    pub shot_drawn_y: Table<i16>,
    pub projectile_index: i16,
    pub shot_vx: f64,
    pub shot_vy: f64,
    pub shot_trace_color: i16,
    pub guidance_in_use: i16,
    pub weapon_count: i16,
    pub accessory_count: i16,
    pub first_turn_slot: i16,
    pub player_order: Table<PlayerId>,
    pub blast_texture_width: i16,
    pub blast_texture_height: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            cfg_maxplayers: exe.get(&at::CFG_MAXPLAYERS),
            turn_active: exe.get(&at::G_TURN_ACTIVE) != 0,
            is_cavern: exe.get(&at::G_IS_CAVERN) != 0,
            explosion_scale: exe.get(&at::G_EXPLOSION_SCALE),
            in_round: exe.get(&at::G_IN_ROUND) != 0,
            team_count: exe.get(&at::G_TEAM_COUNT),
            cfg_team_mode: TeamMode::from_int(exe.get(&at::CFG_TEAM_MODE)),
            dirt_settling: exe.get(&at::G_DIRT_SETTLING) != 0,
            cfg_fast_computers: exe.get(&at::CFG_FAST_COMPUTERS) != 0,
            fast_mode: exe.get(&at::G_FAST_MODE) != 0,
            mayhem: exe.get(&at::G_MAYHEM) != 0,
            unused_50f4: exe.get(&at::G_UNUSED_50F4) != 0,
            leave_game: exe.get(&at::G_LEAVE_GAME),
            traces_on_screen: exe.get(&at::G_TRACES_ON_SCREEN) != 0,
            cfg_changing_wind: exe.get(&at::CFG_CHANGING_WIND) != 0,
            cfg_extra_dirt: exe.get(&at::CFG_EXTRA_DIRT) != 0,
            cfg_useless_items: exe.get(&at::CFG_USELESS_ITEMS) != 0,
            blast_texture: Table::default(),
            auto_defense_panel: exe.get(&at::G_AUTO_DEFENSE_PANEL) != 0,
            cfg_lowmem: exe.get(&at::CFG_LOWMEM) != 0,
            walls_wrap: exe.get(&at::G_WALLS_WRAP) != 0,
            cfg_sky: Sky::from_int(exe.get(&at::CFG_SKY)),
            cfg_explosion_scale: BlastScale::from_int(exe.get(&at::CFG_EXPLOSION_SCALE)),
            cfg_damage_tanks_on_impact: exe.get(&at::CFG_DAMAGE_TANKS_ON_IMPACT) != 0,
            cfg_falling_delay: exe.get(&at::CFG_FALLING_DELAY),
            cfg_talking_tanks: Talking::from_int(exe.get(&at::CFG_TALKING_TANKS)),
            cfg_talk_probability: exe.get(&at::CFG_TALK_PROBABILITY),
            cfg_talk_delay: exe.get(&at::CFG_TALK_DELAY),
            cfg_gravity: exe.get(&at::CFG_GRAVITY),
            cfg_mtn_percent: exe.get(&at::CFG_MTN_PERCENT),
            cfg_tunnelling: exe.get(&at::CFG_TUNNELLING) != 0,
            cfg_hostile_environment: exe.get(&at::CFG_HOSTILE_ENVIRONMENT) != 0,
            cfg_edges_extend: exe.get(&at::CFG_EDGES_EXTEND),
            cfg_fire_delay: exe.get(&at::CFG_FIRE_DELAY),
            cfg_status_bar: exe.get(&at::CFG_STATUS_BAR) != 0,
            cfg_fly_sound: FlySound::from_int(exe.get(&at::CFG_FLY_SOUND)),
            cfg_scoring: Scoring::from_int(exe.get(&at::CFG_SCORING)),
            cfg_free_market: exe.get(&at::CFG_FREE_MARKET) != 0,
            dirt_settle_defer: exe.get(&at::G_DIRT_SETTLE_DEFER) != 0,
            invisible_shots: exe.get(&at::G_INVISIBLE_SHOTS) != 0,
            cfg_random_land: exe.get(&at::CFG_RANDOM_LAND) != 0,
            wall_type: Walls::from_int(exe.get(&at::G_WALL_TYPE)),
            cfg_elastic: Walls::from_int(exe.get(&at::CFG_ELASTIC)),
            cfg_suspend_dirt_inv: exe.get(&at::CFG_SUSPEND_DIRT_INV),
            wind: exe.get(&at::G_WIND),
            cfg_max_wind: exe.get(&at::CFG_MAX_WIND),
            cfg_computers_buy: exe.get(&at::CFG_COMPUTERS_BUY) != 0,
            cfg_maxrounds: exe.get(&at::CFG_MAXROUNDS),
            cfg_falling_tanks: exe.get(&at::CFG_FALLING_TANKS) != 0,
            cfg_trace: exe.get(&at::CFG_TRACE) != 0,
            cfg_initial_cash: exe.get(&at::CFG_INITIAL_CASH),
            cfg_land1: exe.get(&at::CFG_LAND1),
            cfg_land2: exe.get(&at::CFG_LAND2),
            cfg_flatland: exe.get(&at::CFG_FLATLAND) != 0,
            dirt_min_x: exe.get(&at::G_DIRT_MIN_X),
            dirt_max_x: exe.get(&at::G_DIRT_MAX_X),
            air_drag: exe.get(&at::G_AIR_DRAG),
            cfg_air_viscosity: exe.get(&at::CFG_AIR_VISCOSITY),
            current_player: PlayerId::NOBODY,
            cfg_play_mode: PlayMode::from_int(exe.get(&at::CFG_PLAY_MODE)),
            cfg_arms: exe.get(&at::CFG_ARMS),
            cfg_interest_rate: exe.get(&at::CFG_INTEREST_RATE),
            cfg_play_order: PlayOrder::from_int(exe.get(&at::CFG_PLAY_ORDER)),
            can_reassign: exe.get(&at::G_CAN_REASSIGN) != 0,
            game_running: exe.get(&at::G_GAME_RUNNING) != 0,
            cfg_bomb_icon: BombIcon::from_int(exe.get(&at::CFG_BOMB_ICON)),
            last_first_player: exe.get(&at::G_LAST_FIRST_PLAYER),
            plasma_radius: exe.get(&at::G_PLASMA_RADIUS),
            in_key_hook: exe.get(&at::G_IN_KEY_HOOK) != 0,
            item_smoke_tracer: 0,
            item_no_guidance: 0,
            item_heat_guidance: 0,
            item_bal_guidance: 0,
            item_horz_guidance: 0,
            item_vert_guidance: 0,
            item_lazy_boy: 0,
            item_parachute: 0,
            item_battery: 0,
            item_mag_deflector: 0,
            item_shield: 0,
            item_force_shield: 0,
            item_heavy_shield: 0,
            item_super_mag: 0,
            item_auto_defense: 0,
            item_fuel_tank: 0,
            item_contact_trigger: 0,
            players: Table::new(10),
            dirt_red: 0,
            dirt_green: 0,
            dirt_blue: 0,
            shot_deflected: false,
            deflecting_player: None,
            dying_tank: None,
            tanks_settling: false,
            shadow_palette: Table::new(256),
            text_buffer: Vec::new(),
            text_buffer2: Vec::new(),
            current_shield: 0,
            mass_kill: false,
            hit_player: None,
            hit_was_shield: false,
            mountains_available: 0,
            teams: Table::new(10),
            player_keys: Table::new(10),
            living_players: 0,
            round: 0,
            current_weapon: 0,
            impact_x: 0,
            impact_y: 0,
            shot_drawn_x: Table::new(100),
            shot_drawn_y: Table::new(100),
            projectile_index: 0,
            shot_vx: 0.0,
            shot_vy: 0.0,
            shot_trace_color: 0,
            guidance_in_use: 0,
            weapon_count: 0,
            accessory_count: 0,
            first_turn_slot: 0,
            player_order: Table::new(10),
            blast_texture_width: 0,
            blast_texture_height: 0,
        }
    }
}

/// `is_dirt`
pub fn is_dirt(g: &mut Game, color: i16) -> bool {
    todo!()
}

/// `swap_players`
pub fn swap_players(g: &mut Game, a: &mut PlayerId, b: &mut PlayerId) {
    todo!()
}

/// `redraw_tank`
pub fn redraw_tank(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `ctrl_break_handler` (33a1:0004)
pub fn ctrl_break_handler(g: &mut Game) -> bool {
    todo!()
}

/// `game_main` (33a1:001d)
pub fn game_main(g: &mut Game, args: &[Vec<u8>]) {
    todo!()
}

/// `quit_program` (33a1:054a)
pub fn quit_program(g: &mut Game) {
    todo!()
}

/// `play_all_rounds` (33a1:05ee)
pub fn play_all_rounds(g: &mut Game) {
    todo!()
}

/// `human_is_alive` (33a1:06aa)
pub fn human_is_alive(g: &mut Game) -> bool {
    todo!()
}

/// `sequential_round_loop` (33a1:06eb)
pub fn sequential_round_loop(g: &mut Game) {
    todo!()
}

/// `drop_tank_on_land` (33a1:07f2)
pub fn drop_tank_on_land(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `place_tank_in_cavern` (33a1:08e7)
pub fn place_tank_in_cavern(g: &mut Game, p: PlayerId) {
    todo!()
}

/// `place_tanks` (33a1:0a43)
pub fn place_tanks(g: &mut Game) {
    todo!()
}

/// `mass_kill_everyone` (33a1:0e84)
pub fn mass_kill_everyone(g: &mut Game) {
    todo!()
}

/// `auto_defense_setup` (33a1:0f25)
pub fn auto_defense_setup(g: &mut Game) {
    todo!()
}

/// `startup_stub` (33a1:0fe5)
pub fn startup_stub(g: &mut Game) {
    todo!()
}

/// `round_is_over` (33a1:0ff5)
pub fn round_is_over(g: &mut Game) -> bool {
    todo!()
}

/// `prepare_weapon_settings` (33a1:1061)
pub fn prepare_weapon_settings(g: &mut Game) {
    todo!()
}

/// `system_menu_key_hook` (33a1:1241): F1, Alt-S, Ctrl-C and Ctrl-Q open the System Menu
pub fn system_menu_key_hook(g: &mut Game, key: i16, shift: i16) -> i16 {
    todo!()
}
