//! `environment.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::state::Game;
use crate::table::Table;

/// `DefaultLand` in `land.h`: a random land.
#[derive(Clone, Copy, Debug, Default)]
pub struct DefaultLand {
    pub ceiling: bool,
    pub bottom: i16,
    pub top: i16,
    /// 1 or -1
    pub direction: i16,
    /// `LAND1`
    pub bumpiness: i16,
    /// `LAND2`
    pub steepness: i16,
    /// `FLATLAND`
    pub flat: bool,
}

/// `ScannedMountain` in `land.h`: a land from an MTN file.
#[derive(Clone, Debug, Default)]
pub struct ScannedMountain {
    pub ceiling: bool,
    pub bottom: i16,
    pub top: i16,
    /// 1 or -1
    pub direction: i16,
    pub file_name: Option<Vec<u8>>,
}

/// Which of the two is in use (`g_terrain`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Terrain {
    /// `g.environment.random_land`
    Random,
    /// `g.environment.scanned_land`
    Scanned,
}

pub struct State {
    pub random_land: DefaultLand,
    pub scanned_land: ScannedMountain,
    pub terrain: Terrain,
    pub wind_text_x: i16,
    pub wind_text_y: i16,
    pub dirt_color_count: i16,
    pub dirt_colors: Table<i16>,
}

impl State {
    #[must_use]
    pub fn new(_exe: &'static Exe) -> Self {
        Self {
            random_land: DefaultLand::default(),
            scanned_land: ScannedMountain::default(),
            terrain: Terrain::Random,
            wind_text_x: 0,
            wind_text_y: 0,
            dirt_color_count: 0,
            dirt_colors: Table::new(16),
        }
    }
}

impl State {
    /// `g_terrain->get_name()`: the file of the mountains
    #[must_use]
    pub fn terrain_name(&self) -> Option<&[u8]> {
        match self.terrain {
            Terrain::Random => None,
            Terrain::Scanned => self.scanned_land.file_name.as_deref(),
        }
    }
}

/// The virtual functions of the class `LandGenerator`.
pub trait LandGenerator {
    /// `landscape_draw` (323a:083f): sky and land
    fn paint(&mut self, g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
        todo!()
    }
}

impl LandGenerator for DefaultLand {}
impl LandGenerator for ScannedMountain {}

impl ScannedMountain {
    /// `mountain_choose_random` (3c44:05d6)
    pub fn choose_random(&mut self, g: &mut Game) {
        todo!()
    }
}

/// `draw_frame`
pub fn draw_frame(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `draw_field_border`: three lines around the field, the middle one in the colour of the walls
pub fn draw_field_border(g: &mut Game) {
    todo!()
}

/// `draw_wind_pixel` (323a:0004): the colour tells erase_wind_pixel what was behind the text
pub fn draw_wind_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `erase_wind_pixel` (323a:0052)
pub fn erase_wind_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `draw_wind_text_pixel` (323a:00a3)
pub fn draw_wind_text_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `change_wind` (323a:00f9)
pub fn change_wind(g: &mut Game) {
    todo!()
}

/// `draw_wind` (323a:017d)
pub fn draw_wind(g: &mut Game) {
    todo!()
}

/// `setup_play_field` (323a:02bd)
pub fn setup_play_field(g: &mut Game) {
    todo!()
}

/// `draw_field_frame` (323a:0308)
pub fn draw_field_frame(g: &mut Game) {
    todo!()
}

/// `pick_dirt_color` (323a:049c)
pub fn pick_dirt_color(g: &mut Game) {
    todo!()
}

/// `setup_round_environment` (323a:04de)
pub fn setup_round_environment(g: &mut Game) {
    todo!()
}

/// `set_wall_color` (323a:0765)
pub fn set_wall_color(g: &mut Game) {
    todo!()
}

/// `randomize_land` (323a:07c4)
pub fn randomize_land(g: &mut Game) {
    todo!()
}

// class: CXXConstructorDecl landscape_construct 323a:07f5 [] -> void

// class: CXXMethodDecl landscape_draw 323a:083f [('left', 'int'), ('new_bottom', 'int'), ('right', 'int'), ('new_top', 'int')] -> void

// class: CXXMethodDecl draw_land_column 323a:0980 [('x', 'int'), ('y', 'int')] -> void

// class: CXXMethodDecl random_land_draw 323a:0a68 [('left', 'int'), ('bottom', 'int'), ('right', 'int'), ('top', 'int')] -> void

// class: CXXConstructorDecl random_land_construct 323a:0b6b [] -> void

/// `set_dirt_color_mask` (323a:0bcb)
pub fn set_dirt_color_mask(g: &mut Game, mask: i16) {
    todo!()
}

/// `draw_dirt_pixel` (323a:0c20)
pub fn draw_dirt_pixel(g: &mut Game, x: i16, y: i16) {
    todo!()
}
