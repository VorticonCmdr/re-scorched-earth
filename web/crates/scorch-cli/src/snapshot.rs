//! Memory of the original, loaded into the port, and compared with it. `tools/oracle_scenes.py` writes the snapshots:
//! clock (8 bytes), memory from 0 to 640 KB, the four planes of the screen, the palette.
//!
//! Not in the table, because their form in Rust is different or they lie on the heap (load them in the scene if needed):
//! comments.attack_comments, comments.die_comments, computer.ai_types (only the names are loaded), config.config_name, config.config_file,
//! controlpanel.panel_win, dbgprintf.debug_fp, dialog.arena, dialog.next_dialog,
//! dialog.drag_saved, firewall.debug_file, game.players, game.teams,
//! keyboard.kb_player_keys, plasma.plasma_texture,
//! rankings.rankings_close_time (see `TIME_ZONE`), playersetup.setup_dialogs, rankings.rankings_dialogs, shield.shield_types (only the items), shop.max_cash, shop.max_interest, tankpanel.saved_area,
//! videomodes.video_modes
//!
//! Without a counterpart in Rust, because closures hold them there: all variables of drawtank.cpp and tankicon.cpp, and
//! g_shield_skip, g_shield_color, g_recolor_... of shield.cpp.
//!
//! `load_land` and `compare_land` do the kinds of land, the tables of the sky and the columns of falling dirt.

use scorch_core::bigint::BigInt;
use scorch_core::choices::{
    BlastScale, BombIcon, FlySound, PlayMode, PlayOrder, Scoring, Sky, Talking, TeamMode, Walls,
};
use scorch_core::dialog::menu_get_key_dos;
use scorch_core::digger::Tunnel;
use scorch_core::dirtcolumns::DirtColumns;
use scorch_core::environment::{DefaultLand, Land, Terrain};
use scorch_core::exe::FarPtr;
use scorch_core::game::system_menu_key_hook;
use scorch_core::guidance::{homing_step, horz_guidance_step, lazy_boy_step};
use scorch_core::keyboard::{kb_poll_ascii, kb_poll_scan};
use scorch_core::liquid::Drop;
use scorch_core::mirvdmg::mirv_split;
use scorch_core::platform::num::{int, unsigned};
use scorch_core::play::ClickArea;
use scorch_core::player::{Player, PlayerId, Target};
use scorch_core::pointer::ShapePixel;
use scorch_core::projectiles::{Bounce, Digging, Motion, Projectile, StepRates, draw_shot_big, draw_shot_small};
use scorch_core::ranges::ScannedMountain;
use scorch_core::roller::roller_step;
use scorch_core::shotfall::is_shot_falling;
use scorch_core::state::Game;
use scorch_core::table::Table;
use scorch_core::teams::Team;
use std::fmt::Debug;

const WEAPONS: usize = 0x11f6;
const DGROUP: usize = 0x5f380;
const PLAYERS: usize = 0xd568;
const PLAYER_SIZE: usize = 0xca;
const TEAMS: usize = 0xe1ec;
const TEAM_SIZE: usize = 0x16;
const RAM: usize = 0xa0000;

const MAX_CASH: usize = 0xcc76;
const MAX_INTEREST: usize = 0xcc7a;
const RANDOM_TABLE: usize = 0xea12;
const RANDOM_INDEX: usize = 0xec06;
const GAUSS_HAS_SPARE: usize = 0x5ede;
const GAUSS_SPARE: usize = 0xec08;
const RAND_STATE: usize = 0xc2e6;
const AI_TYPES: usize = 0x0272;
const SHIELD_TYPES: usize = 0x616c;
const CURRENT_SHIELD: usize = 0xe1de;
const STATUS_AREAS: usize = 0x56ae;
const PALETTE_BUFFER: usize = 0x6862;
const RANKINGS_CLOSE_TIME: usize = 0xec40;
/// `time` of Borland takes the clock of the computer for New York and adds these seconds in June; `Machine::time` does not.
const TIME_ZONE: i32 = 4 * 3600;
const RANDOM_LAND: usize = 0xd4be;
const SCANNED_LAND: usize = 0xd4ce;
const TERRAIN: usize = 0xd4dc;
const STAR_FACTORS: usize = 0x623e;
const SKY_ROW_COLORS: usize = 0x6242;
const SKY_BITMAP: usize = 0x6246;
const DIRT_COLUMNS: usize = 0xce18;
const MENU_GET_KEY: usize = 0x6ff6;
/// null, or `system_menu_key_hook`
const KB_HOOK: usize = 0xd0b4;
const RAW_KEY_FN: usize = 0xf056;
const POINTER_ARROW: usize = 0x703a;
const POINTER_SAVED: usize = 0xf1f8;
const POINTER_SHAPE: usize = 0xf230;
/// 4f19:5c97
const MENU_GET_KEY_DOS: usize = 0x4_f190 + 0x5c97;
const BLAST_TEXTURE: usize = 0x5104;
const STEP_HOOKS: usize = 0x1c80;
const DRAW_SHOT_FN: usize = 0x1c8a;
const PROJECTILES: usize = 0xceb8;
const PROJECTILE_SIZE: usize = 0x6c;

pub struct Snapshot(Vec<u8>);

impl Snapshot {
    pub fn new(bytes: Vec<u8>) -> Self {
        assert!(bytes.len() >= 8 + RAM + 0x40000 + 768, "size of the snapshot");
        Self(bytes)
    }

    /// Bytes at a linear address.
    pub fn at(&self, address: usize) -> &[u8] {
        &self.0[8 + address..]
    }

    /// Bytes of a variable in the data segment.
    pub fn data(&self, offset: usize) -> &[u8] {
        self.at(DGROUP + offset)
    }

    /// The linear address that a far pointer at this address holds; `None` for a null pointer.
    pub fn pointer(&self, address: usize) -> Option<usize> {
        let word = |i| usize::from(u16::take(&self.at(address)[i..]));
        let linear = word(2) * 16 + word(0);
        (linear != 0).then_some(linear)
    }

    pub fn text(&self, address: usize) -> Vec<u8> {
        self.at(address).iter().copied().take_while(|c| *c != 0).collect()
    }

    fn big(&self, address: usize) -> BigInt {
        let Some(record) = self.pointer(address) else { return BigInt::default() };
        let size = usize::from(u16::take(&self.at(record)[4..]));
        let digits = self.pointer(record).unwrap_or_default();
        BigInt::from_words((0..size).map(|i| u16::take(&self.at(digits)[2 * i..])).collect())
    }

    fn clock(&self) -> u64 {
        self.0.as_chunks().0.first().map_or(0, |b| u64::from_le_bytes(*b))
    }

    fn screen(&self) -> &[u8] {
        &self.0[8 + RAM..8 + RAM + 0x40000]
    }

