//! The sky (`sky.cpp`, segment 42c2).
//!
//! The original also has the skies as classes (42c2:0b62 to 42c2:14e9, 42c2:16f3 and 42c2:1733), but no object is ever made.
//! Its branches for too little memory (state -1 of the bitmap, then Plain instead of Storm and Sunset) cannot happen here.

use crate::choices::Sky;
use crate::disc::walk_disc;
use crate::dissolve::dissolve_some;
use crate::draw3d::draw_raised_box;
use crate::exe::Exe;
use crate::exe::addresses::messages::G_MSG_SKY_WAIT;
use crate::exe::addresses::sky as at;
use crate::font::{draw_text, text_width};
use crate::initgfx::set_draw_color;
use crate::lightning::{lightning_strike, thunder};
use crate::meteor::meteor_strike;
use crate::palette::{palette_buffer_set, palette_write};
use crate::platform::clock::Work;
use crate::platform::num::{byte, index, low_word};
use crate::platform::x87::x87;
use crate::savearea::{restore_screen_area, save_screen_area};
use crate::state::Game;
use crate::table::Table;
use crate::uidisc::set_pixel_aspect;
use crate::vgacolor::set_vga_color;

pub struct State {
    /// Random never gives a cavern.
    pub setting_up_file_land: bool,
    pub sky_was_random: bool,
    /// a random number for each row, for the brightness of the stars
    pub star_factors: Table<i16>,
    pub sky_row_colors: Table<i16>,
    /// a bit for each pixel, by column: stars, clouds or the sun; empty before the first sky
    pub sky_bitmap: Table<Vec<u8>>,
    pub stars_made: bool,
    pub sky_height: i16,
    pub sky_column_bytes: i16,
    pub sky_lowest_row: i16,
    /// rows for each colour of the clouds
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
            stars_made: exe.get(&at::G_STARS_MADE) != 0,
            sky_height: 0,
            sky_column_bytes: 0,
            sky_lowest_row: 0,
            cloud_step: 0,
        }
    }

    fn set_bit(&mut self, x: i16, y: i16) {
        self.sky_bitmap[x][index(y >> 3)] |= 1 << (y & 7);
    }

    /// The flames of a dying tank at the right edge ask for columns beyond the picture when the walls wrap. The original reads
    /// foreign memory there and draws the pixels at the left edge; here the answer is always no.
    fn get_bit(&self, x: i16, y: i16) -> bool {
        let column = usize::try_from(x).ok().and_then(|x| self.sky_bitmap.get(x));
        column.is_some_and(|bits| bits[index(y >> 3)] & 1 << (y & 7) != 0)
    }
}

/// `sky_mark_pixel` (42c2:006d)
fn sky_mark_pixel(g: &mut Game, x: i16, y: i16) {
    g.sky.sky_lowest_row = g.sky.sky_lowest_row.max(y);
    g.sky.set_bit(x, y);
}

/// `sky_restore_random` (42c2:00da): the setting is `Random` again, not what it became.
pub fn sky_restore_random(g: &mut Game) {
    if g.sky.sky_was_random {
        g.game.cfg_sky = Sky::Random;
        g.sky.sky_was_random = false;
    }
}

/// One shade of a colour change: `f(entry)` is red, green and blue.
fn set_entries(g: &mut Game, first: i16, count: i16, f: impl Fn(i16) -> [i16; 3]) {
    for i in 0..count {
        let [red, green, blue] = f(i);
        palette_buffer_set(g, first + i, red, green, blue);
    }
}

/// A colour for each row, from the distance to the lower end of the field
fn set_row_colors(g: &mut Game, color: impl Fn(i16) -> i16) {
    for y in g.gfxvars.field_top..=g.gfxvars.field_bottom {
        g.sky.sky_row_colors[y] = color(g.gfxvars.field_bottom - y);
    }
}

fn clear_bitmap(g: &mut Game) {
    for x in g.gfxvars.field_left..=g.gfxvars.field_right {
        g.sky.sky_bitmap[x].fill(0);
    }
}

