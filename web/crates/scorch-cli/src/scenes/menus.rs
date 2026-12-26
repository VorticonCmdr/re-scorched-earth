//! Functions of `tools/scenes/menus.py`.

use super::{Arg, Res, arg, calls};
use scorch_core::dialog::{self as d, Action, Allowed, Click, DialogId, Enabled, Kind, Outcome};
use scorch_core::state::Game;
use scorch_core::{filedlg, itemdesc, mainmenu, settings, sysmenu, updatewin};
use std::fmt::Write;

// Callbacks of the scenes. `setup_idle_count` counts, because nobody else uses it.

fn step(g: &mut Game) {
    g.playersetup.setup_idle_count = g.playersetup.setup_idle_count.wrapping_add(1);
}

fn enabled(name: &str) -> Option<Enabled> {
    Some(match name {
        "dialog_ok" => d::dialog_ok,
        "never" => |_| false,
        "odd" => |g| g.playersetup.setup_idle_count & 1 != 0,
        "until" => |g| {
            step(g);
            g.playersetup.setup_idle_count > 300
        },
        _ => panic!("no function {name}"),
    })
}

fn action(name: &str) -> Action {
    match name {
        "dialog_close_action" => d::dialog_close_action,
        "step" => |g, _, _| {
            step(g);
            Outcome::Stay
        },
        "stay" => |_, _, _| Outcome::Stay,
        "as_is" => |_, _, _| Outcome::CloseAsIs,
        "switch" => |g, w, i| {
            let next = usize::try_from(g.widget(w, i).value).unwrap_or_default();
            d::dialog_switch_to(g, DialogId::new(next));
            Outcome::Stay
        },
        "switch_redraw" => |g, w, i| {
            let next = usize::try_from(g.widget(w, i).value).unwrap_or_default();
            d::dialog_switch_to_redraw(g, DialogId::new(next));
            Outcome::Stay
        },
        _ => panic!("no function {name}"),
    }
}

fn click(name: &str) -> Click {
    assert_eq!(name, "click");
    |g, _, x, y| {
        g.playersetup.setup_idle_count = x.wrapping_mul(100).wrapping_add(y);
        if y > 60 { Outcome::Close } else { Outcome::Stay }
    }
}

fn allowed(name: &str) -> Option<Allowed> {
    Some(match name {
        "printable" => |_, key| (32..127).contains(&key),
        "not_escape" => |_, key| key != 1,
        _ => panic!("no function {name}"),
    })
}