    /// The pixels, if it is a mode of Fastgraph.
    fn pixels(&self) -> &[u8] {
        &self.0[8 + RAM + 0x40000 + 768..]
    }

    fn player(&self, i: usize) -> Player {
        let a = DGROUP + PLAYERS + i * PLAYER_SIZE;
        let v = |o: usize| i16::take(&self.at(a)[o..]);
        let list = |o: usize, n: usize| Table::from((0..n).map(|i| v(o + 2 * i)).collect::<Vec<_>>());
        let place = |o: usize, base: usize, size: usize| self.pointer(a + o).map(|p| int((p - DGROUP - base) / size));
        let target = self.pointer(a + 0xae).map(|p| match p.checked_sub(DGROUP + PLAYERS) {
            Some(d) if d < 10 * PLAYER_SIZE => Target::Player(PlayerId::new(int(d / PLAYER_SIZE))),
            _ => Target::Ground,
        });
        Player {
            tank_type: v(0),
            barrel_length: v(2),
            turret_dx: v(4),
            turret_dy: v(6),
            half_width: v(8),
            height: v(0xa),
            parachute_open: v(0xc) != 0,
            x: v(0xe),
            y: v(0x10),
            barrel_x: v(0x12),
            barrel_y: v(0x14),
            weapon: v(0x16),
            alive: v(0x18) != 0,
            color: v(0x1a),
            red: v(0x1c),
            green: v(0x1e),
            blue: v(0x20),
            computer_type: v(0x22),
            type_hidden: v(0x24),
            field_26: v(0x26),
            parachute_ready: v(0x28) != 0,
            trigger_on: v(0x2a) != 0,
            parachute_threshold: v(0x2c),
            shots_in_flight: v(0x2e),
            team: v(0x30),
            aim_angle: v(0x32),
            aim_power: v(0x34),
            aim_weapon: v(0x36),
            shots_at_target: v(0x38),
            target_x: v(0x3a),
            target_y: v(0x3c),
            grudge_game: list(0x52, 10),
            grudge_round: list(0x66, 10),
            not_a_target: list(0x7a, 10),
            ai_method: place(0x8e, AI_TYPES, 16),
            angle: v(0x92),
            facing: v(0x94),
            shield_energy: v(0x96),
            mag_charge: v(0x98),
            guidance: v(0x9a),
            max_power: v(0x9c),
            power: v(0x9e),
            index: v(0xa0),
            health: i32::take(&self.at(a)[0xa2..]),
            max_health: i32::take(&self.at(a)[0xa6..]),
            fuel: v(0xaa),
            rounds_won: v(0xac),
            target,
            inventory: self.pointer(a + 0xb2).map_or_else(Table::default, |p| {
                Table::from((0..48).map(|i| i16::take(&self.at(p)[2 * i..])).collect::<Vec<_>>())
            }),
            name: self.pointer(a + 0xb6).map_or_else(Vec::new, |p| self.text(p)),
            score: self.big(a + 0xba),
            cash: self.big(a + 0xbe),
            interest: self.big(a + 0xc2),
            shield: place(0xc6, SHIELD_TYPES, 16).unwrap_or_default(),
        }
    }

    /// The kind that `g_current_shield` points to
    fn current_shield(&self) -> i16 {
        self.pointer(DGROUP + CURRENT_SHIELD).map_or(0, |p| int((p - DGROUP - SHIELD_TYPES) / 16))
    }

    /// `g_status_areas`; only the first `g_status_click_areas` of them count.
    fn status_area(&self, i: usize) -> ClickArea {
        let [x1, y1, x2, y2, left_key, right_key] = <[i16; 6]>::take(self.data(STATUS_AREAS + 12 * i));
        ClickArea { x1, y1, x2, y2, left_key, right_key }
    }

    fn team(&self, i: usize) -> Team {
        let a = DGROUP + TEAMS + i * TEAM_SIZE;
        let v = |o: usize| i16::take(&self.at(a)[o..]);
        Team {
            members: v(0),
            kind: v(2),
            rounds: v(4),
            name: self.pointer(a + 6).map_or_else(Vec::new, |p| self.text(p)),
            score: self.big(a + 0xa),
            cash: self.big(a + 0xe),
            interest: self.big(a + 0x12),
        }
    }
}

/// A value in the memory of the original.
pub trait Cell: Sized + Debug {
    const SIZE: usize;
    fn take(b: &[u8]) -> Self;

    fn load(&mut self, b: &[u8]) {
        *self = Self::take(b);
    }

    fn differs(&self, b: &[u8]) -> Option<String> {
        let (ours, theirs) = (format!("{self:?}"), format!("{:?}", Self::take(b)));
        (ours != theirs).then(|| format!("{ours} instead of {theirs}"))
    }
}

macro_rules! numbers {
    ($($t:ty)+) => {$(
        impl Cell for $t {
            const SIZE: usize = size_of::<$t>();
            fn take(b: &[u8]) -> Self {
                b.first_chunk().map_or_else(<$t>::default, |b| <$t>::from_le_bytes(*b))
            }
        }
    )+};
}
numbers!(i8 u8 i16 u16 i32 u32);

impl Cell for f64 {
    const SIZE: usize = 8;
    fn take(b: &[u8]) -> Self {
        b.first_chunk().map_or(0.0, |b| Self::from_le_bytes(*b))
    }
}

impl Cell for bool {
    const SIZE: usize = 2;
    fn take(b: &[u8]) -> Self {
        i16::take(b) != 0
    }
}

macro_rules! menus {
    ($($t:ty)+) => {$(
        impl Cell for $t {
            const SIZE: usize = 2;
            fn take(b: &[u8]) -> Self {
                Self::from_int(i16::take(b))
            }
        }
    )+};
}
menus!(BlastScale BombIcon FlySound PlayMode PlayOrder Scoring Sky Talking TeamMode Walls);

/// -1 = not set
impl Cell for Option<FlySound> {
    const SIZE: usize = 2;
    fn take(b: &[u8]) -> Self {
        Some(i16::take(b)).filter(|n| *n >= 0).map(FlySound::from_int)
    }
}

/// A pointer to a player
impl Cell for Option<PlayerId> {
    const SIZE: usize = 4;
    fn take(b: &[u8]) -> Self {
        let linear = usize::from(u16::take(&b[2..])) * 16 + usize::from(u16::take(b));
        linear.checked_sub(DGROUP + PLAYERS).map(|d| PlayerId::new(int(d / PLAYER_SIZE)))
    }
}

impl Cell for PlayerId {
    const SIZE: usize = 4;
    fn take(b: &[u8]) -> Self {
        <Option<Self> as Cell>::take(b).unwrap_or(Self::NOBODY)
    }
}