/// `setup_sky` (42c2:00ff): colours and shapes of the sky; `Random` becomes one of the others here.
pub fn setup_sky(g: &mut Game) {
    let old_sky = g.game.cfg_sky;
    let height = g.gfxvars.field_bottom - g.gfxvars.field_top;
    g.sky.sky_height = height;
    let (rows, columns) = (index(g.gfxvars.screen_bottom + 1), index(g.gfxvars.screen_right + 1));
    if g.sky.sky_row_colors.is_empty() {
        g.sky.sky_row_colors = Table::new(rows);
    }
    if g.game.cfg_sky == Sky::Random || g.sky.sky_was_random {
        g.sky.sky_was_random = true;
        loop {
            g.game.cfg_sky = Sky::from_int(g.random.random_below(6));
            if !(g.sky.setting_up_file_land && g.game.cfg_sky == Sky::Cavern) {
                break;
            }
        }
    }
    g.game.is_cavern = g.game.cfg_sky == Sky::Cavern;
    if g.sky.sky_bitmap.is_empty() {
        g.sky.sky_column_bytes = (g.gfxvars.screen_bottom + 9) / 8 + 1;
        g.sky.sky_bitmap = Table::from(vec![vec![0; index(g.sky.sky_column_bytes)]; columns]);
    }
    if g.sky.star_factors.is_empty() {
        g.sky.star_factors = Table::new(rows);
    }
    let has_message = !matches!(g.game.cfg_sky, Sky::Plain | Sky::Shaded) && !g.mainmenu.quiet_sky;
    let area = has_message.then(|| draw_wait_message(g));
    match g.game.cfg_sky {
        Sky::Plain => set_vga_color(g, 0x78, 9, 9, 31),
        Sky::Shaded => {
            set_entries(g, 0, 30, |i| [29 - i, 29 - i, 63]);
            palette_write(g, 0x78, 30);
            set_row_colors(g, |up| up * 29 / height + 0x78);
        }
        Sky::Stars => {
            set_vga_color(g, 0x78, 5, 5, 10);
            set_entries(g, 0, 29, |i| [i * 2 + 7; 3]);
            palette_write(g, 0x79, 29);
            if old_sky != Sky::Stars || !g.sky.stars_made {
                make_stars(g);
            }
        }
        Sky::Storm => {
            set_entries(g, 0, 10, |i| [i, i, i + 30]);
            set_entries(g, 10, 20, |i| [i * 2; 3]);
            palette_write(g, 0x78, 30);
            g.sky.cloud_step = if g.gfxvars.screen_right == 359 { 3 } else { 2 };
            set_row_colors(g, |up| up * 9 / height + 0x78);
            clear_bitmap(g);
            make_clouds(g);
        }
        Sky::Sunset => {
            set_shadow_color(g, 0x78, 63, 63, 0, 1);
            // from one colour to the next: yellow, red, blue, dark blue
            set_entries(g, 0, 10, |i| blend(i, [63, 63, 0], [63, 20, 20]));
            set_entries(g, 10, 10, |i| blend(i, [63, 20, 20], [29, 29, 63]));
            set_entries(g, 20, 9, |i| blend(i, [29, 29, 63], [9, 9, 31]));
            palette_write(g, 0x79, 29);
            set_row_colors(g, |up| up * 28 / height + 0x79);
            clear_bitmap(g);
            let (x, y, radius) = (g.gfxvars.screen_right >> 1, g.gfxvars.field_bottom - 5, g.gfxvars.screen_right / 3);
            walk_disc(g, x, y, radius, sky_mark_pixel);
        }
        Sky::Cavern => {
            let dirt = [g.game.dirt_red, g.game.dirt_green, g.game.dirt_blue];
            set_entries(g, 0, 30, |i| {
                let f = f64::from(x87(i + 8) / x87(45.0));
                dirt.map(|c| (x87(c) * x87(f)).trunc_to_i16())
            });
            palette_write(g, 0x78, 30);
            let middle = (g.gfxvars.field_top + g.gfxvars.field_bottom) / 2;
            let bottom = g.gfxvars.field_bottom;
            set_row_colors(g, |up| (bottom - up - middle).abs() * 29 / (height / 2) + 0x78);
        }
        Sky::Black => {
            for i in 0..30 {
                set_shadow_color(g, i + 0x78, 63, 29 - i, 29 - i, 0);
            }
            set_entries(g, 0, 30, |_| [0; 3]);
            palette_write(g, 0x78, 30);
            set_entries(g, 0, 0x68, |_| [0; 3]);
            palette_write(g, 0, 0x68);
            // the original has other colours for a cavern here, but there is no black cavern
            set_row_colors(g, |up| up * 29 / height + 0x78);
        }
        Sky::Random => {}
    }
    if let Some(area) = area {
        restore_screen_area(g, area);
    }
}

/// "Please wait" in the middle of the screen; the result is what was there.
fn draw_wait_message(g: &mut Game) -> crate::savearea::SaveArea {
    let message = g.exe.pointed(&G_MSG_SKY_WAIT);
    let height = 42;
    let text = text_width(g, message);
    let width = text + 40;
    let (x, y) = ((g.gfxvars.screen_right - width) >> 1, (g.gfxvars.screen_bottom - height) >> 1);
    let area = save_screen_area(g, x, y, x + width, y + height);
    draw_raised_box(g, x, y, width, height, g.gfxvars.color_panel);
    set_draw_color(g, g.gfxvars.color_text);
    draw_text(g, x + ((width - text) >> 1), y + 12, message);
    area
}

/// Step `i` of 10 from colour `from` to colour `to`; the first step is 0.9 of `from`.
fn blend(i: i16, from: [i16; 3], to: [i16; 3]) -> [i16; 3] {
    let a = f64::from((x87(9.0) - x87(i)) / x87(10.0));
    let b = f64::from(x87(1.0) - x87(a));
    std::array::from_fn(|c| (x87(a) * x87(from[c]) + x87(b) * x87(to[c])).trunc_to_i16())
}

