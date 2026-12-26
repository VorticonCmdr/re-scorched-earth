//! Start and end of the program, and the course of a game (`game.cpp`, segment 33a1).

use crate::award::{award_round_win, award_survivors};
use crate::choices::{BlastScale, BombIcon, FlySound, PlayMode, PlayOrder, Scoring, Sky, Talking, TeamMode, Walls};
use crate::computer::{computer_turn, set_ai_type_names};
use crate::controlpanel::tank_control_panel;
use crate::dbgprintf::debug_printf;
use crate::dirtcolumns::{mark_dirt_columns, settle_dirt};
use crate::draw3d::draw_raised_box;
use crate::drawtank::{draw_shield, draw_tank, update_barrel};
use crate::environment::{draw_dirt_pixel, setup_play_field, setup_round_environment};
use crate::exe::addresses::game as at;
use crate::exe::addresses::messages;
use crate::exe::addresses::shield::G_SHIELD_KIND_COUNT;
use crate::exe::{At, Exe, Text};
use crate::exitquote::print_exit_quote;
use crate::firewall::{debug_reopen_log, firewall_summary};
use crate::font::{draw_text, set_hotkey_color, text_width};
use crate::initgfx::{exit_graphics, init_graphics, set_draw_color};
use crate::items::{set_item_names, setup_items};
use crate::keyboard::{NO_KEY, kb_install, kb_poll_scan, kb_restore, kb_set_hook};
use crate::mainmenu::run_main_menu;
use crate::market::save_market;
use crate::plasma::make_plasma_texture;
use crate::platform::clock::Work;
use crate::platform::num::{index, int, low_word, unsigned};
use crate::platform::printf::format;
use crate::platform::x87::{X87, x87};
use crate::play::{draw_player_status, human_turn, layout_status_bar, layout_status_simultaneous};
use crate::player::{
    Player, PlayerId, adjust_tank_contrast, next_living_player, player_set_angle, player_set_palette,
    player_start_round,
};
use crate::playersetup::{set_all_player_palettes, setup_players};
use crate::pointer::{detect_pointers, pointer_exit, pointer_init, pointer_set_colors};
use crate::projectiles::{
    alloc_projectiles, draw_shot_big, draw_shot_small, refresh_all_magnets, remove_all_projectiles,
};
use crate::ranges::mountain_count;
use crate::rankings::{show_rankings, sort_players_by_rank};
use crate::screenwipe::screen_wipe;
use crate::settings::load_config;
use crate::shop::run_first_shopping;
use crate::simround::play_round_simultaneous;
use crate::sky::{black_sky_show, draw_sky_pixel, free_sky, hostile_sky_event};
use crate::state::{Game, Place};
use crate::syncround::play_round_synchronous;
use crate::sysmenu::system_menu;
use crate::table::Table;
use crate::teams::Team;
use crate::uidisc::offset_to_screen;
use crate::vgacolor::{set_overscan_color, set_vga_color};
use crate::walkline::tank_fly_apart;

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
    pub blast_texture: Table<u8>,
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
            players: Table::from(vec![Player::unused(); 10]),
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
            player_order: Table::from(vec![PlayerId::NOBODY; 10]),
            blast_texture_width: 0,
            blast_texture_height: 0,
        }
    }
}

/// C: `exit`, with what is registered by `atexit`: `kb_restore`, and `timer_restore`, which has nothing to do here.
pub fn exit_program(g: &mut Game, code: i16) -> ! {
    kb_restore(g);
    g.machine.exit(code)
}

// ctrl_break_handler (33a1:0004) quits when DOS sees Ctrl-Break. There is no DOS here to see it.