impl<T: Cell, const N: usize> Cell for [T; N] {
    const SIZE: usize = N * T::SIZE;
    fn take(b: &[u8]) -> Self {
        std::array::from_fn(|i| T::take(&b[i * T::SIZE..]))
    }
}

/// `struct { int x, y; }`
impl Cell for (i16, i16) {
    const SIZE: usize = 4;
    fn take(b: &[u8]) -> Self {
        (i16::take(b), i16::take(&b[2..]))
    }
}

impl Cell for Option<Bounce> {
    const SIZE: usize = 2;
    fn take(b: &[u8]) -> Self {
        match i16::take(b) {
            1 => Some(Bounce::Wall),
            2 => Some(Bounce::CeilingOrFloor),
            3 => Some(Bounce::Shield),
            _ => None,
        }
    }
}

impl Cell for StepRates {
    const SIZE: usize = 24;
    fn take(b: &[u8]) -> Self {
        Self { gravity: f64::take(b), wind: f64::take(&b[8..]), time: f64::take(&b[16..]) }
    }
}

impl Cell for Tunnel {
    const SIZE: usize = 10;
    fn take(b: &[u8]) -> Self {
        let [x, y, next_x, next_y, dir] = <[i16; 5]>::take(b);
        Self { x, y, next_x, next_y, dir }
    }
}

impl Cell for Drop {
    const SIZE: usize = 6;
    fn take(b: &[u8]) -> Self {
        let [x, y, next] = <[i16; 3]>::take(b);
        Self { x, y, next }
    }
}

/// A function that changes a shot before or after each step
fn code(b: &[u8]) -> (u16, u16) {
    (u16::take(&b[2..]), u16::take(b))
}

/// `struct Projectile` in `projectiles.cpp`. An unused place can hold anything.
impl Cell for Projectile {
    const SIZE: usize = PROJECTILE_SIZE;
    fn take(b: &[u8]) -> Self {
        let v = |o: usize| i16::take(&b[o..]);
        let d = |o: usize| f64::take(&b[o..]);
        let player = |o: usize| {
            let linear = usize::from(u16::take(&b[o + 2..])) * 16 + usize::from(u16::take(&b[o..]));
            linear
                .checked_sub(DGROUP + PLAYERS)
                .map(|d| d / PLAYER_SIZE)
                .filter(|i| *i < 10)
                .map(int)
                .map(PlayerId::new)
        };
        let step: Option<fn(&mut Game) -> bool> = match code(&b[0x4c..]) {
            (0x2e50, 0x00cf) => Some(lazy_boy_step),
            (0x2e50, 0x099c) => Some(homing_step),
            (0x2e50, 0x0c30) => Some(horz_guidance_step),
            (0x3fbd, 0x027b) => Some(roller_step),
            _ => None,
        };
        Self {
            x: v(0),
            y: v(2),
            motion: Motion { vx: d(4), vy: d(0xc), px: d(0x14), py: d(0x1c) },
            guidance: v(0x24),
            weapon: v(0x26),
            trace_color: v(0x28),
            owner: player(0x2a).unwrap_or_default(),
            has_trigger: v(0x2e) != 0,
            bounces: v(0x30),
            bounce_factor: d(0x32),
            pooled: v(0x3a) & 1 != 0,
            in_use: v(0x3c) == 1,
            target: player(0x3e).map(Target::Player).or_else(|| (code(&b[0x3e..]) != (0, 0)).then_some(Target::Ground)),
            target_x: v(0x44),
            target_y: v(0x46),
            drawn: v(0x48) != 0,
            in_dirt: match v(0x4a) {
                0 => Digging::Never,
                1 => Digging::Inside,
                _ => Digging::Outside,
            },
            step,
            split: (code(&b[0x50..]) == (0x4bac, 0)).then_some(is_shot_falling),
            leaps: v(0x54),
            leap_power: d(0x56),
            leap_angle: d(0x5e),
            side_x: v(0x66),
            side_y: v(0x68),
            explode_on_pass: v(0x6a) == 1,
        }
    }
}

/// An array keeps the length that `State::new` has given it.
impl<T: Cell> Cell for Table<T> {
    const SIZE: usize = 0;
    fn take(_: &[u8]) -> Self {
        Self::from(Vec::new())
    }

    fn load(&mut self, b: &[u8]) {
        for (i, v) in self.iter_mut().enumerate() {
            v.load(&b[i * T::SIZE..]);
        }
    }

    fn differs(&self, b: &[u8]) -> Option<String> {
        self.iter().enumerate().find_map(|(i, v)| v.differs(&b[i * T::SIZE..]).map(|d| format!("[{i}]: {d}")))
    }
}

/// `char name[n]`: up to the first 0
impl Cell for Vec<u8> {
    const SIZE: usize = 0;
    fn take(b: &[u8]) -> Self {
        b.iter().copied().take_while(|c| *c != 0).collect()
    }
}

/// Address and place in `Game` of each variable.
macro_rules! variables {
    ($($offset:literal $module:ident.$field:ident,)+) => {
        fn load_variables(s: &Snapshot, g: &mut Game) {
            $(g.$module.$field.load(s.data($offset));)+
        }

        fn compare_variables(s: &Snapshot, g: &Game, out: &mut Vec<String>) {
            $(if let Some(d) = g.$module.$field.differs(s.data($offset)) {
                out.push(format!(concat!(stringify!($module.$field), " = {}"), d));
            })+
        }
    };
}