calls! { g;
    "dialog_create" (x1: Int, y1: Int, x2: Int, y2: Int) => { d::dialog_create(g, x1, y1, x2, y2); };
    "dialog_center" (w: Dialog, x1: Int, y1: Int, x2: Int, y2: Int) => d::dialog_center(g, w, x1, y1, x2, y2);
    "dialog_destroy" (w: Dialog) => d::dialog_destroy(g, w);
    "dialog_restore_background" (w: Dialog) => d::dialog_restore_background(g, w);
    "dialog_reopen" (w: Dialog) => d::dialog_reopen(g, w);
    "dialog_redraw_parts" (w: Dialog, parts: Int) => d::dialog_redraw_parts(g, w, parts);
    "dialog_run" (w: Dialog, mode: Int) => d::dialog_run(g, w, mode == 1);
    "dialog_open" (w: Dialog) => d::dialog_open(g, w);
    "draw_check_mark" (x: Int, y: Int, c: Int) => d::draw_check_mark(g, x, y, c);
    "radio_draw_dot" (w: Dialog, i: Int, on: Int) => d::radio_draw_dot(g, w, i, on != 0);
    "label_hotkey" (label: Text) => d::label_hotkey(g, &label);
    "dialog_add_label" (w: Dialog, x: Int, y: Int, text: Text, on: Function) =>
        d::dialog_add_label(g, w, x, y, &text, enabled(&on));
    "dialog_add_action_label" (w: Dialog, x: Int, y: Int, text: Text, on: Function, value: Int, press: Function) =>
        d::dialog_add_action_label(g, w, x, y, &text, enabled(&on), value, action(&press));
    "dialog_add_key" (w: Dialog, key: Int, on: Function, value: Int, press: Function) =>
        d::dialog_add_key(g, w, key, enabled(&on), value, action(&press));
    "dialog_add_click_area" (w: Dialog, x1: Int, y1: Int, x2: Int, y2: Int, f: Function) =>
        d::dialog_add_click_area(g, w, x1, y1, x2, y2, click(&f));
    "dialog_add_button" (w: Dialog, x: Int, y: Int, cx: Int, cy: Int, text: Text, on: Function, value: Int, press: Function) =>
        d::dialog_add_button(g, w, x, y, cx, cy, &text, enabled(&on), value, action(&press));
    "dialog_add_spinner" (w: Dialog, x: Int, y: Int, label: Text, on: Function, value: Double, low: Double, high: Double,
        step: Double, decimals: Int) =>
        d::dialog_add_spinner(g, w, x, y, &label, enabled(&on), value, low, high, step, decimals);
    "dialog_add_checkbox" (w: Dialog, x: Int, y: Int, label: Text, on: Function, value: Int) =>
        d::dialog_add_checkbox(g, w, x, y, &label, enabled(&on), value);
    "dialog_add_text_field" (w: Dialog, x: Int, y: Int, label: Text, on: Function, text: Text, f: Function, length: Int) =>
        d::dialog_add_text_field(g, w, x, y, &label, enabled(&on), &text, allowed(&f), length);
    "dialog_add_key_field" (w: Dialog, x: Int, y: Int, on: Function, key: Int, f: Function) =>
        d::dialog_add_key_field(g, w, x, y, enabled(&on), key, allowed(&f));
    "dialog_add_choice" (w: Dialog, x: Int, y: Int, label: Text, on: Function, value: Int, count: Int, names: Texts) =>
        d::dialog_add_choice(g, w, x, y, &label, enabled(&on), value, count, &names);
    "dialog_add_slider" (w: Dialog, count: Int, positions: Ints, y: Int, on: Function, value: Int, label: Text) =>
        d::dialog_add_slider(g, w, count, &positions, y, enabled(&on), value, &label);
    "dialog_add_radio" (w: Dialog, count: Int, positions: Ints, names: Texts, on: Function, value: Int) =>
        d::dialog_add_radio(g, w, count, &positions, &names, enabled(&on), value);
    "dialog_center_widget" (w: Dialog, i: Int) => d::dialog_center_widget(g, w, i);
    "dialog_center_widget_exact" (w: Dialog, i: Int) => d::dialog_center_widget_exact(g, w, i);
    "dialog_fit_size" (w: Dialog, margin: Int) => d::dialog_fit_size(g, w, margin);
    "dialog_copy_rect" (w: Dialog, src: Dialog) => d::dialog_copy_rect(g, w, src);
    "dialog_update_enabled" (w: Dialog) => d::dialog_update_enabled(g, w);
    "dialog_align_text_fields" (w: Dialog) => d::dialog_align_text_fields(g, w);
    "dialog_align_right_column" (w: Dialog) => d::dialog_align_right_column(g, w);
    "dialog_align_buttons" (w: Dialog) => d::dialog_align_buttons(g, w);
    "dialog_borrow_widget" (w: Dialog, src: Dialog, i: Int) => d::dialog_borrow_widget(g, w, src, i);
    "widget_move_x" (w: Dialog, i: Int, by: Int) => d::widget_move_x(g, w, i, by);
    "dialog_spread_widgets" (w: Dialog, list: Ints, _count: Int) => d::dialog_spread_widgets(g, w, &list);
    "slider_animate_knob" (from: Int, to: Int, y: Int) => d::slider_animate_knob(g, from, to, y);
    "slider_next_stop" (w: Dialog, i: Int) => d::slider_next_stop(g, w, i);
    "slider_draw_knob" (x: Int, y: Int) => d::slider_draw_knob(g, x, y);
    "slider_erase_knob_edge" (x: Int, y: Int, step: Int) => d::slider_erase_knob_edge(g, x, y, step);
    "radio_option_at" (w: Dialog, i: Int, x: Int, y: Int) => d::radio_option_at(g, w, i, x, y);
    "radio_find_hotkey" (w: Dialog, i: Int, key: Int) => d::radio_find_hotkey(g, w, i, key);
    "drag_outline_draw" (x1: Int, y1: Int, x2: Int, y2: Int) => d::drag_outline_draw(g, x1, y1, x2, y2);
    "drag_outline_erase" () => d::drag_outline_erase(g);
    "dialog_push_key" (key: Int) => d::dialog_push_key(g, key);
    "draw_key_name" (x: Int, y: Int, key: Int) => d::draw_key_name(g, x, y, key);
    "dialog_dim_others" (w: Dialog, i: Int, dim: Int) => d::dialog_dim_others(g, w, i, dim != 0);
    "show_item_description" (ctx: Text, item: Int) => itemdesc::show_item_description(g, &ctx, item);
    "show_no_kibitzing" () => updatewin::show_no_kibitzing(g);
    "show_update" (in_shop: Int) => updatewin::show_update(g, in_shop != 0);
    "ask_yes_no" (question: Text) => sysmenu::ask_yes_no(g, &question);
    "show_error_message" (text: Text) => filedlg::show_error_message(g, &text);
    "ask_file_name" (title: Text, button: Text) =>
        // the address of g_file_name, or 0
        filedlg::ask_file_name(g, &title, &button).map_or(0, |_| -0x13a6);
    "save_game" () => filedlg::save_game(g);
    "load_game" () => filedlg::load_game(g);
    "system_menu" () => sysmenu::system_menu(g);
    "is_filename_char" (key: Int) => mainmenu::is_filename_char(g, key);
    "run_settings_submenu" (w: Dialog, i: Int) => { mainmenu::run_settings_submenu(g, w, i); };
    "run_main_menu" () => mainmenu::run_main_menu(g);
    "load_config" (file: Text, graphics: Int) => settings::load_config(g, &file, graphics != 0);
    "save_config" () => settings::save_config(g);
    "spinner_step" (w: Dialog, i: Int, dir: Int) => d::spinner_step(g, w, i, dir);
}

