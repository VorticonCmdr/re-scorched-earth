//! Screen, colours and pointer settings (`gfxvars.c`), and the functions of the graphics driver.
//!
//! The original calls the driver through pointers (`(*g_put_pixel)(x, y, color)`), which `init_graphics` takes from the
//! table of modes. Here they are methods of `Game`: the mode decides, and each call costs its time.

use crate::exe::Exe;
use crate::exe::addresses::gfxvars as at;
use crate::keyboard::kb_interrupt;
use crate::platform::clock::Work;
use crate::platform::num::byte;
use crate::platform::vga::{Image, Mode};
use crate::state::Game;

pub struct State {
    pub graphics_mode: i16,
    pub box_edge_rows: i16,
    pub draw_color: i16,
    pub color_count: i16,
    pub cfg_mouse_rate: f64,
    pub mouse_scale_x: f64,
    pub mouse_present: bool,
    pub joystick_present: bool,
    pub use_joystick: bool,
    pub joy_dead_zone: i16,
    pub joystick_scale_x: f64,
    pub joystick_rest_x: i16,
    pub joystick_rest_y: i16,
    pub pixel_aspect: f64,
    pub color_cursor: i16,
    pub color_text: i16,
    pub color_disabled: i16,
    pub color_white: i16,
    pub color_panel: i16,
    pub color_grey45: i16,
    pub color_black: i16,
    pub color_light_edge: i16,
    pub color_dark_edge: i16,
    pub color_shadow_edge: i16,
    pub aspect_scale_x: u16,
    pub aspect_scale_y: u16,
    pub field_bottom: i16,
    pub screen_bottom: i16,
    pub field_right: i16,
    pub screen_right: i16,
    pub field_top: i16,
    pub field_left: i16,
    pub use_mouse: bool,
    pub cfg_sound: bool,
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            graphics_mode: exe.get(&at::G_GRAPHICS_MODE),
            box_edge_rows: exe.get(&at::G_BOX_EDGE_ROWS),
            draw_color: exe.get(&at::G_DRAW_COLOR),
            color_count: exe.get(&at::G_COLOR_COUNT),
            cfg_mouse_rate: exe.get(&at::CFG_MOUSE_RATE),
            mouse_scale_x: exe.get(&at::G_MOUSE_SCALE_X),
            mouse_present: exe.get(&at::G_MOUSE_PRESENT) != 0,
            joystick_present: exe.get(&at::G_JOYSTICK_PRESENT) != 0,
            use_joystick: exe.get(&at::G_USE_JOYSTICK) != 0,
            joy_dead_zone: exe.get(&at::G_JOY_DEAD_ZONE),
            joystick_scale_x: exe.get(&at::G_JOYSTICK_SCALE_X),
            joystick_rest_x: exe.get(&at::G_JOYSTICK_REST_X),
            joystick_rest_y: exe.get(&at::G_JOYSTICK_REST_Y),
            pixel_aspect: exe.get(&at::G_PIXEL_ASPECT),
            color_cursor: 0,
            color_text: 0,
            color_disabled: 0,
            color_white: 0,
            color_panel: 0,
            color_grey45: 0,
            color_black: 0,
            color_light_edge: 0,
            color_dark_edge: 0,
            color_shadow_edge: 0,
            aspect_scale_x: 0,
            aspect_scale_y: 0,
            field_bottom: 0,
            screen_bottom: 0,
            field_right: 0,
            screen_right: 0,
            field_top: 0,
            field_left: 0,
            use_mouse: false,
            cfg_sound: false,
        }
    }
}

/// Pixels of a rectangle, for its costs.
fn area(x1: i16, y1: i16, x2: i16, y2: i16) -> u32 {
    (u32::from(x1.abs_diff(x2)) + 1) * (u32::from(y1.abs_diff(y2)) + 1)
}