variables! {
    0xcc9a clearpath.path_blocked,
    0xcc9c clearpath.path_count,
    0x0128 comments.comments_not_loaded,
    0x0aa8 config.config_exists,
    0x1be6 controlpanel.guidance_widoff,
    0x1bfe controlpanel.shield_widoff,
    0x1c16 controlpanel.control_panel_active,
    0x1c18 controlpanel.control_panel_drawn,
    0x1c1a controlpanel.panel_geom_dirty,
    0xce3a controlpanel.wid_shield_btn,
    0xce3c controlpanel.wid_guidance,
    0xce3e controlpanel.wid_shield,
    0xce40 controlpanel.wid_x40,
    0xce42 controlpanel.wid_trigger,
    0xce44 controlpanel.wid_pchute_icon,
    0xce46 controlpanel.wid_parachute,
    0xce48 controlpanel.wid_x48,
    0xce4a controlpanel.wid_x4a,
    0x6e64 dbgprintf.debug_output,
    0x6e66 dbgprintf.debug_first,
    0x6fe8 dialog.dialog_skip_save,
    0x6fee dialog.next_dialog_redraw,
    0x6ff0 dialog.dialog_pushed_key,
    0x6ff2 dialog.radio_outer_radius,
    0x6ff4 dialog.radio_inner_radius,
    0xf054 dialog.menu_input_was_mouse,
    0xf05a dialog.menu_text_buffer,
    0xf15a dialog.text_edit_buffer,
    0x0b16 digger.tunnel_idle_steps,
    0xcd1e digger.tunnels,
    0xcde6 digger.tunnel_count,
    0xcde8 digger.tunnels_left,
    0xcdea digger.tunnel_xmin,
    0xcdec digger.tunnel_xmax,
    0xcdee digger.tunnel_explodes,
    0xcdf0 digger.tunnel_straight,
    0x0b26 dirtcolumns.dirt_alloc_flag,
    0x683a disc.distance_wrapped,
    0xee7e disc.disc_ring_low,
    0xee80 disc.disc_ring_high,
    0xee86 disc.disc_center_x,
    0xee88 disc.disc_center_y,
    0xee8a disc.disc_color,
    0x1c68 droptanks.fall_ticks,
    0xce58 droptanks.unsupported,
    0xce6c droptanks.has_fallen,
    0xce80 droptanks.fall_damage,
    0xd4e0 environment.wind_text_x,
    0xd4e2 environment.wind_text_y,
    0xd4e4 environment.dirt_color_count,
    0xd4e6 environment.dirt_colors,
    0xec54 filedlg.file_answer,
    0xec56 filedlg.file_field,
    0xec58 filedlg.file_has_name,
    0xec5a filedlg.file_name,
    0x1d72 firewall.debug_log_open,
    0x1d74 firewall.firewall_flag,
    0x1d7a firewall.firewall_count,
    0xcf5e flame.flame_color,
    0x70e2 font.mark_hotkeys,
    0xf2d8 font.hotkey_color,
    0xcf64 funky.funky_ends,
    0xcf8c funky.funky_index,
    0xcf8e funky.funky_erasing,
    0xecc0 fuzzyblast.blast_xmin,
    0xecc2 fuzzyblast.blast_ymin,
    0xecc4 fuzzyblast.blast_xmax,
    0xecc6 fuzzyblast.blast_ymax,
    0x50d4 game.cfg_maxplayers,
    0x50d6 game.turn_active,
    0x50d8 game.is_cavern,
    0x50da game.explosion_scale,
    0x50e2 game.in_round,
    0x50e8 game.team_count,
    0x50ea game.cfg_team_mode,
    0x50ec game.dirt_settling,
    0x50ee game.cfg_fast_computers,
    0x50f0 game.fast_mode,
    0x50f2 game.mayhem,
    0x50f4 game.unused_50f4,
    0x50f6 game.leave_game,
    0x50f8 game.traces_on_screen,
    0x50fa game.cfg_changing_wind,
    0x50fc game.cfg_extra_dirt,
    0x50fe game.cfg_useless_items,
    0x5108 game.auto_defense_panel,
    0x510a game.cfg_lowmem,
    0x510e game.walls_wrap,
    0x5110 game.cfg_sky,
    0x5112 game.cfg_explosion_scale,
    0x5114 game.cfg_damage_tanks_on_impact,
    0x5116 game.cfg_falling_delay,
    0x5118 game.cfg_talking_tanks,
    0x511a game.cfg_talk_probability,
    0x511c game.cfg_talk_delay,
    0x512a game.cfg_gravity,
    0x5132 game.cfg_mtn_percent,
    0x513a game.cfg_tunnelling,
    0x513c game.cfg_hostile_environment,
    0x513e game.cfg_edges_extend,
    0x5140 game.cfg_fire_delay,
    0x5142 game.cfg_status_bar,
    0x5146 game.cfg_fly_sound,
    0x5148 game.cfg_scoring,
    0x514a game.cfg_free_market,
    0x514c game.dirt_settle_defer,
    0x514e game.invisible_shots,
    0x5150 game.cfg_random_land,
    0x5154 game.wall_type,
    0x5156 game.cfg_elastic,
    0x5158 game.cfg_suspend_dirt_inv,
    0x515a game.wind,
    0x515c game.cfg_max_wind,
    0x515e game.cfg_computers_buy,
    0x5160 game.cfg_maxrounds,
    0x5162 game.cfg_falling_tanks,
    0x5168 game.cfg_trace,
    0x516a game.cfg_initial_cash,
    0x516e game.cfg_land1,
    0x5170 game.cfg_land2,
    0x5172 game.cfg_flatland,
    0x5174 game.dirt_min_x,
    0x5176 game.dirt_max_x,
    0x5178 game.air_drag,
    0x5180 game.cfg_air_viscosity,
    0x5182 game.current_player,
    0x5188 game.cfg_play_mode,
    0x518a game.cfg_arms,
    0x5190 game.cfg_interest_rate,
    0x519c game.cfg_play_order,
    0x519e game.can_reassign,
    0x51a0 game.game_running,
    0x51a2 game.cfg_bomb_icon,
    0x51a4 game.last_first_player,
    0x51a6 game.plasma_radius,
    0x51a8 game.in_key_hook,
    0xd546 game.item_smoke_tracer,
    0xd548 game.item_no_guidance,
    0xd54a game.item_heat_guidance,
    0xd54c game.item_bal_guidance,
    0xd54e game.item_horz_guidance,
    0xd550 game.item_vert_guidance,
    0xd552 game.item_lazy_boy,
    0xd554 game.item_parachute,
    0xd556 game.item_battery,
    0xd558 game.item_mag_deflector,
    0xd55a game.item_shield,
    0xd55c game.item_force_shield,
    0xd55e game.item_heavy_shield,
    0xd560 game.item_super_mag,
    0xd562 game.item_auto_defense,
    0xd564 game.item_fuel_tank,
    0xd566 game.item_contact_trigger,
    0xdd4c game.dirt_red,
    0xdd4e game.dirt_green,
    0xdd50 game.dirt_blue,
    0xdd52 game.shot_deflected,
    0xdd54 game.deflecting_player,
    0xdd58 game.dying_tank,
    0xdd5c game.tanks_settling,
    0xdd5e game.shadow_palette,
    0xe05e game.text_buffer,
    0xe15e game.text_buffer2,
    0xe1e2 game.mass_kill,
    0xe1e4 game.hit_player,
    0xe1e8 game.hit_was_shield,
    0xe1ea game.mountains_available,
    0xe2c8 game.player_keys,
    0xe340 game.living_players,
    0xe342 game.round,
    0xe344 game.current_weapon,
    0xe346 game.impact_x,
    0xe348 game.impact_y,
    0xe34a game.shot_drawn_x,
    0xe412 game.shot_drawn_y,
    0xe4da game.projectile_index,
    0xe4dc game.shot_vx,
    0xe4e4 game.shot_vy,
    0xe4ec game.shot_trace_color,
    0xe4ee game.guidance_in_use,
    0xe4f0 game.weapon_count,
    0xe4f2 game.accessory_count,
    0xe4f4 game.first_turn_slot,
    0xe4f6 game.player_order,
    0xe51e game.blast_texture_width,
    0xe520 game.blast_texture_height,
    0x6e26 gfxvars.graphics_mode,
    0x6e28 gfxvars.box_edge_rows,
    0x6e2a gfxvars.draw_color,
    0x6e2c gfxvars.color_count,
    0x6e2e gfxvars.cfg_mouse_rate,
    0x6e36 gfxvars.mouse_scale_x,
    0x6e3e gfxvars.mouse_present,
    0x6e40 gfxvars.joystick_present,
    0x6e42 gfxvars.use_joystick,
    0x6e44 gfxvars.joy_dead_zone,
    0x6e4e gfxvars.joystick_scale_x,
    0x6e56 gfxvars.joystick_rest_x,
    0x6e58 gfxvars.joystick_rest_y,
    0x6e5a gfxvars.pixel_aspect,
    0xef20 gfxvars.color_cursor,
    0xef22 gfxvars.color_text,
    0xef24 gfxvars.color_disabled,
    0xef26 gfxvars.color_white,
    0xef28 gfxvars.color_panel,
    0xef2a gfxvars.color_grey45,
    0xef2c gfxvars.color_black,
    0xef2e gfxvars.color_light_edge,
    0xef30 gfxvars.color_dark_edge,
    0xef32 gfxvars.color_shadow_edge,
    0xef34 gfxvars.aspect_scale_x,
    0xef36 gfxvars.aspect_scale_y,
    0xef38 gfxvars.field_bottom,
    0xef3a gfxvars.screen_bottom,
    0xef3c gfxvars.field_right,
    0xef3e gfxvars.screen_right,
    0xef40 gfxvars.field_top,
    0xef42 gfxvars.field_left,
    0xef44 gfxvars.use_mouse,
    0xef46 gfxvars.cfg_sound,
    0x31f4 guidance.lazy_boy_steps,
    0x6ed6 initgfx.gfx_ready,
    0x4fc8 intdist.id_win_x,
    0xd080 intdist.identified_player,
    0xd084 intdist.id_win_y,
    0x6482 inventory.inventory_columns,
    0xed60 inventory.inventory_items,
    0xee28 inventory.inventory_cursor_col,
    0xee2a inventory.inventory_cursor_row,
    0xee2c inventory.inventory_count,
    0xee2e inventory.inventory_player,
    0xee32 inventory.inventory_mode,
    0xd086 itemdesc.item_sel,
    0x1bb6 items.item_count,
    0x1bb8 items.items_dirty,
    0x502e keyboard.cfg_bios_keyboard,
    0x5030 keyboard.kb_mode,
    0x5032 keyboard.kb_head,
    0x5034 keyboard.kb_tail,
    0xd0b2 keyboard.key_modifiers,
    0xd0b8 keyboard.last_scan,
    0xd0ba keyboard.key_owner,
    0xd1be keyboard.key_down,
    0xd2be keyboard.kb_scans,
    0xd3be keyboard.kb_mods,
    0x50ac laser.plasma_anim,
    0xd506 laser.laser_energy,
    0xd508 laser.laser_wave_a,
    0xd526 laser.laser_wave_b,
    0xd544 laser.laser_wave_pos,
    0xee34 lightning.bolt_x,
    0xee36 lightning.bolt_y,
    0xee38 lightning.bolt_flag38,
    0xee3a lightning.bolt_flag3a,
    0xee3c lightning.bolt_minx,
    0xee3e lightning.bolt_maxx,
    0xee40 lightning.bolt_maxy,
    0xee42 lightning.bolt_count,
    0xee44 lightning.bolt_tank_hit,
    0xec88 lineoff.shooter_has_clear_line,
    0xec8a lineoff.line_is_clear,
    0x567e liquid.flicker_green,
    0x5680 liquid.flicker_blue,
    0xe702 liquid.liquid_color,
    0xe704 liquid.liquid_points,
    0xe754 liquid.drops,
    0xe9b2 liquid.liquid_free,
    0xe9b4 liquid.drop_next,
    0xe9b6 liquid.drop_wrapped,
    0xe9b8 liquid.liquid_point_count,
    0xe9ba liquid.liquid_head,
    0x6310 mainmenu.quiet_sky,
    0x6312 mainmenu.cfg_graphics_mode_saved,
    0x6314 mainmenu.settings_unsaved,
    0xecd4 mainmenu.menu_ecd4,
    0xecd6 mainmenu.menu_ecd6,
    0xecd8 mainmenu.cfg_attack_comments,
    0xed18 mainmenu.cfg_die_comments,
    0xed58 mainmenu.small_menu,
    0xe522 meteor.meteor_tail,
    0xe55e meteor.meteor_phase,
    0xe560 meteor.meteor_color,
    0x529c mirvdmg.mirv_hits,
    0xe56c mirvdmg.mirv_landed,
    0xe9cc plasma.pd_w,
    0xe9ce plasma.pd_h,
    0xe9d2 plasma.pd_range,
    0xe9bc plasmafx.plasma_box_x0,
    0xe9be plasmafx.plasma_box_y0,
    0xe9d4 play.status_x,
    0xe9e8 play.status2_x,
    0xea10 play.status_click_areas,
    0x581e player.contrast_count,
    0x4fe0 playersetup.setup_last_tank_type,
    0x4fe2 playersetup.setup_last_page,
    0x4fe4 playersetup.setup_last_computer_type,
    0x5006 playersetup.setup_done_enabled,
    0x5008 playersetup.setup_idle_count,
    0x500a playersetup.setup_first_page,
    0x500c playersetup.setup_is_edit,
    0xd088 playersetup.setup_done,
    0xd08a playersetup.setup_height,
    0xd08c playersetup.setup_type,
    0xd08e playersetup.setup_keys,
    0xd09a playersetup.setup_tank,
    0xd09c playersetup.setup_page_slider,
    0xd09e playersetup.setup_name,
    0xd0ac playersetup.setup_page,
    0x7030 pointer.pointer_on,
    0x7032 pointer.pointer_show_count,
    0x7034 pointer.pointer_shape_id,
    0x7036 pointer.pointer_x,
    0x7038 pointer.pointer_y,
    0xf1ee pointer.pointer_min_x,
    0xf1f0 pointer.pointer_min_y,
    0xf1f2 pointer.pointer_width,
    0xf1f4 pointer.pointer_height,
    0x1c76 projectiles.shot_has_trigger,
    0x1c78 projectiles.projectiles_active,
    0x1c7a projectiles.shot_bounced_off_shield,
    0x1c7c projectiles.projectile_slots,
    0x1c7e projectiles.shot_in_dirt,
    0x1c84 projectiles.nofloat,
    0x1c86 projectiles.machine_speed,
    0xce94 projectiles.detonation_count,
    0xce96 projectiles.shot_start_y,
    0xce98 projectiles.shot_ended,
    0xce9a projectiles.shot_bounce,
    0xce9c projectiles.step,
    0xceb4 projectiles.ground_y_left,
    0xceb6 projectiles.ground_y_right,
    0xcebc projectiles.mirv_warheads_left,
    0xcebe projectiles.mips_a,
    0xcec6 projectiles.mips_b,
    0x5f54 ranges.mountain_count,
    0x6022 rankings.rankings_show_teams,
    0xec10 rankings.player_ranking,
    0xec24 rankings.team_ranking,
    0xec44 rankings.rankings_leader_color,
    0x60a6 reassign.type_width_known,
    0xec46 reassign.name_width,
    0xec48 reassign.type_width,
    0xec4a retreat.retreat_answer,
    0xec4c riotfire.riot_match,
    0xec4e riotfire.riot_color,
    0xec50 riotfire.riot_min_col,
    0xec52 riotfire.riot_max_col,
    0x6110 roller.step_accum,
    0xce1c scatter.scat_x0,
    0xce1e scatter.scat_y0,
    0xce20 scatter.scat_xmax,
    0xce22 scatter.scat_ymax,
    0xce24 scatter.scat_index,
    0xce28 scatter.scat_interleave,
    0xce2c scatter.scat_end,
    0xce30 scatter.scat_totbits,
    0xce32 scatter.scat_xsmaller,
    0xce50 screenwipe.wipe_x1,
    0xce52 screenwipe.wipe_y1,
    0xce54 screenwipe.wipe_x2,
    0xce56 screenwipe.wipe_y2,
    0x613c sell.sell_factor,
    0xec6c sell.sell_qty_index,
    0xec6e sell.sell_quantity,
    0xec70 sell.sell_done,
    0xec72 sell.sell_qty_ctrl,
    0xec74 sell.sell_price_ctrl,
    0xec76 sell.sell_item,
    0xec78 sell.sell_player,
    0x00e2 shop.shop_redraw_arrows,
    0x00ec shop.shop_animation,
    0x00ee shop.shop_header_new,
    0x00f0 shop.shop_bars_new,
    0xcaae shop.shop_up_button,
    0xcab0 shop.shop_down_button,
    0xcab2 shop.shop_slider,
    0xcab4 shop.shop_category,
    0xcab6 shop.shop_cursor,
    0xcab8 shop.shop_player,
    0xcabc shop.shop_can_scroll,
    0xcabe shop.shop_rows,
    0xcac0 shop.shop_item_count,
    0xcac2 shop.shop_first_item,
    0xcac4 shop.shop_last_item,
    0xcac6 shop.shop_row,
    0xcba2 shop.shop_slider_stops,
    0xcbae shop.shop_items,
    0xcc7e shop.bar_cash_text_x,
    0xcc80 shop.bar_cash_x,
    0xcc82 shop.bar_interest_text_x,
    0xcc84 shop.bar_interest_x,
    0xcc86 shop.head_name_x,
    0xcc88 shop.head_cash_text_x,
    0xcc8a shop.head_cash_x,
    0xcc8c shop.head_rounds_x,
    0x6218 simround.simul_computer_turn,
    0xec8c simround.simul_computers,
    0xeca0 simround.simul_computer_count,
    0x322c sineland.wave_count,
    0xcf90 sineland.wave_frequency,
    0xcfe0 sineland.wave_height,
    0xd030 sineland.wave_phase,
    0x621a sky.setting_up_file_land,
    0x623c sky.sky_was_random,
    0x624c sky.stars_made,
    0xecb8 sky.sky_height,
    0xecba sky.sky_column_bytes,
    0xecbc sky.sky_lowest_row,
    0xecbe sky.cloud_step,
    0x648e sysmenu.saved_fly_sound,
    0xee46 sysmenu.yes_no_answer,
    0x539e tankpanel.move_dirty,
    0xe6fc tankpanel.panel_x,
    0xee64 teams.grid_x,
    0xee66 teams.grid_y,
    0xee68 teams.grid_column,
    0xee6a teams.grid_cell,
    0xee6c teams.grid_row,
    0xee6e teams.grid_top,
    0xee8c tracer.blast_lo,
    0xee8e tracer.blast_hi,
    0xee90 tracer.tex_ox,
    0xee92 tracer.tex_oy,
    0x681c updatewin.update_x,
    0xee7a updatewin.update_in_shop,
    0xee7c updatewin.update_y,
    0xce34 walkline.ball_cx,
    0xce36 walkline.ball_cy,
    0xce38 walkline.ball_color,
    0xee9c uidisc.ui_center_x,
    0xee9e uidisc.ui_center_y,
}

