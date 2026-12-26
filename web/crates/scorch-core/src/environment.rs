//! Wind, playing field and random land (`environment.cpp`, segment 323a, and the classes of `land.h`).

use crate::choices::{Sky, Walls};
use crate::draw3d::draw_raised_box;
use crate::exe::Exe;
use crate::exe::addresses::environment as at;
use crate::exe::addresses::game::{G_SECOND_TEXT_ROW, G_STATUS_Y};
use crate::exe::addresses::messages::{G_MSG_NO_WIND, G_MSG_WIND};
use crate::font::{text_width, walk_text_pixels};
use crate::initgfx::set_draw_color;
use crate::platform::clock::Work;
use crate::platform::num::unsigned;
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::ranges::ScannedMountain;
use crate::sky::{draw_sky_pixel, setup_sky};
use crate::state::Game;
use crate::table::Table;
use crate::vgacolor::set_vga_color;

/// What all kinds of land have (`LandGenerator` in `land.h`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Land {
    /// The land hangs from the top.
    pub ceiling: bool,
    pub bottom: i16,
    pub top: i16,
    /// 1 or -1
    pub direction: i16,
}

/// `landscape_construct` (323a:07f5)
impl Default for Land {
    fn default() -> Self {
        Self { ceiling: false, bottom: 0, top: 0, direction: -1 }
    }
}

impl Land {
    /// `draw_land_column` (323a:0980): land from `y` to the ground, or to the ceiling, and sky in the rest.
    pub fn draw_column(&self, g: &mut Game, x: i16, y: i16) {
        let y = if self.bottom < y { self.bottom } else { y.max(self.top + 20) };
        let (sky, land) =
            if self.ceiling { (y..=self.bottom, self.top..=y - 1) } else { (self.top..=y - 1, y..=self.bottom) };
        if g.game.cfg_sky == Sky::Plain {
            g.vline(x, *sky.start(), *sky.end(), 0x78);
        } else {
            for y in sky {
                draw_sky_pixel(g, x, y);
            }
        }
        g.vline(x, *land.start(), *land.end(), 0x50);
    }
}

/// The virtual functions of the class `LandGenerator`. A land draws itself into a part of the screen; `land` is its frame there.
pub trait LandGenerator {
    /// `is_file`: the land comes from a file.
    const IS_FILE: bool;

    fn land(&mut self) -> &mut Land;

    fn draw(&mut self, g: &mut Game, left: i16, bottom: i16, right: i16, top: i16);

    /// `landscape_draw` (323a:083f): sky and land. In a cavern the land comes twice, from below and from above.
    fn paint(&mut self, g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
        let land = self.land();
        land.direction = if land.direction == 1 { -1 } else { 1 };
        (land.bottom, land.top) = (bottom, top);
        if Self::IS_FILE {
            g.sky.setting_up_file_land = true;
        }
        setup_sky(g);
        g.sky.setting_up_file_land = false;
        if g.game.cfg_sky != Sky::Black {
            set_vga_color(g, 0x50, g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue);
        }
        set_draw_color(g, 0x50);
        if g.game.is_cavern {
            let middle = (bottom + top) / 2;
            self.land().top = middle;
            self.draw(g, left, bottom, right, middle);
            let land = self.land();
            (land.ceiling, land.bottom, land.top) = (true, middle, top);
            self.draw(g, left, middle, right, top);
            let land = self.land();
            (land.ceiling, land.bottom) = (false, bottom);
        } else {
            self.draw(g, left, bottom, right, top);
        }
    }
}

/// `DefaultLand` in `land.h`: a random land.
///
/// `LAND1`, `LAND2` and `FLATLAND` never get here, so the menu for them has no effect. That is a fault of the original.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct DefaultLand {
    pub land: Land,
    /// `LAND1`
    pub bumpiness: i16,
    /// `LAND2`
    pub steepness: i16,
    /// `FLATLAND`
    pub flat: bool,
}

/// `random_land_construct` (323a:0b6b)
impl Default for DefaultLand {
    fn default() -> Self {
        Self { land: Land::default(), bumpiness: 20, steepness: 20, flat: false }
    }
}

impl LandGenerator for DefaultLand {
    const IS_FILE: bool = false;

    fn land(&mut self) -> &mut Land {
        &mut self.land
    }