/// The command line: a graphics mode, `mayhem`, `nofloat`, or the settings file. The result is the name of the file, and
/// false if there is a graphics mode.
fn read_arguments(g: &mut Game, args: &[Vec<u8>]) -> (Vec<u8>, bool) {
    const SETTINGS: At<Text> = At::new(at::NUM_00.offset, 11);
    let mut config = g.exe.text(&SETTINGS).to_vec();
    let mut mode_from_file = true;
    for word in args {
        let is = |text: &[u8]| word.eq_ignore_ascii_case(text);
        if let Some(mode) = g.videomodes.video_modes.iter().position(|m| is(m.name)) {
            g.gfxvars.graphics_mode = int(mode);
            mode_from_file = false;
        } else if is(g.exe.text(&at::LIT_05)) {
            g.game.mayhem = true;
        } else if is(g.exe.text(&at::LIT_06)) {
            g.projectiles.nofloat = true;
        } else {
            config.clone_from(word);
        }
    }
    (config, mode_from_file)
}

/// The colours of panels, frames and texts
fn set_colors(g: &mut Game) {
    let c = &mut g.gfxvars;
    c.color_grey45 = 0x97;
    c.color_black = 0x98;
    c.color_disabled = 0x99;
    c.color_white = 0x9b;
    c.color_shadow_edge = 0x9c;
    c.color_dark_edge = 0x9e;
    c.color_light_edge = 0x9f;
    c.color_cursor = 0xa2;
    c.color_text = c.color_black;
    c.color_panel = c.color_grey45;
    set_vga_color(g, 0x98, 0, 0, 0);
    set_overscan_color(g, 0x98);
    for (color, red, green, blue) in [
        (0x50, 20, 63, 20),
        (0x9e, 5, 5, 5),
        (0x9c, 15, 15, 15),
        (0x99, 30, 30, 30),
        (0x97, 45, 45, 45),
        (0x9f, 55, 55, 55),
        (0x9b, 63, 63, 63),
        (0x78, 9, 9, 31),
        (0x9a, 40, 40, 63),
        (0x57, 40, 40, 63),
        (0x96, 50, 50, 50),
        (0x9d, 50, 50, 50),
        (0xa1, 10, 63, 63),
    ] {
        set_vga_color(g, color, red, green, blue);
    }
    set_hotkey_color(g, 0xa1);
    player_set_palette(g);
    for x in 0x130..0x134 {
        g.put_pixel(x, 0x1c2, 0x98);
    }
}

/// `game_main` (33a1:001d): the whole program. `args` are the words behind the name of the program.
///
/// Of the ten static constructors, which DOS runs before (table at c9ec), eight only fill tables of names; that is
/// done by `State::new`.
pub fn game_main(g: &mut Game, args: &[Vec<u8>]) -> ! {
    set_ai_type_names(g);
    set_item_names(g);
    let exe = g.exe;
    let debug = g.machine.getenv("ASGARD").unwrap_or_default().as_bytes().to_vec();
    if debug != exe.text(&at::LIT_01) {
        g.dbgprintf.debug_output = if debug == exe.text(&at::LIT_02) { 2 } else { 0 };
    }
    debug_reopen_log(g);
    let name = exe.pointed(&messages::G_MSG_PROGRAM);
    g.machine.print(&format(exe.text(&at::LIT_03), &[name.into(), exe.text(&at::LIT_04).into()]));
    let (config, mode_from_file) = read_arguments(g, args);
    debug_printf(g, exe.text(&at::LIT_07));
    detect_pointers(g);
    load_config(g, &config, mode_from_file);
    if exe.get(&at::G_REGISTERED) != 0 {
        g.machine.print(exe.pointed(&messages::G_MSG_REGISTERED));
        g.machine.print(b"\n");
    }
    let time = low_word(g.machine.time().into());
    let seed = g.machine.seed.unwrap_or(unsigned(time));
    g.random.random_init(&mut g.machine.rand, seed);
    alloc_projectiles(g);
    g.game.mountains_available = mountain_count(g);
    init_graphics(g);
    kb_set_hook(g, Some(system_menu_key_hook));
    if g.gfxvars.color_count < 256 {
        g.game.cfg_sky = Sky::Plain;
    }
    set_colors(g);
    if g.gfxvars.use_mouse {
        g.spend(Work::PollPointer); // the kind of mouse: never PS/2 here, which would switch to the BIOS keyboard
    }
    let c = &g.gfxvars;
    let colors =
        [c.color_white, c.color_disabled, c.color_light_edge, c.color_dark_edge, c.color_shadow_edge, c.color_grey45];
    let [c0, c1, c2, c3, c4, c5] = colors;
    pointer_set_colors(g, c0, c1, c2, c3, c4, c5);
    kb_install(g);
    pointer_init(g);
    g.game.leave_game = 0;
    loop {
        play_game(g);
        if g.game.leave_game == 0 {
            quit_program(g);
        }
    }
}