impl Snapshot {
    fn rankings_close_time(&self) -> i32 {
        i32::take(self.data(RANKINGS_CLOSE_TIME)) - TIME_ZONE
    }

    /// An array on the heap; empty if the pointer is null
    fn array(&self, pointer: usize, length: i16) -> Table<i16> {
        self.pointer(pointer).map_or_else(Table::default, |p| {
            Table::from(
                (0..usize::from(length.unsigned_abs())).map(|i| i16::take(&self.at(p)[2 * i..])).collect::<Vec<_>>(),
            )
        })
    }

    fn land(&self, offset: usize) -> Land {
        let v = |o: usize| i16::take(&self.data(offset)[o..]);
        Land { ceiling: v(2) != 0, bottom: v(4), top: v(6), direction: v(8) }
    }

    fn random_land(&self) -> DefaultLand {
        let v = |o: usize| i16::take(&self.data(RANDOM_LAND)[o..]);
        DefaultLand { land: self.land(RANDOM_LAND), bumpiness: v(0xa), steepness: v(0xc), flat: v(0xe) != 0 }
    }

    fn scanned_land(&self) -> ScannedMountain {
        let name = self.pointer(DGROUP + SCANNED_LAND + 0xa).map(|p| self.text(p));
        ScannedMountain { land: self.land(SCANNED_LAND), file_name: name }
    }