impl Game {
    /// The clock goes on, and with it pictures, input and interrupts.
    pub fn spend(&mut self, work: Work) {
        self.machine.spend(work);
        self.interrupts();
    }

    /// Interrupt 9, if keys have arrived.
    pub fn interrupts(&mut self) {
        while let Some(code) = self.machine.key_codes.pop_front() {
            kb_interrupt(self, code);
        }
    }

    /// C: `delay`
    pub fn delay(&mut self, ms: u16) {
        self.machine.delay(ms);
        self.interrupts();
    }

    /// Not 360x480: Fastgraph draws.
    fn fastgraph(&self) -> bool {
        self.machine.vga.mode() != Mode::X360
    }

    /// C: `(*g_put_pixel)(x, y, color)`
    pub fn put_pixel(&mut self, x: i16, y: i16, color: i16) {
        self.spend(Work::PutPixel);
        if self.fastgraph() {
            self.machine.vga.point(x, y, byte(color));
        } else {
            self.machine.vga.put_pixel(x, y, byte(color));
        }
    }

    /// C: `(*g_get_pixel)(x, y)`
    pub fn get_pixel(&mut self, x: i16, y: i16) -> i16 {
        self.spend(Work::GetPixel);
        self.machine.vga.get_pixel(x, y).into()
    }

    /// C: `(*g_hline)(x1, x2, y, color)`
    pub fn hline(&mut self, x1: i16, x2: i16, y: i16, color: i16) {
        self.spend(Work::HLine { pixels: area(x1, 0, x2, 0) });
        if self.fastgraph() {
            self.machine.vga.draw((x1, y), (x2, y), byte(color));
        } else {
            self.machine.vga.x360_hline(x1, x2, y, byte(color));
        }
    }

    /// C: `(*g_vline)(x, y1, y2, color)`
    pub fn vline(&mut self, x: i16, y1: i16, y2: i16, color: i16) {
        self.spend(Work::VLine { pixels: area(0, y1, 0, y2) });
        if self.fastgraph() {
            self.machine.vga.draw((x, y1), (x, y2), byte(color));
        } else {
            self.machine.vga.x360_vline(x, y1, y2, byte(color));
        }
    }

    /// Fastgraph's driver puts the corners in order, the one for 360x480 does not.
    fn corners(&self, x1: i16, y1: i16, x2: i16, y2: i16) -> (i16, i16, i16, i16) {
        if self.fastgraph() { (x1.min(x2), y1.min(y2), x1.max(x2), y1.max(y2)) } else { (x1, y1, x2, y2) }
    }

    /// C: `(*g_fill_rect)(x1, y1, x2, y2, color)`
    pub fn fill_rect(&mut self, x1: i16, y1: i16, x2: i16, y2: i16, color: i16) {
        self.spend(Work::Fill { pixels: area(x1, y1, x2, y2) });
        let (x1, y1, x2, y2) = self.corners(x1, y1, x2, y2);
        self.machine.vga.fill_box(x1, y1, x2, y2, byte(color));
    }

    /// C: `(*g_save_rect)(x1, y1, x2, y2, image)`
    pub fn save_rect(&mut self, x1: i16, y1: i16, x2: i16, y2: i16) -> Image {
        self.spend(Work::Image { pixels: area(x1, y1, x2, y2) });
        let (x1, y1, x2, y2) = self.corners(x1, y1, x2, y2);
        self.machine.vga.get_image(x1, y1, x2, y2)
    }

    /// C: `(*g_restore_rect)(x, y, image)`
    pub fn restore_rect(&mut self, x: i16, y: i16, image: &Image) {
        self.spend(Work::Image { pixels: u32::from(image.width) * u32::from(image.height) });
        self.machine.vga.put_image(x, y, image);
    }

    /// C: `is_dirt`, an inline function in many modules
    #[must_use]
    pub const fn is_dirt(color: i16) -> bool {
        color >= 0x50 && color <= 0x68
    }
}
