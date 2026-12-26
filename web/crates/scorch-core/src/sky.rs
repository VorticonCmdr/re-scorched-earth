//! `sky.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::sky as at;
use crate::state::Game;
use crate::table::Table;

pub struct State {
    pub setting_up_file_land: bool,
    pub sky_was_random: bool,
    pub star_factors: Table<i16>,
    pub sky_row_colors: Table<i16>,
    pub sky_bitmap: Table<Vec<u8>>,
    pub sky_bitmap_state: i16,
    pub stars_made: bool,
    pub sky_height: i16,
    pub sky_column_bytes: i16,
    pub sky_lowest_row: i16,
    pub cloud_step: i16,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            setting_up_file_land: exe.get(&at::G_SETTING_UP_FILE_LAND) != 0,
            sky_was_random: exe.get(&at::G_SKY_WAS_RANDOM) != 0,
            star_factors: Table::default(),
            sky_row_colors: Table::default(),
            sky_bitmap: Table::default(),
            sky_bitmap_state: exe.get(&at::G_SKY_BITMAP_STATE),
            stars_made: exe.get(&at::G_STARS_MADE) != 0,
            sky_height: 0,
            sky_column_bytes: 0,
            sky_lowest_row: 0,
            cloud_step: 0,
        }
    }
}

/// `set_bit`: 0x6310
pub fn set_bit(g: &mut Game, bitmap: &[u8], x: i16, y: i16) {
    todo!()
}

/// `bit`
pub fn bit(g: &mut Game, n: i16) -> i16 {
    todo!()
}

/// `get_bit`
pub fn get_bit(g: &mut Game, bitmap: &[u8], x: i16, y: i16) -> i16 {
    todo!()
}

/// `sky_mark_star` (42c2:0008)
pub fn sky_mark_star(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `sky_mark_pixel` (42c2:006d)
pub fn sky_mark_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `sky_restore_random` (42c2:00da)
pub fn sky_restore_random(g: &mut Game) {
    todo!()
}

/// `setup_sky` (42c2:00ff)
pub fn setup_sky(g: &mut Game) {
    todo!()
}

/// `set_shadow_color` (42c2:0a26)
pub fn set_shadow_color(g: &mut Game, i: i16, red: i16, green: i16, blue: i16, now: i16) {
    todo!()
}

/// `black_sky_show` (42c2:0a79)
pub fn black_sky_show(g: &mut Game, show: bool) {
    todo!()
}

// class: CXXMethodDecl plain_sky_setup 42c2:0b62 [] -> int

// class: CXXMethodDecl plain_sky_draw_pixel 42c2:0b86 [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl shaded_sky_setup 42c2:0ba5 [] -> int

// class: CXXMethodDecl shaded_sky_draw_pixel 42c2:0c13 [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl star_sky_setup 42c2:0c43 [] -> int

// class: CXXMethodDecl star_sky_draw_pixel 42c2:0d7a [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl storm_sky_setup 42c2:0e36 [] -> int

// class: CXXMethodDecl storm_sky_draw_pixel 42c2:0f81 [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl sunset_sky_setup 42c2:101c [] -> int

// class: CXXMethodDecl sunset_sky_draw_pixel 42c2:1259 [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl cavern_sky_setup 42c2:12d6 [] -> int

// class: CXXMethodDecl cavern_sky_draw_pixel 42c2:13b3 [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl black_sky_setup 42c2:13e3 [] -> int

// class: CXXMethodDecl black_sky_draw_pixel 42c2:14e9 [('x', 'int'), ('y', 'int')] -> void

/// `draw_sky_pixel` (42c2:1519)
pub fn draw_sky_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

// class: CXXMethodDecl star_sky_event 42c2:16f3 [('e', 'int')] -> int

// class: CXXMethodDecl storm_sky_event 42c2:1733 [('e', 'int')] -> int

/// `hostile_sky_event` (42c2:1789)
pub fn hostile_sky_event(g: &mut Game, e: i16) {
    todo!()
}

/// `free_sky` (42c2:17eb)
pub fn free_sky(g: &mut Game) {
    todo!()
}