    /// `random_land_draw` (323a:0a68)
    fn draw(&mut self, g: &mut Game, left: i16, bottom: i16, right: i16, top: i16) {
        let direction = self.land.direction;
        let mut slope = 0;
        let mut y = g.random.random_below(bottom - top - 60) + top + 40;
        let mut x = if direction == 1 { left } else { right };
        while (left..=right).contains(&x) {
            self.land.draw_column(g, x, y);
            if g.random.random_below(100) < self.bumpiness {
                let mut change = g.random.random_below(3) - 1;
                if g.random.random_below(100) < self.steepness {
                    change *= 2;
                }
                slope += change;
                if self.flat && !(-3..=3).contains(&slope) {
                    slope = 0;
                }
            }
            y += slope;
            if top + 40 > y {
                y = top + 40;
                if slope < 0 {
                    slope = 1;
                }
            }
            if bottom - 1 < y {
                y = bottom - 1;
                if slope > 0 {
                    slope = 0;
                }
            }
            x += direction;
        }
    }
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

    /// `g_terrain->get_name()`: the file of the mountains
    #[must_use]
    pub fn terrain_name(&self) -> Option<&[u8]> {
        match self.terrain {
            Terrain::Random => None,
            Terrain::Scanned => self.scanned_land.file_name.as_deref(),
        }
    }
}

/// `draw_frame` (inline in the original): a rectangle in the drawing colour
pub fn draw_frame(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let color = g.gfxvars.draw_color;
    g.hline(x1, x2, y1, color);
    g.vline(x1, y1, y2, color);
    g.hline(x1, x2, y2, color);
    g.vline(x2, y1, y2, color);
}

/// `draw_field_border`: three lines around the field, the middle one in the colour of the walls
fn draw_field_border(g: &mut Game) {
    for (color, distance) in [(0x96, 3), (0x9d, 1), (g.gfxvars.color_black, 2)] {
        set_draw_color(g, color);
        let c = &g.gfxvars;
        let (left, top, right, bottom) = (c.field_left, c.field_top, c.field_right, c.field_bottom);
        draw_frame(g, left - distance, top - distance, right + distance, bottom + distance);
    }
}

/// `draw_wind_pixel` (323a:0004): the colour tells `erase_wind_pixel` what was behind the text
fn draw_wind_pixel(g: &mut Game, x: i16, y: i16) {
    let color = if Game::is_dirt(g.get_pixel(x, y)) { 0x57 } else { 0x9a };
    g.put_pixel(x, y, color);
}

/// `erase_wind_pixel` (323a:0052)
fn erase_wind_pixel(g: &mut Game, x: i16, y: i16) {
    if Game::is_dirt(g.get_pixel(x, y)) {
        draw_dirt_pixel(g, x, y);
    } else {
        draw_sky_pixel(g, x, y);
    }
}

/// `change_wind` (323a:00f9): up to 5 more or less; the old text goes away.
fn change_wind(g: &mut Game) {
    let change = g.random.random_below(11) - 5;
    if change == 0 {
        return;
    }
    let limit = g.game.cfg_max_wind;
    let wind = g.game.wind + change;
    g.game.wind = if -limit > wind { -limit } else { wind.min(limit) };
    let top = g.gfxvars.field_top;
    for x in g.gfxvars.screen_right - 80..g.gfxvars.field_right {
        for y in top + 5..top + 16 {
            erase_wind_pixel(g, x, y);
        }
    }
}

/// `draw_wind` (323a:017d): a text with an arrow at the upper right
pub fn draw_wind(g: &mut Game) {
    set_vga_color(g, 0x57, 40, 40, 63);
    if g.game.cfg_changing_wind {
        change_wind(g);
    }
    let wind = g.game.wind;
    let step = wind.signum();
    let text = if step == 0 {
        format(g.exe.text(&at::LIT_02), &[g.exe.pointed(&G_MSG_NO_WIND).into()])
    } else {
        format(g.exe.text(&at::LIT_00), &[g.exe.pointed(&G_MSG_WIND).into(), wind.abs().into()])
    };
    g.game.text_buffer.clone_from(&text);
    set_draw_color(g, 0x9a);
    let mut x = g.gfxvars.screen_right - text_width(g, &text) - 20;
    let top = g.gfxvars.field_top;
    (g.environment.wind_text_x, g.environment.wind_text_y) = (x, top + 5);
    // C: draw_wind_text_pixel (323a:00a3)
    walk_text_pixels(g, &text, |g, dx, dy| draw_wind_pixel(g, x + dx, top + 5 + dy));
    if step == 0 {
        return;
    }
    if step == -1 {
        x -= 5;
    } else {
        x = g.gfxvars.screen_right - 15;
    }
    for height in (0..=4).rev() {
        for j in 0..=height {
            draw_wind_pixel(g, x, top + j + 10);
            draw_wind_pixel(g, x, top + 10 - j);
        }
        x += step;
    }
}