pub const CHECKS: &[&str] = &["dialog", "option"];

/// Checks that are not a call with a simple result. Returns what is different.
pub fn check(g: &mut Game, words: &[&str], right: &str) -> Res<Option<String>> {
    match words {
        ["dialog", w] => {
            let Arg::Dialog(w) = arg(w)? else { return Err("a dialog is expected".into()) };
            let ours = numbers(g, w)?;
            Ok((ours != right).then_some(ours))
        }
        ["option", w, name, value] => {
            let Arg::Dialog(w) = arg(w)? else { return Err("a dialog is expected".into()) };
            match *name {
                "f0a" => g[w].f0a = *value != "0",
                "f0c" => g[w].f0c = *value != "0",
                "f0e" => g[w].f0e = *value != "0",
                "on_draw" => g[w].on_draw = Some(|g, _| step(g)),
                "after_action" if *value == "stay" => g[w].after_action = Some(|_, _| Outcome::Stay),
                "after_action" => g[w].after_action = Some(|_, _| Outcome::CloseAsIs),
                "on_idle" => g[w].on_idle = enabled(value),
                _ => return Err("unknown option".into()),
            }
            Ok(None)
        }
        _ => Err(format!("unknown line: {}", words.join(" ")).into()),
    }
}

/// The numbers of a dialog and its widgets, as `dialog` in `menus.py` writes them
fn numbers(g: &Game, w: DialogId) -> Res<String> {
    use Kind::{Button, Checkbox, Choice, ClickArea, Key, KeyField, Label, Radio, Slider, Spinner, TextField};
    let kinds = [Label, Button, Spinner, Choice, TextField, Checkbox, Slider, ClickArea, Radio, Key, KeyField];
    let q = &g[w];
    let (a, c, e) = (i16::from(q.f0a), i16::from(q.f0c), i16::from(q.f0e));
    let mut out = format!("{} {} {} {} {} {a} {c} {e}", q.x1, q.y1, q.x2, q.y2, q.widgets.len());
    for i in q.widgets.iter() {
        let b = &g[*i];
        let kind = b.kind;
        write!(
            out,
            " / {} {} {} {} {} {}",
            kinds.iter().position(|k| *k == kind).unwrap_or_default(),
            b.hotkey,
            b.x1,
            b.y1,
            b.x2,
            b.y2
        )?;
        if !matches!(kind, Label | Spinner | ClickArea) {
            write!(out, " v{}", b.value)?;
        }
        if matches!(kind, Spinner | Choice | TextField | Checkbox) {
            write!(out, " t{}", b.text_x)?;
        }
        match kind {
            Spinner => write!(out, " n{:016x}", b.number.to_bits())?,
            TextField => {
                out += " $";
                b.text.iter().try_for_each(|c| write!(out, "{c:02x}"))?;
            }
            Slider | Radio => {
                let list: Vec<String> = b.positions.iter().map(ToString::to_string).collect();
                write!(out, " {}", list.join(","))?;
            }
            Label | Button | Choice | Checkbox | ClickArea | Key | KeyField => {}
        }
    }
    Ok(out)
}