/// One game, from the main menu or, if `g_leave_game` is 2, from a saved file
fn play_game(g: &mut Game) {
    g.game.can_reassign = false;
    g.game.game_running = false;
    let (right, bottom) = (g.gfxvars.screen_right, g.gfxvars.screen_bottom);
    if g.game.leave_game != 0 {
        screen_wipe(g, 0, 0, right, bottom);
    }
    let c = &mut g.gfxvars;
    (c.field_left, c.field_top, c.field_right, c.field_bottom) = (0, 0, right, bottom);
    if g.game.leave_game != 2 {
        g.game.leave_game = 0;
        if !g.visit(Place::MainMenu) {
            run_main_menu(g);
        }
        g.game.game_running = true;
        let text = g.exe.pointed(&messages::G_MSG_INITIALIZING);
        let width = text_width(g, text);
        let x = if width + 130 > right { right - width - 15 } else { 120 };
        draw_raised_box(g, x, 110, width + 10, 22, g.gfxvars.color_panel);
        set_draw_color(g, g.gfxvars.color_text);
        draw_text(g, x + 5, 115, text);
        prepare_weapon_settings(g);
        if g.game.leave_game != 2 {
            setup_players(g);
            g.game.round = 0;
        }
        if g.game.leave_game != 0 {
            return;
        }
    }
    g.game.can_reassign = true;
    g.game.game_running = true;
    g.game.leave_game = 0;
    setup_play_field(g);
    if g.game.cfg_initial_cash > 3000 {
        set_all_player_palettes(g);
        let c = &g.gfxvars;
        screen_wipe(g, c.field_left, c.field_top, c.field_right, c.field_bottom);
        run_first_shopping(g);
    }
    if g.game.leave_game == 0 {
        play_all_rounds(g);
    }
    g.game.unused_50f4 = false;
}

/// `quit_program` (33a1:054a)
pub fn quit_program(g: &mut Game) -> ! {
    pointer_exit(g);
    kb_restore(g);
    exit_graphics(g);
    save_market(g);
    g.game.blast_texture = Table::default();
    free_sky(g);
    print_exit_quote(g);
    g.machine.print(g.exe.text(&at::LIT_08));
    g.spend(Work::PollKey);
    while g.machine.bios.kbhit() {
        g.machine.bios.getch();
        g.spend(Work::PollKey);
    }
    while g.machine.bios.getch().is_none() {
        g.spend(Work::PollKey);
    }
    g.machine.print(g.exe.text(&at::LIT_09));
    g.machine.print(g.exe.text(&at::LIT_10));
    firewall_summary(g);
    exit_program(g, 0)
}

/// `play_all_rounds` (33a1:05ee)
pub fn play_all_rounds(g: &mut Game) {
    while g.game.round < g.game.cfg_maxrounds {
        match g.game.cfg_play_mode {
            PlayMode::Sequential | PlayMode::Synchronous => layout_status_bar(g),
            PlayMode::Simultaneous => layout_status_simultaneous(g),
            PlayMode::None => {}
        }
        setup_round_environment(g);
        place_tanks(g);
        g.game.in_round = true;
        black_sky_show(g, false);
        auto_defense_setup(g);
        match g.game.cfg_play_mode {
            PlayMode::Sequential => sequential_round_loop(g),
            PlayMode::Simultaneous => play_round_simultaneous(g),
            PlayMode::Synchronous => play_round_synchronous(g, g.game.first_turn_slot),
            PlayMode::None => {} // nobody plays, and the round is over
        }
        award_round_win(g);
        if g.game.leave_game != 0 {
            break;
        }
        g.game.traces_on_screen = false;
        g.game.in_round = false;
        g.game.round += 1;
        g.visit(Place::RoundOver);
        show_rankings(g);
        if g.game.leave_game != 0 {
            break;
        }
    }
    g.game.in_round = false;
}

