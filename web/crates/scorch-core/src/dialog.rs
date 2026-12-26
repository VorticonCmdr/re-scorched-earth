//! `dialog.cpp`.

#![expect(unused_variables, reason = "not ported yet")]

use crate::exe::Exe;
use crate::exe::addresses::dialog as at;
use crate::platform::vga::Image;
use crate::savearea::SaveArea;
use crate::state::Game;
use crate::table::Table;

/// A window in `g.dialog.dialogs` (C: a `Dialog *`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct DialogId(usize);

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
    pub menu_get_key: Option<fn(&mut Game) -> u8>,
    pub menu_input_was_mouse: bool,
    pub raw_key_fn: Option<fn(&mut Game) -> i16>,
    pub menu_text_buffer: Vec<u8>,
    pub text_edit_buffer: Vec<u8>,
    pub drag_saved: [Option<Image>; 4],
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
            menu_get_key: None,
            menu_input_was_mouse: false,
            raw_key_fn: None,
            menu_text_buffer: Vec::new(),
            text_edit_buffer: Vec::new(),
            drag_saved: [const { None }; 4],
        }
    }
}

/// `menu_fatal_error` (4f19:000c)
pub fn menu_fatal_error(g: &mut Game, fmt: &[u8]) {
    todo!()
}

/// `spinner_format_value` (4f19:004c)
pub fn spinner_format_value(g: &mut Game, w: DialogId, i: i16) -> Vec<u8> {
    todo!()
}

/// `dialog_create` (4f19:00e2)
pub fn dialog_create(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) -> DialogId {
    todo!()
}