    fn terrain(&self) -> Terrain {
        if self.pointer(DGROUP + TERRAIN) == Some(DGROUP + SCANNED_LAND) { Terrain::Scanned } else { Terrain::Random }
    }

    fn sky_bitmap(&self, g: &Game) -> Table<Vec<u8>> {
        let bytes = usize::from(g.sky.sky_column_bytes.unsigned_abs());
        let columns = self.pointer(DGROUP + SKY_BITMAP).into_iter().flat_map(|p| {
            (0..=usize::from(g.gfxvars.screen_right.unsigned_abs()))
                .map(move |x| self.pointer(p + 4 * x).unwrap_or_default())
        });
        Table::from(columns.map(|p| self.at(p)[..bytes].to_vec()).collect::<Vec<_>>())
    }

    fn load_land(&self, g: &mut Game) {
        g.environment.random_land = self.random_land();
        g.environment.scanned_land = self.scanned_land();
        g.environment.terrain = self.terrain();
        g.sky.star_factors = self.array(DGROUP + STAR_FACTORS, g.gfxvars.screen_bottom + 1);
        g.sky.sky_row_colors = self.array(DGROUP + SKY_ROW_COLORS, g.gfxvars.screen_bottom + 1);
        g.sky.sky_bitmap = self.sky_bitmap(g);
        let columns = self.pointer(DGROUP + DIRT_COLUMNS);
        let column = |i: usize| columns.map_or_else(Table::default, |p| self.array(p + 4 * i, g.gfxvars.screen_right));
        g.dirtcolumns.dirt_columns = DirtColumns { top: column(0), gap: column(1), x: column(2) };
    }

