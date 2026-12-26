//! `dialog.cpp`.

use crate::dbgprintf::debug_printf;
use crate::digits::long_to_string_commas;
use crate::draw3d::{draw_raised_box, draw_sunken_frame};
use crate::exe::Exe;
use crate::exe::addresses::dialog as at;
use crate::font::{draw_text, text_width};
use crate::game::exit_program;
use crate::initgfx::{exit_graphics, set_draw_color};
use crate::keytables::{key_to_scancode, scancode_to_char};
use crate::platform::clock::Work;
use crate::platform::num::{byte, index, int};
use crate::platform::printf::format;
use crate::platform::x87::x87;
use crate::pointer::{
    pointer_get, pointer_hide, pointer_is_visible, pointer_set_pos, pointer_show, pointer_track, pointer_update,
};
use crate::savearea::{SaveArea, restore_screen_area, save_screen_area};
use crate::speaker::beep;
use crate::state::Game;
use crate::table::Table;
use crate::timer::timer_ticks;
use crate::uidisc::ui_draw_disc;
use crate::vgacolor::set_vga_color;

/// A window in `g.dialog.dialogs` (C: a `Dialog *`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct DialogId(usize);

impl DialogId {
    /// The dialog that was made as number `i`, from 0
    #[must_use]
    pub const fn new(i: usize) -> Self {
        Self(i)
    }
}

/// A widget in `g.dialog.widgets`. Two dialogs can share one (`dialog_borrow_widget`).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct WidgetId(usize);

/// What a dialog does after a callback.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Outcome {
    /// 0: it goes on
    Stay,
    /// 1: it ends
    Close,
    /// 2: it ends, and the button is not drawn as released
    CloseAsIs,
}

pub type Enabled = fn(&mut Game) -> bool;
pub type Action = fn(&mut Game, DialogId, i16) -> Outcome;
pub type Allowed = fn(&mut Game, i16) -> bool;
pub type Click = fn(&mut Game, DialogId, i16, i16) -> Outcome;

/// `kind` of a widget
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Kind {
    #[default]
    Label = 0,
    Button = 1,
    Spinner = 2,
    Choice = 3,
    TextField = 4,
    Checkbox = 5,
    Slider = 6,
    ClickArea = 7,
    Radio = 8,
    Key = 9,
    KeyField = 10,
}

/// `Widget` in `dialog.h`
#[derive(Clone, Debug, Default)]
pub struct Widget {
    pub kind: Kind,
    pub enabled: bool,
    pub is_enabled: Option<Enabled>,
    pub allowed: Option<Allowed>,
    pub hotkey: i16,
    pub value: i16,
    pub f10: i16,
    pub label: Vec<u8>,
    pub text: Vec<u8>,
    pub names: Vec<&'static [u8]>,
    pub positions: Table<i16>,
    pub hotkeys: Table<i16>,
    pub number: f64,
    pub low: f64,
    pub high: f64,
    pub step: f64,
    pub decimals: i16,
    pub x1: i16,
    pub y1: i16,
    pub x2: i16,
    pub y2: i16,
    pub text_x: i16,
    pub on_press: Option<Action>,
    pub on_click: Option<Click>,
}

/// `Dialog` in `dialog.h`
#[derive(Clone, Debug, Default)]
pub struct Dialog {
    pub x1: i16,
    pub y1: i16,
    pub x2: i16,
    pub y2: i16,
    pub f0a: bool,
    pub f0c: bool,
    pub f0e: bool,
    pub background: Option<SaveArea>,
    pub on_draw: Option<fn(&mut Game, DialogId)>,
    pub after_action: Option<fn(&mut Game, DialogId) -> Outcome>,
    pub on_idle: Option<Enabled>,
    pub widgets: Table<WidgetId>,
    /// the widget belongs to another dialog
    pub borrowed: Table<bool>,
}

/// All windows and widgets. `dialog_destroy` leaves an empty place, so an old number never means a new window.
#[derive(Debug, Default)]
pub struct Arena {
    dialogs: Vec<Option<Dialog>>,
    widgets: Vec<Option<Widget>>,
}

impl std::ops::Index<DialogId> for Game {
    type Output = Dialog;

    fn index(&self, w: DialogId) -> &Dialog {
        self.dialog.arena.dialogs[w.0].as_ref().expect("this dialog is closed")
    }
}

impl std::ops::IndexMut<DialogId> for Game {
    fn index_mut(&mut self, w: DialogId) -> &mut Dialog {
        self.dialog.arena.dialogs[w.0].as_mut().expect("this dialog is closed")
    }
}

impl std::ops::Index<WidgetId> for Game {
    type Output = Widget;

    fn index(&self, i: WidgetId) -> &Widget {
        self.dialog.arena.widgets[i.0].as_ref().expect("this widget is gone")
    }
}

impl std::ops::IndexMut<WidgetId> for Game {
    fn index_mut(&mut self, i: WidgetId) -> &mut Widget {
        self.dialog.arena.widgets[i.0].as_mut().expect("this widget is gone")
    }
}

impl Game {
    /// C: `w->widgets[i]`
    #[must_use]
    pub fn widget(&self, w: DialogId, i: i16) -> &Widget {
        &self[self[w].widgets[i]]
    }

    /// C: `w->widgets[i]`, to change it
    pub fn widget_mut(&mut self, w: DialogId, i: i16) -> &mut Widget {
        let id = self[w].widgets[i];
        &mut self[id]
    }
}

pub struct State {
    pub arena: Arena,
    pub dialog_skip_save: bool,
    pub next_dialog: Option<DialogId>,
    pub next_dialog_redraw: bool,
    pub dialog_pushed_key: i16,
    pub radio_outer_radius: i16,
    pub radio_inner_radius: i16,
    pub menu_get_key: fn(&mut Game) -> i16,
    pub menu_input_was_mouse: bool,
    pub raw_key_fn: Option<fn(&mut Game) -> i16>,
    pub menu_text_buffer: Vec<u8>,
    pub text_edit_buffer: Vec<u8>,
    pub drag_saved: [Option<SaveArea>; 4],
}

impl State {
    #[must_use]
    pub fn new(exe: &'static Exe) -> Self {
        Self {
            arena: Arena::default(),
            dialog_skip_save: exe.get(&at::G_DIALOG_SKIP_SAVE) != 0,
            next_dialog: None,
            next_dialog_redraw: exe.get(&at::G_NEXT_DIALOG_REDRAW) != 0,
            dialog_pushed_key: exe.get(&at::G_DIALOG_PUSHED_KEY),
            radio_outer_radius: exe.get(&at::G_RADIO_OUTER_RADIUS),
            radio_inner_radius: exe.get(&at::G_RADIO_INNER_RADIUS),
            menu_get_key: menu_get_key_dos,
            menu_input_was_mouse: false,
            raw_key_fn: None,
            menu_text_buffer: Vec::new(),
            text_edit_buffer: Vec::new(),
            drag_saved: [const { None }; 4],
        }
    }
}

/// `menu_fatal_error` (4f19:000c); the text is complete already.
pub fn menu_fatal_error(g: &mut Game, text: &[u8]) {
    g.dialog.menu_text_buffer = text.to_vec();
    exit_graphics(g);
    g.machine.print(text);
    g.machine.print(b"\n");
    exit_program(g, 1);
}

/// `%.*lf`, or a whole number with commas
fn number_text(g: &mut Game, number: f64, decimals: i16) -> Vec<u8> {
    let text = if decimals == 0 {
        long_to_string_commas(i32::try_from(x87(number).trunc()).unwrap_or(i32::MIN))
    } else {
        format(g.exe.text(&at::LIT_00), &[decimals.into(), number.into()])
    };
    g.dialog.menu_text_buffer.clone_from(&text);
    text
}