/// `dialog_center` (4f19:019c)
pub fn dialog_center(g: &mut Game, w: DialogId, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `dialog_destroy` (4f19:024c)
pub fn dialog_destroy(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_restore_background` (4f19:033b)
pub fn dialog_restore_background(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_reopen` (4f19:036f)
pub fn dialog_reopen(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_redraw_parts` (4f19:039f)
pub fn dialog_redraw_parts(g: &mut Game, w: DialogId, parts: i16) {
    todo!()
}

/// `dialog_run` (4f19:045d)
pub fn dialog_run(g: &mut Game, w: DialogId, mode: bool) {
    todo!()
}

/// `dialog_ok` (4f19:17d0)
pub fn dialog_ok(g: &mut Game) -> bool {
    todo!()
}

/// `dialog_open` (4f19:17da)
pub fn dialog_open(g: &mut Game, w: DialogId) {
    todo!()
}

/// `draw_check_mark` (4f19:18c5)
pub fn draw_check_mark(g: &mut Game, x: i16, y: i16, color: i16) {
    todo!()
}

/// `widget_draw` (4f19:1951)
pub fn widget_draw(g: &mut Game, w: DialogId, i: i16) {
    todo!()
}

/// `radio_draw_dot` (4f19:24a1)
pub fn radio_draw_dot(g: &mut Game, w: DialogId, i: i16, on: bool) {
    todo!()
}

/// `label_hotkey` (4f19:2535)
pub fn label_hotkey(g: &mut Game, label: &[u8]) -> i16 {
    todo!()
}

/// `dialog_add_label` (4f19:2577)
pub fn dialog_add_label(g: &mut Game, w: DialogId, x: i16, y: i16, text: &[u8], enabled: Option<Enabled>) -> i16 {
    todo!()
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
    todo!()
}

/// `dialog_add_key` (4f19:2862)
pub fn dialog_add_key(g: &mut Game, w: DialogId, key: i16, enabled: Option<Enabled>, value: i16, on_press: Action) {
    todo!()
}

/// `dialog_add_click_area` (4f19:298b)
pub fn dialog_add_click_area(g: &mut Game, w: DialogId, x1: i16, y1: i16, x2: i16, y2: i16, on_click: Click) {
    todo!()
}

/// `dialog_add_button` (4f19:2a9b)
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
    todo!()
}

/// `dialog_center_widget` (4f19:2c62)
pub fn dialog_center_widget(g: &mut Game, w: DialogId, i: i16) {
    todo!()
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
    todo!()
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
    todo!()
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
    todo!()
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
    todo!()
}

/// `choice_max_width` (4f19:348c)
pub fn choice_max_width(g: &mut Game, w: DialogId, i: i16) -> i16 {
    todo!()
}

/// `dialog_add_choice` (4f19:34ff)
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
    todo!()
}

/// `dialog_fit_size` (4f19:36db)
pub fn dialog_fit_size(g: &mut Game, w: DialogId, margin: i16) {
    todo!()
}

/// `dialog_copy_rect` (4f19:3781)
pub fn dialog_copy_rect(g: &mut Game, w: DialogId, src: DialogId) {
    todo!()
}

/// `dialog_update_enabled` (4f19:37bc)
pub fn dialog_update_enabled(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_align_text_fields` (4f19:381d)
pub fn dialog_align_text_fields(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_align_right_column` (4f19:38a0)
pub fn dialog_align_right_column(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_align_buttons` (4f19:39b5)
pub fn dialog_align_buttons(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_add_radio` (4f19:3a81)
pub fn dialog_add_radio(
    g: &mut Game,
    w: DialogId,
    count: i16,
    positions: &[i16],
    names: &[&'static [u8]],
    enabled: Option<Enabled>,
    value: i16,
) -> i16 {
    todo!()
}

/// `dialog_center_widget_exact` (4f19:3d91)
pub fn dialog_center_widget_exact(g: &mut Game, w: DialogId, i: i16) {
    todo!()
}

/// `dialog_add_slider` (4f19:3dfa)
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
    todo!()
}

/// `slider_animate_knob` (4f19:3fb1)
pub fn slider_animate_knob(g: &mut Game, from: i16, to: i16, y: i16) {
    todo!()
}

/// `slider_drag` (4f19:3ffd)
pub fn slider_drag(g: &mut Game, w: DialogId, i: i16, x: i16) {
    todo!()
}

/// `slider_next_stop` (4f19:42c9)
pub fn slider_next_stop(g: &mut Game, w: DialogId, i: i16) -> i16 {
    todo!()
}

/// `text_field_edit` (4f19:43c2)
pub fn text_field_edit(
    g: &mut Game,
    w: DialogId,
    x: i16,
    y: i16,
    length: i16,
    allowed: Option<Allowed>,
) -> Option<Vec<u8>> {
    todo!()
}

/// `dialog_switch_to` (4f19:466b)
pub fn dialog_switch_to(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_switch_to_redraw` (4f19:467d)
pub fn dialog_switch_to_redraw(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_borrow_widget` (4f19:4695)
pub fn dialog_borrow_widget(g: &mut Game, w: DialogId, src: DialogId, i: i16) {
    todo!()
}

/// `widget_move_x` (4f19:46f1)
pub fn widget_move_x(g: &mut Game, w: DialogId, i: i16, d: i16) {
    todo!()
}

/// `dialog_spread_widgets` (4f19:4808)
pub fn dialog_spread_widgets(g: &mut Game, w: DialogId, list: &[i16]) {
    todo!()
}

/// `radio_option_at` (4f19:490e)
pub fn radio_option_at(g: &mut Game, w: DialogId, i: i16, x: i16, y: i16) -> i16 {
    todo!()
}

/// `radio_find_hotkey` (4f19:4a2a)
pub fn radio_find_hotkey(g: &mut Game, w: DialogId, i: i16, key: i16) -> i16 {
    todo!()
}

/// `draw_box` (4f19:4a2a)
pub fn draw_box(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `drag_outline_draw` (4f19:4a99)
pub fn drag_outline_draw(g: &mut Game, x1: i16, y1: i16, x2: i16, y2: i16) {
    todo!()
}

/// `drag_outline_erase` (4f19:4bdb)
pub fn drag_outline_erase(g: &mut Game) {
    todo!()
}

/// `dialog_drag` (4f19:4c20)
pub fn dialog_drag(g: &mut Game, w: DialogId) {
    todo!()
}

/// `dialog_push_key` (4f19:4d6a)
pub fn dialog_push_key(g: &mut Game, key: i16) {
    todo!()
}

/// `draw_key_name` (4f19:4d75)
pub fn draw_key_name(g: &mut Game, x: i16, y: i16, key: i16) {
    todo!()
}

/// `key_field_read` (4f19:4fcb)
pub fn key_field_read(g: &mut Game, w: DialogId, i: i16) -> i16 {
    todo!()
}

/// `dialog_dim_others` (4f19:5260)
pub fn dialog_dim_others(g: &mut Game, w: DialogId, button: i16, dim: bool) {
    todo!()
}

/// `slider_draw_knob` (4f19:5524)
pub fn slider_draw_knob(g: &mut Game, x: i16, y: i16) {
    todo!()
}

/// `slider_erase_knob_edge` (4f19:5824)
pub fn slider_erase_knob_edge(g: &mut Game, x: i16, y: i16, step: i16) {
    todo!()
}

/// `spinner_step` (4f19:58e6)
pub fn spinner_step(g: &mut Game, w: DialogId, i: i16, dir: i16) {
    todo!()
}

/// `dialog_close_action` (4f19:5c8d)
pub fn dialog_close_action(g: &mut Game, w: DialogId, i: i16) -> Outcome {
    todo!()
}

/// `menu_get_key_dos` (4f19:5c97)
pub fn menu_get_key_dos(g: &mut Game) -> i16 {
    todo!()
}

/// `bios_shift_flags` (4f19:5cc4)
pub fn bios_shift_flags(g: &mut Game) -> i16 {
    todo!()
}