    /// The tables of the sky only in the field, and only as far as the sky of now has filled them: the rest is what was on the
    /// heap before.
    fn compare_land(&self, g: &Game, out: &mut Vec<String>) {
        let mut same = |what: &str, ours: String, theirs: String| {
            if ours != theirs {
                out.push(format!("{what} = {ours} instead of {theirs}"));
            }
        };
        same("random_land", format!("{:?}", g.environment.random_land), format!("{:?}", self.random_land()));
        same("scanned_land", format!("{:?}", g.environment.scanned_land), format!("{:?}", self.scanned_land()));
        same("terrain", format!("{:?}", g.environment.terrain), format!("{:?}", self.terrain()));
        let theirs = self.array(DGROUP + SKY_ROW_COLORS, g.gfxvars.screen_bottom + 1);
        same("rows of the sky", g.sky.sky_row_colors.len().to_string(), theirs.len().to_string());
        let sky = g.game.cfg_sky;
        if theirs.is_empty() || matches!(sky, Sky::Plain | Sky::Random) {
            return;
        }
        let rows = g.gfxvars.field_top..=g.gfxvars.field_bottom;
        for y in rows.clone() {
            same(&format!("sky_row_colors[{y}]"), g.sky.sky_row_colors[y].to_string(), theirs[y].to_string());
        }
        if sky == Sky::Stars {
            let theirs = self.array(DGROUP + STAR_FACTORS, g.gfxvars.screen_bottom + 1);
            for y in rows {
                same(&format!("star_factors[{y}]"), g.sky.star_factors[y].to_string(), theirs[y].to_string());
            }
        }
        if matches!(sky, Sky::Stars | Sky::Storm | Sky::Sunset) {
            let theirs = self.sky_bitmap(g);
            for x in g.gfxvars.field_left..=g.gfxvars.field_right {
                same(&format!("sky_bitmap[{x}]"), format!("{:?}", g.sky.sky_bitmap[x]), format!("{:?}", theirs[x]));
            }
        }
    }

    /// `item` of a kind of shield
    fn shield_item(&self, i: usize) -> i16 {
        i16::take(self.data(SHIELD_TYPES + i * 16 + 14))
    }

    fn static_text(&self, g: &Game, offset: usize) -> &'static [u8] {
        let b = self.data(offset);
        g.exe.text_at(FarPtr { offset: u16::take(b), segment: u16::take(&b[2..]) })
    }
}

/// The numbers of an item in `g_weapons`, and the functions of the warheads
fn load_item(s: &Snapshot, g: &mut Game, i: usize) {
    let b = s.data(WEAPONS + i * 0x34);
    let name = s.static_text(g, WEAPONS + i * 0x34);
    let w = &mut g.items.weapons[int(i)];
    w.name = name;
    w.blast_radius.load(&b[0xe..]);
    w.split = (code(&b[0x10..]) == (0x4bac, 0)).then_some(is_shot_falling);
    w.at_split = (code(&b[0x14..]) == (0x35d5, 0x041b)).then_some(mirv_split);
    w.scaled_radius.load(&b[0x18..]);
    w.price.load(&b[0x1a..]);
    w.sold.load(&b[0x1e..]);
    w.available.load(&b[0x20..]);
    w.field_22.load(&b[0x22..]);
    w.price_term.load(&b[0x24..]);
    w.market_price.load(&b[0x2c..]);
}

fn compare_item(s: &Snapshot, g: &Game, i: usize, out: &mut Vec<String>) {
    let b = s.data(WEAPONS + i * 0x34);
    let w = &g.items.weapons[int(i)];
    let differences = [
        ("scaled_radius", w.scaled_radius.differs(&b[0x18..])),
        ("price", w.price.differs(&b[0x1a..])),
        ("sold", w.sold.differs(&b[0x1e..])),
        ("available", w.available.differs(&b[0x20..])),
        ("price_term", w.price_term.differs(&b[0x24..])),
        ("market_price", w.market_price.differs(&b[0x2c..])),
    ];
    if w.name != s.static_text(g, WEAPONS + i * 0x34) {
        out.push(format!("item {i}: another name"));
    }
    for (field, d) in differences {
        out.extend(d.map(|d| format!("item {i}: {field} = {d}")));
    }
}

impl Snapshot {
    fn projectiles(&self) -> Table<Projectile> {
        let mut out = Table::default();
        if let Some(p) = self.pointer(DGROUP + PROJECTILES) {
            out = Table::new(100);
            out.load(self.at(p));
        }
        out
    }

    fn step_hooks(&self) -> Vec<PlayerId> {
        let mut out = Vec::new();
        let mut at = self.pointer(DGROUP + STEP_HOOKS);
        while let Some(hook) = at {
            out.push(PlayerId::take(self.at(hook)));
            at = self.pointer(hook + 0xc);
        }
        out
    }

    fn compare_shots(&self, g: &Game, out: &mut Vec<String>) {
        for (i, (ours, theirs)) in g.projectiles.projectiles.iter().zip(self.projectiles().iter()).enumerate() {
            // the address of a function says nothing here
            let text = |p: &Projectile| {
                let functions = (p.step.is_some(), p.split.is_some());
                let p = if p.in_use { Projectile { step: None, split: None, ..*p } } else { Projectile::default() };
                format!("{functions:?}\n{p:#?}")
            };
            if ours.in_use || theirs.in_use {
                different(&format!("shot {i}"), &text(ours), &text(theirs), out);
            }
        }
        if g.projectiles.step_hooks != self.step_hooks() {
            out.push(format!("step_hooks: {:?} instead of {:?}", g.projectiles.step_hooks, self.step_hooks()));
        }
    }