/// `spinner_format_value` (4f19:004c)
pub fn spinner_format_value(g: &mut Game, w: DialogId, i: i16) -> Vec<u8> {
    let (number, decimals) = (g.widget(w, i).number, g.widget(w, i).decimals);
    number_text(g, number, decimals)
}

/// `dialog_create` (4f19:00e2)
pub fn dialog_create(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> DialogId {
    let dialogs = &mut g.dialog.arena.dialogs;
    dialogs.push(Some(Dialog { x1, y1, x2, y2, f0e: true, ..Dialog::default() }));
    DialogId(dialogs.len() - 1)
}

/// `dialog_center` (4f19:019c)
pub fn dialog_center(g: &mut Game, w: DialogId, x1: i16, y1: i16, x2: i16, y2: i16) {
    let w = &mut g[w];
    let (width, height) = (w.x2 - w.x1, w.y2 - w.y1);
    let mut dx = (x2 - x1 - width) >> 1;
    let dy = (y2 - y1 - height) >> 1;
    while x1 + dx + width >= x2 && dx + x1 > 0 {
        dx -= 1;
    }
    (w.x1, w.y1) = (x1 + dx, y1 + dy);
    (w.x2, w.y2) = (w.x1 + width, w.y1 + height);
}

/// `dialog_destroy` (4f19:024c)
pub fn dialog_destroy(g: &mut Game, w: DialogId) {
    let arena = &mut g.dialog.arena;
    if let Some(dialog) = arena.dialogs[w.0].take() {
        for (i, borrowed) in dialog.widgets.iter().zip(dialog.borrowed.iter()) {
            if !borrowed {
                arena.widgets[i.0] = None;
            }
        }
    }
}

/// `dialog_restore_background` (4f19:033b)
pub fn dialog_restore_background(g: &mut Game, w: DialogId) {
    if let Some(area) = g[w].background.take() {
        restore_screen_area(g, area);
    }
}

/// `dialog_reopen` (4f19:036f)
pub fn dialog_reopen(g: &mut Game, w: DialogId) {
    pointer_hide(g);
    dialog_restore_background(g, w);
    pointer_show(g);
    g.dialog.dialog_skip_save = false;
    dialog_open(g, w);
}

/// C: `w->count`
fn count(g: &Game, w: DialogId) -> i16 {
    int(g[w].widgets.len())
}

/// The frame of a dialog, unless it has none.
fn draw_frame(g: &mut Game, w: DialogId) {
    let Dialog { x1, y1, x2, y2, f0e, .. } = g[w];
    if f0e {
        draw_raised_box(g, x1, y1, x2 - x1, y2 - y1, g.gfxvars.color_panel);
    }
}

/// C: `(*w->widgets[i]->is_enabled)()`
fn ask_enabled(g: &mut Game, w: DialogId, i: i16) -> bool {
    g.widget(w, i).is_enabled.is_none_or(|f| f(g))
}

fn draw_widgets(g: &mut Game, w: DialogId) {
    for i in 0..count(g, w) {
        g.widget_mut(w, i).enabled = ask_enabled(g, w, i);
        widget_draw(g, w, i);
    }
}

fn draw_extra(g: &mut Game, w: DialogId) {
    if let Some(draw) = g[w].on_draw {
        draw(g, w);
    }
}

/// `dialog_redraw_parts` (4f19:039f): 1 = frame, 2 = widgets, 4 = what the owner draws
pub fn dialog_redraw_parts(g: &mut Game, w: DialogId, parts: i16) {
    if parts & 1 != 0 {
        draw_frame(g, w);
    }
    if parts & 2 != 0 {
        draw_widgets(g, w);
    }
    if parts & 4 != 0 {
        draw_extra(g, w);
    }
}

/// C: `(*g_menu_get_key)()`
fn get_key(g: &mut Game) -> i16 {
    (g.dialog.menu_get_key)(g)
}

fn wait_keys(g: &mut Game) {
    while get_key(g) != 0 {}
}

fn wait_buttons(g: &mut Game) {
    while pointer_get(g).0 != 0 {}
}

/// Until all keys are read and no button is down.
fn wait_release(g: &mut Game) {
    wait_keys(g);
    wait_buttons(g);
}

/// What the player has chosen.
#[derive(Clone, Copy)]
struct Hit {
    widget: i16,
    /// for radio buttons
    key: i16,
    /// for sliders and click areas, from the corner of the dialog
    x: i16,
    y: i16,
    /// for spinners and choices
    dir: Dir,
}

/// What a key belongs to.
#[derive(Clone, Copy)]
enum Target {
    Nothing,
    /// Escape
    Leave,
    Widget(i16),
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Dir {
    Up,
    Down,
}

/// The widget at a place, from the corner of the dialog
fn widget_at(g: &Game, w: DialogId, x: i16, y: i16) -> Option<i16> {
    (0..count(g, w)).find(|i| {
        let b = g.widget(w, *i);
        b.enabled && (b.x1..=b.x2).contains(&x) && (b.y1..=b.y2).contains(&y)
    })
}

/// The widget for a key
fn widget_for_key(g: &Game, w: DialogId, key: i16) -> Target {
    let leaves = key == 27 && !g[w].f0a;
    for i in 0..count(g, w) {
        let b = g.widget(w, i);
        if !b.enabled {
            continue;
        }
        if b.hotkey == key {
            return Target::Widget(if b.kind == Kind::Key && b.value >= 0 { b.value } else { i });
        }
        if b.kind == Kind::Radio {
            if b.hotkeys.contains(&key) {
                return Target::Widget(i);
            }
            if leaves {
                break;
            }
        }
    }
    if leaves { Target::Leave } else { Target::Nothing }
}

/// The part of `dialog_run` that waits. `None` if the dialog ends.
fn wait_for_input(g: &mut Game, w: DialogId) -> Option<Hit> {
    loop {
        if g[w].on_idle.is_some_and(|f| f(g)) || g.game.leave_game != 0 {
            return None;
        }
        pointer_update(g);
        let mut key = std::mem::take(&mut g.dialog.dialog_pushed_key);
        if key == 0 {
            key = get_key(g);
            if (0x41..=0x5a).contains(&key) {
                key += 0x20;
            }
        }
        if key != 0 {
            g.dialog.menu_input_was_mouse = false;
            let dir = if bios_shift_flags(g) & 8 != 0 { Dir::Down } else { Dir::Up };
            match widget_for_key(g, w, key) {
                Target::Nothing => {}
                Target::Leave => return None,
                Target::Widget(widget) => {
                    let x = if g.widget(w, widget).kind == Kind::Slider { slider_next_stop(g, w, widget) } else { 0 };
                    return Some(Hit { widget, key, x, y: 0, dir });
                }
            }
            continue;
        }
        let (buttons, x, y) = pointer_get(g);
        if buttons == 0 {
            continue;
        }
        g.dialog.menu_input_was_mouse = true;
        let Dialog { x1, y1, x2, y2, f0a, .. } = g[w];
        let outside = !(x1..=x2).contains(&x) || !(y1..=y2).contains(&y);
        let (x, y) = (x - x1, y - y1);
        if (0..=11).contains(&x) {
            dialog_drag(g, w);
        }
        if let Some(widget) = widget_at(g, w, x, y) {
            if g.widget(w, widget).kind == Kind::Radio {
                key = radio_option_at(g, w, widget, x, y);
            }
            if key != -1 {
                return Some(Hit { widget, key, x, y, dir: if buttons & 1 != 0 { Dir::Down } else { Dir::Up } });
            }
        } else if outside && !f0a {
            return None;
        }
    }
}

/// C: `(*w->widgets[i]->on_press)(w, i)`
fn press(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    g.widget(w, i).on_press.map_or(Outcome::Stay, |f| f(g, w, i))
}

/// A button goes down, does its work and comes up again.
fn press_button(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    pointer_hide(g);
    timer_ticks(g); // kept in a variable that nobody reads
    let (x1, y1, x2, y2) = widget_rect(g, w, i);
    g.fill_rect(x1, y1, x2, y2, g.gfxvars.color_panel);
    draw_sunken_frame(g, x1, y1, x2, y2);
    g.font.mark_hotkeys = false;
    draw_part(g, w, i, Part::Label, (x1 + 7, y1 + g.gfxvars.box_edge_rows + 2), g.gfxvars.color_text);
    g.font.mark_hotkeys = true;
    let result = press(g, w, i);
    pointer_show(g);
    wait_release(g);
    if result != Outcome::CloseAsIs && g.dialog.next_dialog.is_none() {
        pointer_hide(g);
        widget_draw(g, w, i);
        pointer_show(g);
    }
    result
}

/// What a widget does when it is chosen.
fn act(g: &mut Game, w: DialogId, hit: Hit) -> Outcome {
    let mut i = hit.widget;
    let mut result = Outcome::Stay;
    match g.widget(w, i).kind {
        Kind::Label if g.widget(w, i).on_press.is_none() => return result,
        Kind::Button => return press_button(g, w, i),
        Kind::Label | Kind::Key => {
            pointer_hide(g);
            result = press(g, w, i);
        }
        Kind::Spinner | Kind::Choice => {
            pointer_hide(g);
            step_value(g, w, i, hit.dir);
            pointer_show(g);
            wait_release(g);
            pointer_hide(g);
            widget_draw(g, w, i);
            pointer_show(g);
            return result;
        }
        Kind::ClickArea => {
            pointer_hide(g);
            result = g.widget(w, i).on_click.map_or(Outcome::Stay, |f| f(g, w, hit.x, hit.y));
        }
        Kind::Checkbox => {
            pointer_hide(g);
            let value = g.widget(w, i).value ^ 1;
            g.widget_mut(w, i).value = value;
            let (x, y) = (g.widget(w, i).text_x + g[w].x1 + 5, widget_rect(g, w, i).1 + 10);
            draw_check_mark(g, x, y, if value != 0 { g.gfxvars.color_black } else { g.gfxvars.color_panel });
        }
        Kind::TextField => {
            pointer_hide(g);
            let place = (g.widget(w, i).text_x + g[w].x1 + 2, widget_rect(g, w, i).1);
            draw_part(g, w, i, Part::Text, place, g.gfxvars.color_panel);
            let (length, allowed) = (g.widget(w, i).value, g.widget(w, i).allowed);
            match text_field_edit(g, w, place.0, place.1, length, allowed) {
                Some(text) => g.widget_mut(w, i).text = text,
                None => draw_part(g, w, i, Part::Text, place, g.gfxvars.color_text),
            }
            pointer_show(g);
            return result;
        }
        Kind::KeyField => {
            pointer_hide(g);
            loop {
                let (x, y, ..) = widget_rect(g, w, i);
                set_draw_color(g, g.gfxvars.color_panel);
                draw_key_name(g, x + 2, y, g.widget(w, i).value);
                let code = key_field_read(g, w, i);
                if code != -1 {
                    g.widget_mut(w, i).value = code;
                }
                set_draw_color(g, g.gfxvars.color_text);
                draw_key_name(g, x + 2, y, g.widget(w, i).value);
                if code == -1 || count(g, w) <= i + 1 || g.widget(w, i + 1).kind != Kind::KeyField {
                    break;
                }
                i += 1;
            }
        }
        Kind::Slider => {
            pointer_hide(g);
            slider_drag(g, w, i, hit.x);
        }
        Kind::Radio => {
            pointer_hide(g);
            radio_draw_dot(g, w, i, false);
            g.widget_mut(w, i).value = radio_find_hotkey(g, w, i, hit.key);
            radio_draw_dot(g, w, i, true);
        }
    }
    pointer_show(g);
    wait_release(g);
    result
}

/// `dialog_run` (4f19:045d): `mode` true: the screen below is saved and comes back at the end
pub fn dialog_run(g: &mut Game, w: DialogId, mode: bool) {
    let mut w = w;
    let visible = pointer_is_visible(g);
    let key_before = get_key(g) != 0;
    if visible {
        pointer_hide(g);
    }
    g.dialog.dialog_skip_save = !mode;
    dialog_open(g, w);
    let key_down = get_key(g) != 0 && key_before;
    g.dialog.dialog_skip_save = false;
    pointer_show(g);
    wait_buttons(g);
    if key_down {
        wait_keys(g);
    }
    while let Some(hit) = wait_for_input(g, w) {
        if act(g, w, hit) != Outcome::Stay {
            break;
        }
        if g[w].after_action.is_some_and(|f| f(g, w) != Outcome::Stay) {
            break;
        }
        if let Some(next) = g.dialog.next_dialog.take() {
            let background = g[w].background.take();
            // a switch to the same dialog loses the background
            g[next].background = background.filter(|_| next != w);
            w = next;
            if std::mem::take(&mut g.dialog.next_dialog_redraw) {
                pointer_hide(g);
                dialog_redraw_parts(g, w, 7);
                pointer_show(g);
            }
        }
    }
    pointer_hide(g);
    if mode {
        dialog_restore_background(g, w);
    }
    if visible {
        pointer_show(g);
    }
}

/// The line under a title, which is widget `i`: many dialogs have it in `on_draw`.
pub fn draw_title_line(g: &mut Game, w: DialogId, i: i16) {
    let (x1, x2, y) = (g[w].x1 + 5, g[w].x2 - 5, g[w].y1 + g.widget(w, i).y2);
    g.hline(x1, x2, y + 2, g.gfxvars.color_light_edge);
    g.hline(x1, x2, y + 3, g.gfxvars.color_dark_edge);
}

/// `dialog_center` with the whole screen
pub fn dialog_center_on_screen(g: &mut Game, w: DialogId) {
    dialog_center(g, w, 0, 0, g.gfxvars.screen_right, g.gfxvars.screen_bottom);
}

/// `enabled` of a widget that always is
pub const OK: Option<Enabled> = Some(dialog_ok);

/// `dialog_ok` (4f19:17d0)
pub fn dialog_ok(_: &mut Game) -> bool {
    true
}

/// `dialog_open` (4f19:17da)
pub fn dialog_open(g: &mut Game, w: DialogId) {
    let Dialog { x1, y1, x2, y2, .. } = g[w];
    g[w].background = if g.dialog.dialog_skip_save { None } else { Some(save_screen_area(g, x1, y1, x2, y2)) };
    draw_frame(g, w);
    draw_widgets(g, w);
    draw_extra(g, w);
}

/// `draw_check_mark` (4f19:18c5)
pub fn draw_check_mark(g: &mut Game, x: i16, y: i16, color: i16) {
    pixels(g, x, y - 2, color, &[(0, 0), (-1, -1), (1, -1), (-2, -2), (2, -2), (3, -3), (4, -4)]);
}

/// Pixels around a place
fn pixels(g: &mut Game, x: i16, y: i16, color: i16, places: &[(i16, i16)]) {
    for (dx, dy) in places {
        g.put_pixel(x + dx, y + dy, color);
    }
}

/// The corners of a widget on the screen
fn widget_rect(g: &Game, w: DialogId, i: i16) -> (i16, i16, i16, i16) {
    let (w, b) = (&g[w], g.widget(w, i));
    (b.x1 + w.x1, b.y1 + w.y1, b.x2 + w.x1, b.y2 + w.y1)
}

/// The words on a widget
#[derive(Clone, Copy)]
enum Part {
    Label,
    /// of a text field
    Text,
    /// the number of a spinner, the name of a choice
    Value,
}

/// The original takes each text as a format of `printf`: a `%` that a player has typed shows something else there.
fn draw_part(g: &mut Game, w: DialogId, i: i16, part: Part, (x, y): (i16, i16), color: i16) {
    set_draw_color(g, color);
    let b = g.widget(w, i);
    let text = match part {
        Part::Label => b.label.clone(),
        Part::Text => b.text.clone(),
        Part::Value if b.kind == Kind::Choice => b.names[index(b.value)].to_vec(),
        Part::Value => spinner_format_value(g, w, i),
    };
    draw_text(g, x, y, &text);
}

/// One of the two arrows of a spinner or a choice; `y` is the lowest row of the lower one.
fn draw_arrow(g: &mut Game, x: i16, y: i16, arrow: Dir, pressed: bool) {
    let c = &g.gfxvars;
    let (left, right) = if pressed { (c.color_dark_edge, c.color_white) } else { (c.color_white, c.color_dark_edge) };
    if arrow == Dir::Up {
        let base = if pressed { c.color_light_edge } else { c.color_shadow_edge };
        g.hline(x, x + 6, y - 6, base);
        pixels(g, x, y, left, &[(0, -7), (1, -8), (2, -9), (3, -10)]);
        pixels(g, x, y, right, &[(4, -9), (5, -8), (6, -7)]);
    } else {
        let base = if pressed { c.color_shadow_edge } else { c.color_light_edge };
        g.hline(x, x + 6, y - 4, base);
        pixels(g, x, y, left, &[(0, -3), (1, -2), (2, -1)]);
        pixels(g, x, y, right, &[(3, 0), (4, -1), (5, -2), (6, -3)]);
    }
}

/// Presses an arrow of a spinner or a choice, and shows the new value.
fn step_value(g: &mut Game, w: DialogId, i: i16, dir: Dir) {
    let (x, y, right, _) = widget_rect(g, w, i);
    draw_arrow(g, x, y + 11, dir, true);
    let entries = entries(g, w, i);
    let b = g.widget_mut(w, i);
    let up = dir == Dir::Up;
    if b.kind == Kind::Choice {
        b.value = match b.value + if up { 1 } else { -1 } {
            v if up && v >= entries => 0,
            v if v < 0 => entries - 1,
            v => v,
        };
    } else {
        b.number = f64::from(if up { x87(b.number) + x87(b.step) } else { x87(b.number) - x87(b.step) });
        if up && b.number > b.high {
            b.number = b.low;
        } else if !up && b.number < b.low {
            b.number = b.high;
        }
    }
    let text_x = b.text_x + g[w].x1;
    g.fill_rect(text_x, y, right, y + 11, g.gfxvars.color_panel);
    draw_part(g, w, i, Part::Value, (text_x, y), g.gfxvars.color_text);
}

/// `widget_draw` (4f19:1951)
pub fn widget_draw(g: &mut Game, w: DialogId, i: i16) {
    let (x1, y1, x2, y2) = widget_rect(g, w, i);
    let enabled = g.widget(w, i).enabled;
    let text_x = g.widget(w, i).text_x + g[w].x1;
    let color = if enabled { g.gfxvars.color_text } else { g.gfxvars.color_disabled };
    match g.widget(w, i).kind {
        Kind::Label => draw_part(g, w, i, Part::Label, (x1, y1), color),
        Kind::Button => {
            draw_raised_box(g, x1, y1, x2 - x1, y2 - y1, g.gfxvars.color_panel);
            let y = y1 + g.gfxvars.box_edge_rows;
            if !enabled {
                draw_part(g, w, i, Part::Label, (x1 + 6, y), g.gfxvars.color_light_edge);
            }
            draw_part(g, w, i, Part::Label, (x1 + 5, y), color);
        }
        Kind::Spinner | Kind::Choice => {
            draw_part(g, w, i, Part::Label, (x1 + 8, y1), color);
            draw_part(g, w, i, Part::Value, (text_x, y1), color);
            draw_arrow(g, x1, y1 + 11, Dir::Up, false);
            draw_arrow(g, x1, y1 + 11, Dir::Down, false);
        }
        Kind::Checkbox => {
            draw_part(g, w, i, Part::Label, (x1 + 8, y1), color);
            draw_sunken_frame(g, text_x, y1, text_x + 11, y1 + 11);
            if g.widget(w, i).value != 0 {
                draw_check_mark(g, text_x + 5, y1 + 10, g.gfxvars.color_black);
            }
        }
        Kind::TextField => {
            draw_part(g, w, i, Part::Label, (x1 + 8, y1), color);
            draw_sunken_frame(g, text_x, y1 - 1, x2, y2);
            draw_part(g, w, i, Part::Text, (text_x + 2, y1), color);
        }
        Kind::KeyField => {
            set_draw_color(g, color);
            draw_sunken_frame(g, x1, y1, x2, y2);
            draw_key_name(g, x1 + 2, y1, g.widget(w, i).value);
        }
        Kind::Slider => {
            draw_sunken_frame(g, x1, y2 - 4, x2, y2);
            let b = g.widget(w, i);
            slider_draw_knob(g, b.positions[b.value] + g[w].x1, y2 - 7);
        }
        Kind::Radio => {
            set_draw_color(g, g.gfxvars.color_text);
            for j in 0..entries(g, w, i) {
                let b = g.widget(w, i);
                let (name, x, y) = (b.names[index(j)], b.positions[j * 2] + g[w].x1, b.positions[j * 2 + 1] + g[w].y1);
                draw_text(g, x + 10, y, name);
                ui_draw_disc(g, x + 5, y + 5, g.dialog.radio_outer_radius, g.gfxvars.color_black);
                ui_draw_disc(g, x + 5, y + 5, g.dialog.radio_inner_radius, g.gfxvars.color_disabled);
            }
            radio_draw_dot(g, w, i, true);
        }
        Kind::ClickArea | Kind::Key => {}
    }
}

/// `radio_draw_dot` (4f19:24a1)
pub fn radio_draw_dot(g: &mut Game, w: DialogId, i: i16, on: bool) {
    let b = g.widget(w, i);
    let (x, y) = (b.positions[b.value * 2] + g[w].x1 + 5, b.positions[b.value * 2 + 1] + g[w].y1 + 5);
    let color = if on { g.gfxvars.color_white } else { g.gfxvars.color_disabled };
    ui_draw_disc(g, x, y, g.dialog.radio_inner_radius, color);
}

/// `label_hotkey` (4f19:2535): the letter after `~` without capital or accent; a space if there is none
#[must_use]
pub fn label_hotkey(g: &Game, label: &[u8]) -> i16 {
    let Some(at) = label.iter().position(|c| *c == b'~') else { return b' '.into() };
    let c = label.get(at + 1).copied().unwrap_or_default();
    g.exe.raw(&at::G_HOTKEY_TABLE)[usize::from(c)].into()
}

/// A new widget at the end of the list. Returns its number.
fn add(g: &mut Game, w: DialogId, widget: Widget) -> i16 {
    let widgets = &mut g.dialog.arena.widgets;
    widgets.push(Some(widget));
    let id = WidgetId(widgets.len() - 1);
    g[w].widgets.push(id);
    g[w].borrowed.push(false);
    count(g, w) - 1
}

/// `dialog_add_label` (4f19:2577)
pub fn dialog_add_label(g: &mut Game, w: DialogId, x: i16, y: i16, text: &[u8], enabled: Option<Enabled>) -> i16 {
    let x2 = text_width(g, text) + x;
    let label = text.to_vec();
    add(g, w, Widget { is_enabled: enabled, x1: x, x2, y1: y, y2: y + 11, label, ..Widget::default() })
}

/// `dialog_add_action_label` (4f19:26c2)
pub fn dialog_add_action_label(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    text: &[u8],
    enabled: Option<Enabled>,
    value: i16,
    on_press: Action,
) -> i16 {
    let i = dialog_add_label(g, w, x, y, text, enabled);
    let hotkey = label_hotkey(g, text);
    let b = g.widget_mut(w, i);
    (b.hotkey, b.value, b.text_x, b.on_press) = (hotkey, value, b.x2, Some(on_press));
    i
}

/// `dialog_add_key` (4f19:2862): a key without a widget. It presses widget `value`, or calls `on_press` if that is
/// negative.
pub fn dialog_add_key(g: &mut Game, w: DialogId, key: i16, enabled: Option<Enabled>, value: i16, on_press: Action) {
    let widget = Widget {
        kind: Kind::Key,
        hotkey: key,
        is_enabled: enabled,
        value,
        x1: 1,
        y1: 1,
        on_press: Some(on_press),
        ..Widget::default()
    };
    add(g, w, widget);
}

/// `dialog_add_click_area` (4f19:298b)
pub fn dialog_add_click_area(g: &mut Game, w: DialogId, x1: i16, y1: i16, x2: i16, y2: i16, on_click: Click) {
    let widget = Widget {
        kind: Kind::ClickArea,
        is_enabled: Some(dialog_ok),
        x1,
        y1,
        x2,
        y2,
        on_click: Some(on_click),
        ..Widget::default()
    };
    add(g, w, widget);
}

/// `dialog_add_button` (4f19:2a9b): `cx` and `cy` -1: as big as the text needs
pub fn dialog_add_button(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    cx: i16,
    cy: i16,
    text: &[u8],
    enabled: Option<Enabled>,
    value: i16,
    on_press: Action,
) -> i16 {
    let y = y - g.gfxvars.box_edge_rows;
    let cx = if cx == -1 { text_width(g, text) + 12 } else { cx };
    let cy = match cy {
        -1 if g.gfxvars.screen_bottom < 300 => 17,
        -1 => 19,
        _ => cy,
    };
    let widget = Widget {
        kind: Kind::Button,
        hotkey: label_hotkey(g, text),
        is_enabled: enabled,
        value,
        x1: x,
        y1: y,
        x2: x + cx - 1,
        y2: y + cy - 1,
        label: text.to_vec(),
        on_press: Some(on_press),
        ..Widget::default()
    };
    add(g, w, widget)
}

/// `dialog_center_widget` (4f19:2c62)
pub fn dialog_center_widget(g: &mut Game, w: DialogId, i: i16) {
    let (d, b) = (&g[w], g.widget(w, i));
    let x = (d.x2 - d.x1 + 1 - (b.x2 - b.x1)) >> 1;
    widget_move_x(g, w, i, x - b.x1);
}

/// The x of the value behind a label
fn after_label(g: &Game, label: &[u8], x: i16) -> i16 {
    text_width(g, label) + x + 10
}

/// `dialog_add_spinner` (4f19:2cd1)
pub fn dialog_add_spinner(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    label: &[u8],
    enabled: Option<Enabled>,
    value: f64,
    low: f64,
    high: f64,
    step: f64,
    decimals: i16,
) -> i16 {
    let text_x = after_label(g, label, x);
    let widest = number_text(g, high, decimals);
    let widget = Widget {
        kind: Kind::Spinner,
        hotkey: label_hotkey(g, label),
        is_enabled: enabled,
        number: value,
        low,
        high,
        step,
        decimals,
        x1: x,
        y1: y,
        x2: text_width(g, &widest) + text_x + 5,
        y2: y + 11,
        text_x,
        label: label.to_vec(),
        ..Widget::default()
    };
    add(g, w, widget)
}

/// `dialog_add_checkbox` (4f19:2f39)
pub fn dialog_add_checkbox(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    label: &[u8],
    enabled: Option<Enabled>,
    value: i16,
) -> i16 {
    let text_x = after_label(g, label, x);
    let widget = Widget {
        kind: Kind::Checkbox,
        hotkey: label_hotkey(g, label),
        is_enabled: enabled,
        value,
        x1: x,
        y1: y,
        x2: text_x + 12,
        y2: y + 11,
        text_x,
        label: label.to_vec(),
        ..Widget::default()
    };
    add(g, w, widget)
}

/// `dialog_add_text_field` (4f19:30be)
pub fn dialog_add_text_field(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    label: &[u8],
    enabled: Option<Enabled>,
    text: &[u8],
    allowed: Option<Allowed>,
    length: i16,
) -> i16 {
    if int(text.len()) > length {
        exit_program(g, 1);
    }
    let text_x = if label.is_empty() { x } else { after_label(g, label, x) };
    let widget = Widget {
        kind: Kind::TextField,
        hotkey: label_hotkey(g, label),
        is_enabled: enabled,
        allowed,
        value: length,
        x1: x,
        y1: y,
        x2: (text_width(g, g.exe.text(&at::LIT_02)) + 1) * length + text_x + 3,
        y2: y + 12,
        text_x,
        label: label.to_vec(),
        text: text.to_vec(),
        ..Widget::default()
    };
    add(g, w, widget)
}

/// `dialog_add_key_field` (4f19:333b)
pub fn dialog_add_key_field(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    enabled: Option<Enabled>,
    key: i16,
    allowed: Option<Allowed>,
) -> i16 {
    let widget = Widget {
        kind: Kind::KeyField,
        is_enabled: enabled,
        allowed,
        value: key,
        x1: x,
        y1: y,
        x2: text_width(g, g.exe.text(&at::LIT_03)) + x + 3,
        y2: y + 12,
        ..Widget::default()
    };
    add(g, w, widget)
}

/// `choice_max_width` (4f19:348c)
#[must_use]
pub fn choice_max_width(g: &Game, names: &[&[u8]]) -> i16 {
    names.iter().map(|n| text_width(g, n)).max().unwrap_or_default()
}

/// `dialog_add_choice` (4f19:34ff): `names` may be longer than `count`, for a value out of the range
pub fn dialog_add_choice(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    label: &[u8],
    enabled: Option<Enabled>,
    value: i16,
    count: i16,
    names: &[&'static [u8]],
) {
    let text_x = after_label(g, label, x);
    let widget = Widget {
        kind: Kind::Choice,
        hotkey: label_hotkey(g, label),
        is_enabled: enabled,
        value,
        high: count.into(),
        names: names.to_vec(),
        x1: x,
        y1: y,
        x2: choice_max_width(g, &names[..index(count)]) + text_x,
        y2: y + 11,
        text_x,
        label: label.to_vec(),
        ..Widget::default()
    };
    add(g, w, widget);
}

/// The widgets of a dialog, for functions that arrange them
fn widgets(g: &Game, w: DialogId) -> impl Iterator<Item = &Widget> {
    g[w].widgets.iter().map(|i| &g[*i])
}

/// `dialog_fit_size` (4f19:36db)
pub fn dialog_fit_size(g: &mut Game, w: DialogId, margin: i16) {
    let (mut right, mut bottom) = (0, 0);
    for b in widgets(g, w).filter(|b| b.kind != Kind::Key) {
        (right, bottom) = (b.x2.max(right), b.y2.max(bottom));
    }
    let w = &mut g[w];
    (w.x2, w.y2) = (w.x1 + right + margin, w.y1 + bottom + margin);
}

/// `dialog_copy_rect` (4f19:3781)
pub fn dialog_copy_rect(g: &mut Game, w: DialogId, src: DialogId) {
    let Dialog { x1, y1, x2, y2, .. } = g[src];
    let w = &mut g[w];
    (w.x1, w.y1, w.x2, w.y2) = (x1, y1, x2, y2);
}

/// `dialog_update_enabled` (4f19:37bc)
pub fn dialog_update_enabled(g: &mut Game, w: DialogId) {
    for i in 0..count(g, w) {
        let on = ask_enabled(g, w, i);
        if g.widget(w, i).enabled != on {
            g.widget_mut(w, i).enabled = on;
            widget_draw(g, w, i);
        }
    }
}

/// The right edge of the widgets of some kinds
pub fn right_edge(g: &Game, w: DialogId, kinds: &[Kind]) -> i16 {
    widgets(g, w).filter(|b| kinds.contains(&b.kind)).fold(0, |right, b| right.max(b.x2))
}

/// `dialog_align_text_fields` (4f19:381d)
pub fn dialog_align_text_fields(g: &mut Game, w: DialogId) {
    let right = right_edge(g, w, &[Kind::TextField]);
    for i in 0..count(g, w) {
        let b = g.widget_mut(w, i);
        if b.kind == Kind::TextField {
            b.x2 = right;
        }
    }
}

/// `dialog_align_right_column` (4f19:38a0)
pub fn dialog_align_right_column(g: &mut Game, w: DialogId) {
    let kinds = [Kind::Checkbox, Kind::TextField];
    let right = right_edge(g, w, &kinds);
    for i in 0..count(g, w) {
        let b = g.widget_mut(w, i);
        if kinds.contains(&b.kind) {
            b.text_x += right - b.x2;
            b.x2 = right;
        }
    }
}

/// `dialog_align_buttons` (4f19:39b5)
pub fn dialog_align_buttons(g: &mut Game, w: DialogId) {
    let right = right_edge(g, w, &[Kind::Button]);
    let width = g[w].x2 - g[w].x1;
    let left = widgets(g, w).filter(|b| b.kind == Kind::Button).fold(width, |left, b| left.min(b.x1));
    for i in 0..count(g, w) {
        let b = g.widget_mut(w, i);
        if b.kind == Kind::Button {
            (b.x1, b.x2) = (left, right);
        }
    }
}

/// `dialog_add_radio` (4f19:3a81): `positions` has x and y of each button
pub fn dialog_add_radio(
    g: &mut Game,
    w: DialogId,
    count: i16,
    positions: &[i16],
    names: &[&'static [u8]],
    enabled: Option<Enabled>,
    value: i16,
) -> i16 {
    if g.gfxvars.screen_bottom < 210 {
        (g.dialog.radio_outer_radius, g.dialog.radio_inner_radius) = (3, 2);
    }
    let names = &names[..index(count)];
    let mut widget = Widget {
        kind: Kind::Radio,
        is_enabled: enabled,
        value,
        high: count.into(),
        hotkeys: Table::from(names.iter().map(|n| label_hotkey(g, n)).collect::<Vec<_>>()),
        positions: Table::from(positions.to_vec()),
        names: names.to_vec(),
        x1: i16::MAX,
        y1: i16::MAX,
        x2: i16::MIN,
        y2: i16::MIN,
        ..Widget::default()
    };
    for (name, [x, y]) in names.iter().zip(positions.as_chunks().0) {
        widget.x1 = widget.x1.min(*x);
        widget.y1 = widget.y1.min(*y);
        widget.x2 = widget.x2.max(after_label(g, name, *x));
        widget.y2 = widget.y2.max(y + 11);
    }
    add(g, w, widget)
}

/// `dialog_center_widget_exact` (4f19:3d91)
pub fn dialog_center_widget_exact(g: &mut Game, w: DialogId, i: i16) {
    let (d, b) = (&g[w], g.widget(w, i));
    let x = (d.x2 - d.x1 - (b.x2 - b.x1)) >> 1;
    widget_move_x(g, w, i, x - b.x1);
}

/// `dialog_add_slider` (4f19:3dfa): `positions` has the x of each stop, then for each stop whether it can be used
pub fn dialog_add_slider(
    g: &mut Game,
    w: DialogId,
    count: i16,
    positions: &[i16],
    y: i16,
    enabled: Option<Enabled>,
    value: i16,
    label: &[u8],
) -> i16 {
    if value < 0 || value >= count {
        debug_printf(g, &format(g.exe.text(&at::LIT_04), &[value.into(), (count - 1).into()]));
    }
    let widget = Widget {
        kind: Kind::Slider,
        hotkey: label_hotkey(g, label),
        is_enabled: enabled,
        value,
        high: count.into(),
        positions: Table::from(positions.to_vec()),
        x1: positions[0] - 5,
        y1: y,
        x2: positions[index(count - 1)] + 5,
        y2: y + 7,
        ..Widget::default()
    };
    add(g, w, widget)
}

/// `slider_animate_knob` (4f19:3fb1)
pub fn slider_animate_knob(g: &mut Game, from: i16, to: i16, y: i16) {
    let step = (to - from).signum();
    let mut x = from;
    while x != to {
        x += step;
        slider_draw_knob(g, x, y);
        slider_erase_knob_edge(g, x - step, y, -step);
    }
}

/// How many stops, names or radio buttons a widget has. C keeps this in `high`, a `double`.
fn entries(g: &Game, w: DialogId, i: i16) -> i16 {
    x87(g.widget(w, i).high).trunc_to_i16()
}

/// `slider_drag` (4f19:3ffd)
pub fn slider_drag(g: &mut Game, w: DialogId, i: i16, x: i16) {
    let (left, _, right, bottom) = widget_rect(g, w, i);
    let (window, y) = (g[w].x1, bottom - 7);
    let b = g.widget(w, i);
    let mut from = b.positions[b.value] + window;
    let mut x = x + window;
    loop {
        x = if left + 3 > x { left + 3 } else { x.min(right - 3) };
        slider_animate_knob(g, from, x, y);
        from = x;
        pointer_track(g);
        if let Some(idle) = g[w].on_idle {
            idle(g);
        }
        let (buttons, px, _) = pointer_get(g);
        if buttons == 0 {
            break;
        }
        x = px;
    }
    from -= window;
    let entries = entries(g, w, i);
    let b = g.widget_mut(w, i);
    let distance = |b: &Widget, j: i16| (b.positions[j] - from).abs();
    let mut best = b.value;
    for j in 0..entries {
        if b.positions[entries + j] == 1 && distance(b, j) < distance(b, best) {
            best = j;
        }
    }
    b.value = best;
    let to = b.positions[best] + window;
    slider_animate_knob(g, window + from, to, y);
    if g.dialog.menu_input_was_mouse {
        pointer_set_pos(g, window + from, y);
    }
}

/// `slider_next_stop` (4f19:42c9): the x of the next stop that can be used
#[must_use]
pub fn slider_next_stop(g: &Game, w: DialogId, i: i16) -> i16 {
    let (b, entries) = (g.widget(w, i), entries(g, w, i));
    let next = |n: i16| if n + 1 >= entries { 0 } else { n + 1 };
    let mut n = next(b.value);
    while b.value != n && b.positions[entries + n] == 0 {
        n = next(n);
    }
    b.positions[n]
}

/// One step of the blinking cursor: dark after the first, bright after `bright`, from the start after `end`.
fn blink(g: &mut Game, phase: &mut i16, bright: i16, end: i16) {
    *phase += 1;
    if *phase == 1 {
        set_vga_color(g, g.gfxvars.color_cursor, 10, 10, 10);
    } else if *phase == bright {
        set_vga_color(g, g.gfxvars.color_cursor, 45, 45, 45);
    } else if *phase >= end {
        *phase = 0;
    }
}

/// `text_field_edit` (4f19:43c2): `None` if the old text stays
pub fn text_field_edit(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    length: i16,
    allowed: Option<Allowed>,
) -> Option<Vec<u8>> {
    let mut n = 0;
    let mut phase = 0;
    let period = if g.gfxvars.use_joystick { 25 } else { 250 };
    let length = index(length.min(99));
    let mut cursor_x = x;
    set_draw_color(g, g.gfxvars.color_text);
    set_vga_color(g, g.gfxvars.color_cursor, 10, 10, 10);
    wait_keys(g);
    // draws the text and returns the place of the cursor
    let draw = |g: &mut Game| {
        let text = g.dialog.text_edit_buffer.clone();
        draw_text(g, x, y, &text);
        text_width(g, &text) + x + 1
    };
    loop {
        g.vline(cursor_x, y + 1, y + 10, g.gfxvars.color_cursor);
        pointer_show(g);
        let key = loop {
            let key = get_key(g);
            if key != 0 {
                break key;
            }
            pointer_update(g);
            let buttons = pointer_get(g).0;
            if buttons != 0 {
                pointer_hide(g);
                g.vline(cursor_x, y + 1, y + 10, g.gfxvars.color_panel);
                if buttons & 2 != 0 {
                    set_draw_color(g, g.gfxvars.color_panel);
                    draw(g);
                    return None;
                }
                return (n > 0).then(|| g.dialog.text_edit_buffer.clone());
            }
            if let Some(idle) = g[w].on_idle {
                idle(g);
            }
            blink(g, &mut phase, period, period * 2);
            if g.game.leave_game != 0 {
                pointer_hide(g);
                return None;
            }
        };
        pointer_hide(g);
        g.vline(cursor_x, y + 1, y + 10, g.gfxvars.color_panel);
        if key == 13 {
            wait_keys(g);
            return (n > 0).then(|| g.dialog.text_edit_buffer.clone());
        }
        if allowed.is_none_or(|f| f(g, key)) {
            if n < length {
                g.dialog.text_edit_buffer.truncate(n);
                g.dialog.text_edit_buffer.push(byte(key));
                n += 1;
                cursor_x = draw(g);
            } else {
                beep(g, 200, 40);
            }
        } else if key == 8 {
            if n > 0 {
                set_draw_color(g, g.gfxvars.color_panel);
                draw(g);
                set_draw_color(g, g.gfxvars.color_text);
                n -= 1;
                g.dialog.text_edit_buffer.truncate(n);
                cursor_x = draw(g);
            }
        } else if key == 27 {
            set_draw_color(g, g.gfxvars.color_panel);
            draw(g); // before the first letter this is the text of the last field
            wait_keys(g);
            return None;
        } else {
            beep(g, 200, 40);
        }
        wait_keys(g);
    }
}

/// `dialog_switch_to` (4f19:466b)
pub fn dialog_switch_to(g: &mut Game, w: DialogId) {
    g.dialog.next_dialog = Some(w);
}

/// `dialog_switch_to_redraw` (4f19:467d)
pub fn dialog_switch_to_redraw(g: &mut Game, w: DialogId) {
    g.dialog.next_dialog = Some(w);
    g.dialog.next_dialog_redraw = true;
}

/// `dialog_borrow_widget` (4f19:4695): it must have the same number in both dialogs
pub fn dialog_borrow_widget(g: &mut Game, w: DialogId, src: DialogId, i: i16) {
    if count(g, w) != i {
        exit_program(g, 1);
    }
    let widget = g[src].widgets[i];
    g[w].widgets.push(widget);
    g[w].borrowed.push(true);
}

/// `widget_move_x` (4f19:46f1)
pub fn widget_move_x(g: &mut Game, w: DialogId, i: i16, d: i16) {
    let entries = entries(g, w, i);
    let b = g.widget_mut(w, i);
    if b.kind == Kind::Key {
        return;
    }
    b.x1 += d;
    b.x2 += d;
    b.text_x += d;
    if b.kind == Kind::Slider || b.kind == Kind::Radio {
        let step = if b.kind == Kind::Slider { 1 } else { 2 };
        for j in 0..entries {
            b.positions[j * step] += d;
        }
    }
}

/// `dialog_spread_widgets` (4f19:4808)
pub fn dialog_spread_widgets(g: &mut Game, w: DialogId, list: &[i16]) {
    let width = |g: &Game, i: i16| g.widget(w, i).x2 - g.widget(w, i).x1;
    let free = list.iter().fold(g[w].x2 - g[w].x1, |d, i| d - width(g, *i));
    let gaps = int(list.len()) + 1;
    let gap = free / gaps;
    let mut x = gap + ((free - gaps * gap) >> 1);
    for &i in list {
        widget_move_x(g, w, i, x - g.widget(w, i).x1);
        x += width(g, i) + gap;
    }
}

/// `radio_option_at` (4f19:490e): the hotkey of the button at this place, or -1
#[must_use]
pub fn radio_option_at(g: &Game, w: DialogId, i: i16, x: i16, y: i16) -> i16 {
    let b = g.widget(w, i);
    let mut options = b.names.iter().zip(b.positions.as_chunks().0).zip(b.hotkeys.iter());
    let hit = options.find(|((name, [left, top]), _)| {
        (*left..=after_label(g, name, *left)).contains(&x) && (*top..=top + 11).contains(&y)
    });
    hit.map_or(-1, |(_, hotkey)| *hotkey)
}

/// `radio_find_hotkey` (4f19:4a2a): the old value if no button has this key
#[must_use]
pub fn radio_find_hotkey(g: &Game, w: DialogId, i: i16, key: i16) -> i16 {
    let b = g.widget(w, i);
    b.hotkeys.iter().position(|k| *k == key).map_or(b.value, int)
}

/// `draw_box`, an inline function: a frame in the drawing colour
fn draw_box(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let color = g.gfxvars.draw_color;
    g.hline(x1, x2, y1, color);
    g.vline(x1, y1, y2, color);
    g.hline(x1, x2, y2, color);
    g.vline(x2, y1, y2, color);
}

/// `drag_outline_draw` (4f19:4a99)
pub fn drag_outline_draw(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    let edges = [(x1, y1, x1 + 1, y2), (x2 - 1, y1, x2, y2), (x1, y1, x2, y1 + 1), (x1, y2 - 1, x2, y2)];
    g.dialog.drag_saved = edges.map(|(x1, y1, x2, y2)| Some(save_screen_area(g, x1, y1, x2, y2)));
    draw_box(g, x1, y1, x2, y2);
    draw_box(g, x1 + 1, y1 + 1, x2 - 1, y2 - 1);
}

/// `drag_outline_erase` (4f19:4bdb)
pub fn drag_outline_erase(g: &mut Game) {
    for area in std::mem::take(&mut g.dialog.drag_saved).into_iter().flatten() {
        restore_screen_area(g, area);
    }
}

/// `dialog_drag` (4f19:4c20): the player moves the window as long as a button is down
pub fn dialog_drag(g: &mut Game, w: DialogId) {
    let Dialog { x1: mut x, y1: mut y, x2, y2, f0c, .. } = g[w];
    if f0c {
        return;
    }
    set_draw_color(g, g.gfxvars.color_white);
    let (dx, dy) = (x2 - x, y2 - y);
    pointer_hide(g);
    dialog_restore_background(g, w);
    drag_outline_draw(g, x, y, x + dx, y + dy);
    loop {
        let (buttons, new_x, new_y) = pointer_get(g);
        if buttons == 0 {
            break;
        }
        pointer_track(g);
        let new_x = new_x.max(0).min(g.gfxvars.screen_right - dx);
        let new_y = new_y.max(0).min(g.gfxvars.screen_bottom - dy);
        if (new_x, new_y) != (x, y) {
            drag_outline_erase(g);
            drag_outline_draw(g, new_x, new_y, new_x + dx, new_y + dy);
            (x, y) = (new_x, new_y);
        }
    }
    drag_outline_erase(g);
    let d = &mut g[w];
    (d.x1, d.y1, d.x2, d.y2) = (x, y, x + dx, y + dy);
    dialog_open(g, w);
    wait_keys(g);
    pointer_show(g);
}

/// `dialog_push_key` (4f19:4d6a)
pub fn dialog_push_key(g: &mut Game, key: i16) {
    g.dialog.dialog_pushed_key = key;
}

/// `draw_key_name` (4f19:4d75): a picture for keys without a letter
pub fn draw_key_name(g: &mut Game, x: i16, y: i16, key: i16) {
    let color = g.gfxvars.color_text;
    match key {
        0 => {}
        // left
        0x4b => {
            g.hline(x, x + 5, y + 5, color);
            pixels(g, x, y, color, &[(1, 6), (1, 4)]);
        }
        // right
        0x4d => {
            g.hline(x, x + 5, y + 5, color);
            pixels(g, x, y, color, &[(4, 6), (4, 4)]);
        }
        // tab
        0x0f => {
            g.hline(x, x + 5, y + 5, color);
            pixels(g, x, y, color, &[(4, 6), (4, 4), (0, 6), (0, 4)]);
        }
        // up
        0x48 => {
            g.vline(x + 2, y + 2, y + 7, color);
            pixels(g, x, y, color, &[(1, 3), (3, 3)]);
        }
        // down
        0x50 => {
            g.vline(x + 2, y + 2, y + 7, color);
            pixels(g, x, y, color, &[(1, 6), (3, 6)]);
        }
        // enter
        0x1c => {
            g.hline(x, x + 4, y + 5, color);
            g.vline(x + 4, y + 5, y + 8, color);
            pixels(g, x, y, color, &[(3, 7), (5, 7)]);
        }
        _ => match scancode_to_char(g, key, 0) {
            0 => {
                g.hline(x + 1, x + 3, y + 4, color);
                g.hline(x + 1, x + 3, y + 6, color);
                pixels(g, x, y, color, &[(1, 5), (3, 5)]);
            }
            c => draw_text(g, x, y, &[byte(c)]),
        },
    }
}

/// `key_field_read` (4f19:4fcb): the scan code, or -1 after a click
pub fn key_field_read(g: &mut Game, w: DialogId, i: i16) -> i16 {
    let mut phase = 0;
    set_vga_color(g, g.gfxvars.color_cursor, 10, 10, 10);
    wait_release(g);
    let (x1, y1, x2, y2) = widget_rect(g, w, i);
    g.fill_rect(x1 + 1, y1 + 1, x2 - 1, y2 - 1, g.gfxvars.color_cursor);
    pointer_show(g);
    let code = loop {
        pointer_update(g);
        if pointer_get(g).0 != 0 {
            break -1;
        }
        if let Some(idle) = g[w].on_idle {
            idle(g);
        }
        blink(g, &mut phase, 250, 499);
        let key = match g.dialog.raw_key_fn {
            Some(raw) => Some(raw(g)).filter(|k| *k < 128).unwrap_or_default(),
            None => {
                let key = get_key(g);
                key_to_scancode(g, key)
            }
        };
        if key != 0 {
            if g.widget(w, i).allowed.is_none_or(|f| f(g, key)) {
                break key;
            }
            beep(g, 200, 40);
            wait_keys(g);
        }
    };
    pointer_hide(g);
    g.fill_rect(x1 + 1, y1 + 1, x2 - 1, y2 - 1, g.gfxvars.color_panel);
    code
}

/// `dialog_dim_others` (4f19:5260): buttons and spinners grey, while a submenu is open, and back
pub fn dialog_dim_others(g: &mut Game, w: DialogId, button: i16, dim: bool) {
    let c = &g.gfxvars;
    let (panel, text, light, grey) = (c.color_panel, c.color_text, c.color_light_edge, c.color_disabled);
    for i in 0..count(g, w) {
        if button == i || !g.widget(w, i).enabled {
            continue;
        }
        let (x, y, ..) = widget_rect(g, w, i);
        if g.widget(w, i).kind == Kind::Button {
            let y = y + g.gfxvars.box_edge_rows;
            let steps = if dim { [(5, panel), (6, light), (5, grey)] } else { [(6, panel), (5, panel), (5, text)] };
            for (dx, color) in steps {
                draw_part(g, w, i, Part::Label, (x + dx, y), color);
            }
        } else if g.widget(w, i).kind == Kind::Spinner {
            draw_part(g, w, i, Part::Label, (x + 8, y), if dim { grey } else { text });
        }
    }
}

/// `slider_draw_knob` (4f19:5524)
pub fn slider_draw_knob(g: &mut Game, x: i16, y: i16) {
    let c = &g.gfxvars;
    let (panel, white, shadow, dark) = (c.color_panel, c.color_white, c.color_shadow_edge, c.color_dark_edge);
    g.put_pixel(x, y + 1, panel);
    for dy in 2..8 {
        pixels(g, x, y + dy, panel, &[(-1, 0), (0, 0), (1, 0)]);
    }
    pixels(g, x, y, white, &[(0, 0), (-1, 1), (-2, 2), (-2, 3), (-2, 4), (-2, 5), (-2, 6), (-2, 7), (-2, 8)]);
    pixels(g, x, y, shadow, &[(-1, 8), (0, 8), (1, 8), (2, 8)]);
    pixels(g, x, y, dark, &[(1, 1), (2, 2), (2, 3), (2, 4), (2, 5), (2, 6), (2, 7)]);
    set_draw_color(g, dark);
}

/// `slider_erase_knob_edge` (4f19:5824)
pub fn slider_erase_knob_edge(g: &mut Game, x: i16, y: i16, step: i16) {
    let c = &g.gfxvars;
    let (panel, light, shadow) = (c.color_panel, c.color_light_edge, c.color_shadow_edge);
    let edge = step * 2;
    pixels(g, x, y, panel, &[(0, 0), (step, 1), (edge, 2), (edge, 4), (edge, 5), (edge, 6), (edge, 8)]);
    g.put_pixel(x + edge, y + 7, light);
    set_draw_color(g, shadow);
    g.put_pixel(x + edge, y + 3, shadow);
}

/// `spinner_step` (4f19:58e6): `dir` 1 = up
pub fn spinner_step(g: &mut Game, w: DialogId, i: i16, dir: i16) {
    step_value(g, w, i, if dir == 1 { Dir::Up } else { Dir::Down });
    widget_draw(g, w, i);
}

/// `dialog_close_action` (4f19:5c8d)
pub fn dialog_close_action(_: &mut Game, _: DialogId, _: i16) -> Outcome {
    Outcome::Close
}

/// `menu_get_key_dos` (4f19:5c97), until `kb_install` puts `kb_poll_ascii` in its place
pub fn menu_get_key_dos(g: &mut Game) -> i16 {
    g.spend(Work::PollKey);
    match g.machine.bios.getch() {
        Some(0) => 0x100 + i16::from(g.machine.bios.getch().unwrap_or_default()),
        Some(c) => c.into(),
        None => 0,
    }
}

/// `bios_shift_flags` (4f19:5cc4)
#[must_use]
pub fn bios_shift_flags(g: &Game) -> i16 {
    g.machine.bios.shift.into()
}