/// Stars at a thirtieth of all places. They stay the same as long as the sky does not change.
fn make_stars(g: &mut Game) {
    g.sky.stars_made = true;
    let (left, right) = (g.gfxvars.field_left, g.gfxvars.field_right);
    let (top, bottom) = (g.gfxvars.field_top, g.gfxvars.field_bottom);
    for y in top..=bottom {
        g.sky.star_factors[y] = g.random.random_below(32000);
        g.sky.sky_row_colors[y] = 30 - (bottom - y) * 29 / g.sky.sky_height;
    }
    clear_bitmap(g);
    let (width, height) = (right - left + 1, bottom - top + 1);
    let count = low_word(i64::from(width) * i64::from(height) / 30);
    // C: sky_mark_star (42c2:0008)
    dissolve_some(g, width, height, count, |g, x, y| g.sky.set_bit(left + x, top + y));
}

/// Clouds are flat discs along the upper edge.
fn make_clouds(g: &mut Game) {
    let top = g.gfxvars.field_top;
    g.sky.sky_lowest_row = top;
    let aspect = g.gfxvars.pixel_aspect;
    set_pixel_aspect(g, (x87(aspect) * x87(1.8)).into());
    let mut x = 0;
    while x < g.gfxvars.screen_right {
        let radius = g.random.random_below(20) + 30;
        walk_disc(g, x, top, radius, sky_mark_pixel);
        x += g.random.random_below(20) + 15;
    }
    set_pixel_aspect(g, aspect);
}

/// `set_shadow_color` (42c2:0a26): the real colour while the sky is black, on the screen too if `now` is not 0
pub fn set_shadow_color(g: &mut Game, i: i16, red: i16, green: i16, blue: i16, now: i16) {
    g.game.shadow_palette[i] = [byte(red), byte(green), byte(blue)];
    if now != 0 {
        set_vga_color(g, i, red, green, blue);
    }
}

/// `black_sky_show` (42c2:0a79): with the black sky, blasts make the land visible.
pub fn black_sky_show(g: &mut Game, show: bool) {
    const COUNT: i16 = 0x69;
    if g.game.cfg_sky != Sky::Black {
        return;
    }
    let fill = |g: &mut Game, entries: std::ops::Range<i16>, from: i16| {
        for i in entries {
            g.palette.buffer[index(i)] = if show { g.game.shadow_palette[i + from] } else { [0; 3] };
        }
    };
    fill(g, 0..40, 110);
    palette_write(g, 110, 40);
    fill(g, 0..COUNT, 0);
    palette_write(g, 0, COUNT);
}

/// `draw_sky_pixel` (42c2:1519)
pub fn draw_sky_pixel(g: &mut Game, x: i16, y: i16) {
    g.spend(Work::SkyPixel);
    let color = match g.game.cfg_sky {
        Sky::Plain => 0x78,
        Sky::Shaded | Sky::Cavern | Sky::Black => g.sky.sky_row_colors[y],
        Sky::Stars => {
            if g.sky.get_bit(x, y) {
                // the product wraps in the original too
                let n = (g.sky.star_factors[y].wrapping_mul(x) % 30).abs() - g.sky.sky_row_colors[y];
                n.max(0) + 0x78
            } else {
                0x78
            }
        }
        Sky::Storm => {
            if g.sky.get_bit(x, y) {
                ((y - g.gfxvars.field_top) / g.sky.cloud_step).min(20) + 0x82
            } else {
                g.sky.sky_row_colors[y]
            }
        }
        Sky::Sunset => {
            if g.sky.get_bit(x, y) {
                0x78
            } else {
                g.sky.sky_row_colors[y]
            }
        }
        Sky::Random => return,
    };
    g.put_pixel(x, y, color);
}

/// `hostile_sky_event` (42c2:1789): after a turn (`e` = 1), a meteor or a thunderstorm; nothing for 2
pub fn hostile_sky_event(g: &mut Game, e: i16) {
    if e == 2 {
        return;
    }
    match g.game.cfg_sky {
        Sky::Stars => {
            if g.random.random_below(4) == 1 {
                meteor_strike(g);
            }
        }
        Sky::Storm => {
            if g.random.random_below(4) == 1 {
                lightning_strike(g);
            } else if g.random.random_below(2) == 0 {
                thunder(g);
            }
        }
        Sky::Plain | Sky::Shaded | Sky::Sunset | Sky::Cavern | Sky::Black | Sky::Random => {}
    }
}

/// `free_sky` (42c2:17eb): at the end of the program
pub fn free_sky(g: &mut Game) {
    g.sky.sky_bitmap = Table::default();
    g.sky.star_factors = Table::default();
    g.sky.sky_row_colors = Table::default();
}