    /// Everything that the original knows, except for the list at the top of this file.
    pub fn load(&self, g: &mut Game) {
        load_variables(self, g);
        self.load_land(g);
        (0..48).for_each(|i| load_item(self, g, i));
        for i in 0..7 {
            g.computer.ai_types[int(i)].name = self.static_text(g, AI_TYPES + i * 16);
        }
        for (i, shield) in g.shield.shield_types.iter_mut().enumerate() {
            shield.item = self.shield_item(i);
        }
        g.game.players = Table::from((0..10).map(|i| self.player(i)).collect::<Vec<_>>());
        g.game.teams = Table::from((0..10).map(|i| self.team(i)).collect::<Vec<_>>());
        g.game.current_shield = self.current_shield();
        g.play.status_areas = Table::from((0..11).map(|i| self.status_area(i)).collect::<Vec<_>>());
        g.rankings.rankings_close_time = self.rankings_close_time();
        g.shop.max_cash = self.big(DGROUP + MAX_CASH);
        g.shop.max_interest = self.big(DGROUP + MAX_INTEREST);
        g.random.table = <[u16; 250]>::take(self.data(RANDOM_TABLE));
        g.random.index = u16::take(self.data(RANDOM_INDEX)).into();
        g.random.gauss_spare = bool::take(self.data(GAUSS_HAS_SPARE)).then(|| f64::take(self.data(GAUSS_SPARE)));
        g.machine.rand.state = u32::take(self.data(RAND_STATE));
        // what kb_install has chosen
        g.keyboard.old_int9 = self.pointer(DGROUP + RAW_KEY_FN).is_some();
        g.keyboard.kb_hook = match self.pointer(DGROUP + KB_HOOK) {
            Some(_) => Some(system_menu_key_hook),
            None => None,
        };
        g.dialog.raw_key_fn = g.keyboard.old_int9.then_some(kb_poll_scan);
        g.dialog.menu_get_key = match self.pointer(DGROUP + MENU_GET_KEY) {
            Some(MENU_GET_KEY_DOS) => menu_get_key_dos,
            _ => kb_poll_ascii,
        };
        let shape = |a: usize, i: usize| {
            let [x, y, color] = <[i16; 3]>::take(self.data(a + 6 * i));
            ShapePixel { x, y, color }
        };
        g.pointer.arrow = std::array::from_fn(|i| shape(POINTER_ARROW, i));
        g.pointer.shape = std::array::from_fn(|i| shape(POINTER_SHAPE, i));
        g.pointer.saved = Cell::take(self.data(POINTER_SAVED));
        g.machine.clock.wait_until(self.clock());
        g.machine.text_mode = false;
        g.machine.vga.memory_mut().copy_from_slice(self.screen());
        for (i, rgb) in (0..=255).zip(self.0[8 + RAM + 0x40000..].as_chunks::<3>().0) {
            g.machine.vga.set_color(i, *rgb);
        }
        g.palette.buffer = <[[u8; 3]; 256]>::take(self.data(PALETTE_BUFFER));
        g.projectiles.projectiles = self.projectiles();
        g.projectiles.step_hooks = self.step_hooks();
        let small = u16::take(self.data(DRAW_SHOT_FN)) == 0x1a3b;
        g.projectiles.draw_shot_fn = if small { draw_shot_small } else { draw_shot_big };
        let pixels = usize::from(unsigned(g.game.blast_texture_width.wrapping_mul(g.game.blast_texture_height)));
        g.game.blast_texture = self
            .pointer(DGROUP + BLAST_TEXTURE)
            .map_or_else(Table::default, |p| Table::from(self.at(p)[..pixels].to_vec()));
    }

    /// Everything that is different now.
    pub fn compare(&self, g: &Game) -> Vec<String> {
        let mut out = Vec::new();
        compare_variables(self, g, &mut out);
        self.compare_land(g, &mut out);
        self.compare_shots(g, &mut out);
        (0..48).for_each(|i| compare_item(self, g, i, &mut out));
        for (i, shield) in g.shield.shield_types.iter().enumerate() {
            if shield.item != self.shield_item(i) {
                out.push(format!("shield {i}: item {} instead of {}", shield.item, self.shield_item(i)));
            }
        }
        for i in 0..10 {
            let (ours, theirs) = (&g.game.players[int(i)], &self.player(i));
            different(&format!("player {i}"), &format!("{ours:#?}"), &format!("{theirs:#?}"), &mut out);
            let (ours, theirs) = (&g.game.teams[int(i)], &self.team(i));
            different(&format!("team {i}"), &format!("{ours:#?}"), &format!("{theirs:#?}"), &mut out);
        }
        if g.game.current_shield != self.current_shield() {
            out.push(format!("current_shield = {} instead of {}", g.game.current_shield, self.current_shield()));
        }
        for (i, area) in g.play.status_areas.iter().enumerate() {
            different(
                &format!("status area {i}"),
                &format!("{area:#?}"),
                &format!("{:#?}", self.status_area(i)),
                &mut out,
            );
        }
        if g.random.table != <[u16; 250]>::take(self.data(RANDOM_TABLE))
            || g.random.index != usize::from(u16::take(self.data(RANDOM_INDEX)))
        {
            out.push("another number of random numbers used".into());
        }
        if g.machine.rand.state != u32::take(self.data(RAND_STATE)) {
            out.push("another number of rand() used".into());
        }
        let time = g.machine.clock.nanoseconds();
        if time != self.clock() {
            out.push(format!("time {time} instead of {}", self.clock()));
        }
        if !self.pixels().is_empty() {
            let (pixels, width) = (g.machine.vga.pixels(), usize::from(g.machine.vga.mode().width));
            let differ = pixels.iter().zip(self.pixels()).enumerate().filter(|(_, (ours, theirs))| ours != theirs);
            let list: Vec<_> = differ.collect();
            if let Some((i, (ours, theirs))) = list.first() {
                let (x, y) = (i % width, i / width);
                out.push(format!("pixel {x},{y}: {ours} instead of {theirs} (the first of {})", list.len()));
            }
        }
        let planes = if self.pixels().is_empty() { self.screen() } else { &[] };
        for (address, (ours, theirs)) in g.machine.vga.memory().iter().zip(planes).enumerate() {
            if ours != theirs {
                let (plane, at) = (address >> 16, address & 0xffff);
                let (x, y) = (at % 90 * 4 + plane, at / 90);
                out.push(format!("pixel {x},{y}: {ours} instead of {theirs} (the first one)"));
                break;
            }
        }
        for (i, rgb) in (0..=255).zip(self.0[8 + RAM + 0x40000..].as_chunks::<3>().0) {
            if g.machine.vga.color(i) != *rgb {
                out.push(format!("colour {i}: {:?} instead of {rgb:?}", g.machine.vga.color(i)));
            }
        }
        out
    }
}

/// The lines of two records that are not equal.
fn different(what: &str, ours: &str, theirs: &str, out: &mut Vec<String>) {
    if ours != theirs {
        for (a, b) in ours.lines().zip(theirs.lines()).filter(|(a, b)| a != b).take(5) {
            out.push(format!("{what}: {} instead of {}", a.trim(), b.trim()));
        }
    }
}