/// `human_is_alive` (33a1:06aa)
#[must_use]
pub fn human_is_alive(g: &Game) -> bool {
    (0..g.game.cfg_maxplayers).map(PlayerId::new).any(|p| g[p].alive && g[p].computer_type == 0)
}

/// With `FAST_COMPUTERS`, computers do not wait once no human is alive.
pub fn choose_fast_mode(g: &mut Game) {
    g.game.fast_mode = g.game.cfg_fast_computers && !human_is_alive(g);
}

/// The next place in the order of the players
#[must_use]
pub fn next_slot(g: &Game, i: i16) -> i16 {
    if i + 1 == g.game.cfg_maxplayers { 0 } else { i + 1 }
}

/// `sequential_round_loop` (33a1:06eb)
pub fn sequential_round_loop(g: &mut Game) {
    g.game.mass_kill = false;
    let mut i = g.game.first_turn_slot;
    while !round_is_over(g) {
        refresh_all_magnets(g);
        kb_poll_scan(g);
        choose_fast_mode(g);
        if g.game.mass_kill {
            mass_kill_everyone(g);
            return;
        }
        if g.game.leave_game != 0 {
            return;
        }
        while !g[g.game.player_order[i]].alive {
            i = next_slot(g, i);
        }
        let p = g.game.player_order[i];
        g.game.dirt_settling = false;
        g.game.turn_active = true;
        draw_player_status(g, p);
        if g[p].computer_type > 0 {
            computer_turn(g);
        } else {
            human_turn(g);
        }
        g.game.current_player = PlayerId::NOBODY;
        g.game.turn_active = false;
        if !g.game.mass_kill && g.game.leave_game == 0 {
            hostile_sky_event(g, 1);
        }
        i = next_slot(g, i);
    }
    g.game.current_player = PlayerId::NOBODY;
}

/// `drop_tank_on_land` (33a1:07f2): down until there is dirt below the whole tank. Dirt that is in the way goes.
fn drop_tank_on_land(g: &mut Game, p: PlayerId) {
    let half = g[p].half_width;
    let left = g[p].x - half;
    let mut y = g.gfxvars.field_top;
    loop {
        y += 1;
        let ground: Vec<bool> = (0..=half * 2).map(|i| Game::is_dirt(g.get_pixel(left + i, y + 1))).collect();
        if ground.iter().all(|dirt| *dirt) {
            break;
        }
        for (x, _) in (left..).zip(ground).filter(|(_, dirt)| *dirt) {
            draw_sky_pixel(g, x, y + 1);
        }
    }
    g[p].y = y;
}

/// `place_tank_in_cavern` (33a1:08e7): on the ground, with free sky above and dirt below
fn place_tank_in_cavern(g: &mut Game, p: PlayerId) {
    let (x, half, bottom) = (g[p].x, g[p].half_width, g.gfxvars.field_bottom);
    let middle = (g.gfxvars.field_top + bottom) / 2;
    let free = (middle..=bottom).rev().find(|y| !Game::is_dirt(g.get_pixel(x, *y))).unwrap_or(middle - 1);
    g[p].y = free;
    for y in (middle..=free).rev() {
        let mut found = false;
        for x in x - half..=x + half {
            if Game::is_dirt(g.get_pixel(x, y)) {
                found = true;
                draw_sky_pixel(g, x, y);
            }
        }
        if !found {
            break;
        }
    }
    for y in free + 1..=bottom {
        let mut found = false;
        for x in x - half..=x + half {
            if !Game::is_dirt(g.get_pixel(x, y)) {
                draw_dirt_pixel(g, x, y);
                found = true;
            }
        }
        if !found {
            break;
        }
    }
}