/// `setup_play_field` (323a:02bd): the field leaves room for the status lines.
pub fn setup_play_field(g: &mut Game) {
    let mut rows = 1;
    if g.exe.get(&G_SECOND_TEXT_ROW) != 0 {
        rows += 1;
    }
    if g.game.cfg_status_bar {
        rows += 1;
    }
    let status_y = g.exe.get(&G_STATUS_Y);
    let c = &mut g.gfxvars;
    c.field_left += 3;
    c.field_right -= 3;
    c.field_bottom -= 3;
    c.field_top = rows * 14 + status_y * 2;
    draw_field_frame(g);
}

/// `draw_field_frame` (323a:0308)
pub fn draw_field_frame(g: &mut Game) {
    let c = &g.gfxvars;
    draw_raised_box(g, 0, 0, c.screen_right, c.field_top - 4, c.color_panel);
    draw_field_border(g);
}

/// `pick_dirt_color` (323a:049c)
pub fn pick_dirt_color(g: &mut Game) {
    let color = 3 * g.random.random_below(6);
    let colors = Table::from(g.exe.all(&at::G_RANDOM_DIRT));
    (g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue) = (colors[color], colors[color + 1], colors[color + 2]);
}

/// `setup_round_environment` (323a:04de): walls, wind and land of a new round
pub fn setup_round_environment(g: &mut Game) {
    pick_dirt_color(g);
    if g.game.cfg_random_land {
        randomize_land(g);
    }
    g.game.wall_type = match g.game.cfg_elastic {
        Walls::Random | Walls::Erratic => Walls::from_int(g.random.random_below(6)),
        walls @ (Walls::None | Walls::Wrap | Walls::Padded | Walls::Rubber | Walls::Spring | Walls::Concrete) => walls,
    };
    set_wall_color(g);
    g.game.walls_wrap = g.game.wall_type == Walls::Wrap;
    draw_field_border(g);
    let max_wind = g.game.cfg_max_wind;
    g.game.wind = g.random.random_below(max_wind / 2) - max_wind / 4;
    if g.random.random_below(100) < 20 {
        g.game.wind *= 2;
        if g.random.random_below(100) < 40 {
            g.game.wind *= 2;
        }
    }
    let c = &g.gfxvars;
    let (left, bottom, right, top) = (c.field_left, c.field_bottom, c.field_right, c.field_top);
    if g.game.cfg_sky == Sky::Cavern
        || g.random.random_unit() * x87(100.0) > x87(g.game.cfg_mtn_percent)
        || g.game.mountains_available == 0
    {
        set_dirt_color_mask(g, 0);
        g.environment.terrain = Terrain::Random;
        let mut land = g.environment.random_land;
        land.paint(g, left, bottom, right, top);
        g.environment.random_land = land;
    } else {
        g.environment.terrain = Terrain::Scanned;
        let mut land = std::mem::take(&mut g.environment.scanned_land);
        land.choose_random(g);
        land.paint(g, left, bottom, right, top);
        g.environment.scanned_land = land;
    }
    draw_wind(g);
}

/// `set_wall_color` (323a:0765)
pub fn set_wall_color(g: &mut Game) {
    let (red, green, blue) = match g.game.wall_type {
        Walls::None => (0x32, 0x32, 0x32),
        Walls::Wrap => (0x3f, 0x3f, 0x17),
        Walls::Padded => (0x17, 0x3f, 0x17),
        Walls::Rubber => (0x3f, 0x17, 0x3f),
        Walls::Spring => (0x17, 0x3f, 0x3f),
        Walls::Concrete => (0x3f, 0x3f, 0x3f),
        Walls::Random | Walls::Erratic => return,
    };
    set_vga_color(g, 0x9d, red, green, blue);
}

/// `randomize_land` (323a:07c4)
fn randomize_land(g: &mut Game) {
    g.game.cfg_flatland = g.random.random_below(2) != 0;
    g.game.cfg_land1 = g.random.random_below(100);
    g.game.cfg_land2 = g.random.random_below(100);
}

/// `set_dirt_color_mask` (323a:0bcb): which of the 16 colours of a mountain are dirt; 0 for the only colour of a random land
pub fn set_dirt_color_mask(g: &mut Game, mask: i16) {
    let e = &mut g.environment;
    e.dirt_color_count = 0;
    if mask == 0 {
        e.dirt_color_count = 1;
        e.dirt_colors[0] = 0x50;
    }
    for i in 0..16 {
        if unsigned(mask) >> i & 1 != 0 {
            e.dirt_colors[e.dirt_color_count] = i + 0x58;
            e.dirt_color_count += 1;
        }
    }
}

/// `draw_dirt_pixel` (323a:0c20)
pub fn draw_dirt_pixel(g: &mut Game, x: i16, y: i16) {
    g.spend(Work::DirtPixel);
    let color = g.random.random_below(g.environment.dirt_color_count);
    g.put_pixel(x, y, g.environment.dirt_colors[color]);
}