/// Everybody in a random order
fn shuffle_players(g: &mut Game) {
    let count = g.game.cfg_maxplayers;
    for i in 0..count {
        g.game.player_order[i] = PlayerId::new(i);
    }
    for _ in g.random.random_below(2)..50 {
        let a = g.random.random_below(count);
        let b = loop {
            let b = g.random.random_below(count);
            if b != a {
                break b;
            }
        };
        g.game.player_order.swap(index(a), index(b));
    }
}

/// `g_player_order` and `g_first_turn_slot`
fn choose_order(g: &mut Game) {
    let count = g.game.cfg_maxplayers;
    match g.game.cfg_play_order {
        PlayOrder::Random => {
            shuffle_players(g);
            g.game.first_turn_slot = g.random.random_below(count);
        }
        PlayOrder::RoundRobin => {
            shuffle_players(g);
            let last = g.game.last_first_player;
            g.game.first_turn_slot = if last == -1 {
                g.random.random_below(count)
            } else {
                let first = PlayerId::new(if last + 1 >= count { 0 } else { last + 1 });
                (0..count).find(|i| g.game.player_order[*i] == first).unwrap_or(first.index())
            };
            g.game.last_first_player = g[g.game.player_order[g.game.first_turn_slot]].index;
        }
        PlayOrder::Sequential => {} // no case in the original: the order stays
        order @ (PlayOrder::LosersFirst | PlayOrder::WinnersFirst) => {
            let first = g.random.random_below(count);
            g.game.first_turn_slot = first;
            let mut rank = sort_players_by_rank(g, true);
            rank.truncate(index(count));
            if order == PlayOrder::LosersFirst {
                rank.reverse();
            }
            for (i, player) in (first..).zip(rank) {
                g.game.player_order[i % count] = PlayerId::new(player);
            }
        }
    }
}

/// `place_tanks` (33a1:0a43)
pub fn place_tanks(g: &mut Game) {
    choose_order(g);
    set_all_player_palettes(g);
    let count = g.game.cfg_maxplayers;
    g.game.living_players = count;
    let width = (g.gfxvars.field_right - g.gfxvars.field_left + 1) / count;
    let mut x = width / 2 + g.gfxvars.field_left;
    for i in 0..count {
        let p = g.game.player_order[i];
        player_start_round(g, p);
        g[p].x = x;
        x += width;
        if g.game.is_cavern {
            place_tank_in_cavern(g, p);
        } else {
            drop_tank_on_land(g, p);
        }
        let up = g[p].y - g.gfxvars.field_top;
        let aside = g.gfxvars.screen_right / 2 - g[p].x;
        let angle = (X87::atan2(up.into(), aside.into()) * x87(57.29577951)).trunc_to_i16();
        let (facing, angle) = if angle > 90 { (-1, 180 - angle) } else { (1, angle) };
        player_set_angle(g, p, facing, angle);
        update_barrel(g, p);
        draw_tank(g, p, true, false);
        g.game.current_player = p;
        adjust_tank_contrast(g);
        g.game.current_player = PlayerId::NOBODY;
    }
}

/// `mass_kill_everyone` (33a1:0e84)
pub fn mass_kill_everyone(g: &mut Game) {
    remove_all_projectiles(g);
    award_survivors(g);
    g.game.current_player = PlayerId::NOBODY;
    let mut cursor = 0;
    while let Some(p) = next_living_player(g, &mut cursor) {
        if g[p].shield_energy > 0 {
            draw_shield(g, p, true);
        }
        tank_fly_apart(g, p);
        let x = g[p].x;
        mark_dirt_columns(g, x - 10, x + 10);
        g[p].alive = false;
    }
    settle_dirt(g);
    g.game.living_players = 0;
}

/// `auto_defense_setup` (33a1:0f25): humans with Auto Defense and a shield get the panel before the round.
pub fn auto_defense_setup(g: &mut Game) {
    let kinds: i16 = g.exe.get(&G_SHIELD_KIND_COUNT);
    g.game.auto_defense_panel = true;
    for p in (0..g.game.cfg_maxplayers).map(PlayerId::new) {
        let has = |item: i16| g[p].inventory[item] != 0;
        if has(g.game.item_auto_defense)
            && g[p].computer_type == 0
            && (1..=kinds).any(|i| has(g.shield.shield_types[i].item))
        {
            g.game.current_player = p;
            g.game.current_shield = g[p].shield;
            tank_control_panel(g);
        }
    }
    g.game.auto_defense_panel = false;
}

// startup_stub (33a1:0fe5) is empty.

/// `round_is_over` (33a1:0ff5)
#[must_use]
pub fn round_is_over(g: &Game) -> bool {
    match g.game.cfg_team_mode {
        TeamMode::None | TeamMode::Vicious => g.game.living_players <= 1,
        TeamMode::Standard | TeamMode::Corporate => {
            let living = (0..g.game.cfg_maxplayers).map(PlayerId::new).filter(|p| g[*p].alive);
            let mut teams = living.map(|p| g[p].team);
            let first = teams.next();
            teams.all(|t| Some(t) == first)
        }
    }
}

/// `prepare_weapon_settings` (33a1:1061)
pub fn prepare_weapon_settings(g: &mut Game) {
    g.projectiles.draw_shot_fn = if g.game.cfg_bomb_icon == BombIcon::Small { draw_shot_small } else { draw_shot_big };
    setup_items(g);
    let small = g.gfxvars.screen_right == 319;
    let scale = match (small, g.game.cfg_explosion_scale) {
        (true, BlastScale::Small) => 0.5,
        (true, BlastScale::Medium) => 0.75,
        (false, BlastScale::Medium) => 2.0,
        (false, BlastScale::Large) => 3.0,
        (true, BlastScale::Large) | (false, BlastScale::Small) => 1.0,
    };
    g.game.explosion_scale = scale;
    for i in 0..g.game.weapon_count {
        let w = &mut g.items.weapons[i];
        // the weapons that roller_hit, missile_hit and riot_bomb_hit fire
        let scaled = matches!(i, 0..=3 | 12..=14 | 17..=18);
        w.scaled_radius = if scaled { (x87(w.blast_radius) * x87(scale)).trunc_to_i16() } else { w.blast_radius };
    }
    let radius = g.items.weapons[3].scaled_radius;
    if radius != g.game.plasma_radius && !g.game.cfg_lowmem && g.gfxvars.color_count >= 256 {
        let (x1, y1) = offset_to_screen(g, 100, 100, -radius, -radius);
        let (x2, y2) = offset_to_screen(g, 100, 100, radius, radius);
        let (width, height) = (x2 - x1 + 1, y2 - y1 + 1);
        (g.game.blast_texture_width, g.game.blast_texture_height) = (width, height);
        g.game.blast_texture = make_plasma_texture(g, width, height, 40);
        g.game.plasma_radius = radius;
    } else if g.game.cfg_lowmem && !g.game.blast_texture.is_empty() {
        g.game.blast_texture = Table::default();
        g.game.plasma_radius = -1;
    }
}

/// `system_menu_key_hook` (33a1:1241): F1, Alt-S, Ctrl-C and Ctrl-Q open the System Menu
pub fn system_menu_key_hook(g: &mut Game, key: i16, shift: i16) -> i16 {
    if g.game.in_key_hook {
        return key;
    }
    g.game.in_key_hook = true;
    let opens = match key {
        0x3b => true,
        0x1f => shift & 8 != 0 && !g.controlpanel.control_panel_active,
        0x2e | 0x10 => shift & 4 != 0,
        _ => false,
    };
    if opens {
        system_menu(g);
    }
    g.game.in_key_hook = false;
    if opens { NO_KEY } else { key }
}
