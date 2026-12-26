"""Menus: the dialogs and everything that is made of them."""
import struct

from oracle_scenes import D, F, Ints, Texts, W, at, scene, signed

ESC, ENTER, TAB, LEFT, RIGHT, UP, DOWN, SPACE, BACK, ALT, SHIFT = 1, 0x1C, 0x0F, 0x4B, 0x4D, 0x48, 0x50, 0x39, 0x0E, 0x38, 0x2A
LETTERS = {c: 0x10 + i for i, c in enumerate("qwertyuiop[]")} | {c: 0x1E + i for i, c in enumerate("asdfghjkl;'`")} \
    | {c: 0x2C + i for i, c in enumerate("zxcvbnm,./")} | {c: 2 + i for i, c in enumerate("1234567890-=")} | {" ": SPACE}
COUNTER = 0x5008                                                # g_setup_idle_count: only player_setup_run uses it


def scans(text):
    return [LETTERS[c] for c in text]


def pointer_on(s):
    s.set(g_pointer_shape_id=-1, g_pointer_show_count=0, g_use_mouse=1, g_pointer_on=1)
    s.call("pointer_set_shape", 0); s.call("pointer_set_pos", 300, 440)


def callbacks(s):
    """functions with the same names are in scenes/menus.rs"""
    s.set(g_kb_mode=1)                                          # as run_main_menu: keys come from the queue
    def add(n):
        def f(m):
            m.set(COUNTER, signed((m.g(COUNTER) + n) & 0xFFFF)); return 0
        return f
    def switch(redraw):
        def f(m):                                               # to the dialog whose number is the value of the widget
            a, i = m.args("Ih"); w = m.far(struct.unpack("<I", m.rd(m.far(a) + 0x20 + 4 * i, 4))[0])
            m.set(at("g_next_dialog"), s.dialogs[struct.unpack("<h", m.rd(w + 0xE, 2))[0]], f="<I")
            if redraw:
                m.set(at("g_next_dialog_redraw"), 1)
            return 0
        return f
    s.function("never", lambda m: 0)
    s.function("odd", lambda m: m.g(COUNTER) & 1)
    s.function("step", add(1))
    s.function("stay", lambda m: 0)
    s.function("as_is", lambda m: 2)
    s.function("switch", switch(0)); s.function("switch_redraw", switch(1))
    s.function("click", lambda m: (m.set(COUNTER, m.args("I2h")[1] * 100 + m.args("I2h")[2]), int(m.args("I2h")[2] > 60))[1])
    s.function("printable", lambda m: int(32 <= m.args("h")[0] < 127))
    s.function("not_escape", lambda m: int(m.args("h")[0] != 1))
    s.function("until", lambda m: (m.set(COUNTER, m.g(COUNTER) + 1), int(m.g(COUNTER) > 300))[1])


def dialog(s, k):
    """compares the numbers of a dialog and its widgets"""
    m = s.m; a = m.far(s.dialogs[k]); get = lambda o, f="<h": struct.unpack(f, m.rd(o, struct.calcsize(f)))
    out = ["dialog", "w%d" % k, "="] + ["%d" % v for v in get(a, "<8h")]
    for i in range(get(a + 8)[0]):
        w = m.far(get(a + 0x20 + 4 * i, "<I")[0]); kind = get(w)[0]
        out += ["/"] + ["%d" % v for v in (kind, get(w + 0xC)[0]) + get(w + 0x48, "<4h")]
        if kind in (1, 3, 4, 5, 6, 8, 9, 10): out.append("v%d" % get(w + 0xE)[0])
        if kind in (2, 3, 4, 5): out.append("t%d" % get(w + 0x50)[0])
        if kind == 2: out.append("n%016x" % get(w + 0x26, "<Q")[0])
        if kind == 4: out.append("$" + m.cstr(m.far(get(w + 0x16, "<I")[0])).hex())
        if kind in (6, 8):
            n = 2 * int(get(w + 0x36, "<d")[0]); out.append(",".join(map(str, get(m.far(get(w + 0x1E, "<I")[0]), "<%dh" % n))))
    s.line(" ".join(out))


def option(s, k, **v):
    """the inline functions of dialog.h"""
    where = dict(f0a=(0xA, "<h"), f0c=(0xC, "<h"), f0e=(0xE, "<h"), on_draw=(0x14, "<I"), after_action=(0x18, "<I"), on_idle=(0x1C, "<I"))
    for n, x in v.items():
        o, f = where[n]
        s.m.wr(s.m.far(s.dialogs[k]) + o, struct.pack(f, s.address(x) if isinstance(x, str) else x)); s.line("option w%d %s %s" % (k, n, x))


def everything(s):
    """a dialog with all kinds of widgets"""
    ok = F("dialog_ok"); w = W(len(s.dialogs))
    s.call("dialog_create", 20, 30, 0, 0)
    s.call("dialog_add_label", w, 10, 8, b"A label", ok)
    s.call("dialog_add_action_label", w, 200, 8, b"~Label with action", ok, 3, F("step"))
    s.call("dialog_add_button", w, 10, 30, -1, -1, b"~Button", ok, 1, F("step"))
    s.call("dialog_add_button", w, 90, 30, 60, 25, b"~Never", F("never"), 1, F("step"))
    s.call("dialog_add_button", w, 160, 30, -1, -1, b"~Done", ok, 1, F("dialog_close_action"))
    s.call("dialog_add_spinner", w, 10, 60, b"~Whole:", ok, D(1500.0), D(0.0), D(2000.0), D(250.0), 0)
    s.call("dialog_add_spinner", w, 150, 60, b"~Fraction:", ok, D(0.1), D(-0.1), D(0.35), D(0.1), 2)
    s.call("dialog_add_choice", w, 10, 80, b"~Choice", ok, 1, 3, Texts([b"One", b"Twenty", b"3"]))
    s.call("dialog_add_checkbox", w, 150, 80, b"Chec~k", ok, 0)
    s.call("dialog_add_text_field", w, 10, 100, b"~Text:", ok, b"old", F("printable"), 6)
    s.call("dialog_add_text_field", w, 150, 100, b"", ok, b"", F("printable"), 3)
    s.call("dialog_add_key_field", w, 10, 120, ok, 0x1E, F("not_escape"))
    s.call("dialog_add_key_field", w, 40, 120, ok, 0x4B, F("not_escape"))
    s.call("dialog_add_slider", w, 4, Ints([20, 60, 90, 150, 1, 0, 1, 1]), 145, ok, 2, b"~Slider")
    s.call("dialog_add_radio", w, 3, Ints([10, 160, 100, 160, 10, 180]), Texts([b"~Red", b"~Green", b"Bl~ue"]), ok, 1)
    s.call("dialog_add_click_area", w, 200, 130, 280, 200, F("click"))
    s.call("dialog_add_key", w, 9, ok, 13, F("stay")); s.call("dialog_add_key", w, 13, ok, -1, F("dialog_close_action"))
    s.call("dialog_fit_size", w, 10)
    return w


@scene
def dialog_layout(s):
    callbacks(s); ok = F("dialog_ok"); w = everything(s); dialog(s, 0)
    s.call("dialog_center", w, 0, 0, 360, 480); s.call("dialog_center", w, 5, 10, 200, 100); dialog(s, 0)
    for i in range(17):
        s.call("dialog_center_widget" if i % 2 else "dialog_center_widget_exact", w, i); s.call("widget_move_x", w, i, -7)
    dialog(s, 0)
    s.call("dialog_align_right_column", w); dialog(s, 0); s.call("dialog_align_text_fields", w); s.call("dialog_align_buttons", w)
    s.call("dialog_spread_widgets", w, Ints([2, 3, 4]), 3); s.call("dialog_spread_widgets", w, Ints([13]), 1); dialog(s, 0)
    s.call("dialog_create", 1, 2, 3, 4); s.call("dialog_copy_rect", W(1), w)
    for i in range(6):
        s.call("dialog_borrow_widget", W(1), w, i)
    dialog(s, 1); s.call("dialog_destroy", W(1))
    s.call("dialog_center", w, 0, 0, 360, 480); s.call("dialog_open", w); s.call("dialog_destroy", w)
    for t in (b"none", b"~", b"A~", b"~~x", b"~Z", b"~\x8e", b"a~\x81", b"~ "):
        s.call("label_hotkey", t)
    s.set(g_screen_bottom=199); s.call("dialog_create", 0, 0, 300, 190)
    s.call("dialog_add_button", W(2), 10, 30, -1, -1, b"~Button", ok, 1, F("step"))
    s.call("dialog_add_radio", W(2), 2, Ints([90, 60, 10, 20]), Texts([b"~Red", b"~Green"]), ok, 1); s.call("dialog_open", W(2)); dialog(s, 2)


@scene
def dialog_parts(s):
    callbacks(s); w = everything(s); option(s, 0, on_draw="step"); s.call("dialog_open", w)
    for i in range(2, 7):
        s.call("dialog_dim_others", w, i, 1); s.call("dialog_dim_others", w, i, 0)
    for f in range(8):
        s.call("dialog_redraw_parts", w, f)
    for i in (5, 6):
        for d in (1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0):
            s.call("spinner_step", w, i, d)
    for x in range(0, 260, 9):
        for y in (159, 160, 171, 175, 185, 191, 192):
            s.call("radio_option_at", w, 14, x, y)
    for k in b"rguxR":
        s.call("radio_find_hotkey", w, 14, k)
    s.call("slider_next_stop", w, 13); s.call("radio_draw_dot", w, 14, 0); s.call("slider_animate_knob", 50, 80, 300)
    s.call("slider_animate_knob", 80, 40, 300); s.call("slider_animate_knob", 40, 40, 300); s.call("draw_check_mark", 300, 300, 5)
    s.call("slider_draw_knob", 200, 300); s.call("slider_erase_knob_edge", 200, 300, 1)
    for k in range(0x59):
        if k != 0x40:                                           # F6 draws "@", and then what is left in the buffer after it
            s.call("draw_key_name", 10 + k % 16 * 20, 320 + k // 16 * 14, k)
    s.call("drag_outline_draw", 30, 40, 200, 240); s.call("drag_outline_erase"); dialog(s, 0)
    s.call("dialog_restore_background", w); s.call("dialog_restore_background", w); s.call("dialog_reopen", w)
    s.call("dialog_create", 100, 100, 250, 200); s.call("dialog_add_checkbox", W(1), 10, 10, b"~Odd", F("odd"), 1)
    option(s, 1, f0e=0)
    s.call("dialog_redraw_parts", W(1), 7)
    for v in (1, 1, 0):
        s.set(g_setup_idle_count=v); s.call("dialog_update_enabled", W(1))


@scene
def dialog_keys(s):
    callbacks(s); w = everything(s); pointer_on(s)
    t = s.press(30, *scans("lbnwwwwfffffff"), *scans("ccck"))
    s.key(t, ALT); t = s.press(t + 20, *scans("wfccc")); s.key(t, ALT | 0x80)
    t = s.press(t + 20, *scans("srrgut"), *scans("qwe"), BACK, *scans("asdfgh"), ENTER)
    t = s.press(t + 300, *scans("t"), ENTER, *scans("tx"), ESC, *scans("t"), BACK, ESC, TAB, TAB, *scans("k"), ENTER)
    s.call("dialog_run", w, 1); dialog(s, 0)
    s.key(5, *scans("d")); s.key(200, 0xA0); s.press(230, *scans("d")); s.call("dialog_run", w, 0)       # a key that is still down
    s.press(40, ESC); s.call("dialog_run", w, 1)
    option(s, 0, f0a=1); s.press(40, ESC, *scans("d")); s.call("dialog_run", w, 1)
    s.call("dialog_push_key", ord("k")); s.press(40, *scans("d")); s.call("dialog_run", w, 1); dialog(s, 0)
    option(s, 0, after_action="stay"); s.press(40, *scans("bd")); s.call("dialog_run", w, 1)
    option(s, 0, after_action="as_is"); s.press(40, *scans("k")); s.call("dialog_run", w, 1); dialog(s, 0)
    s.set(g_setup_idle_count=0); option(s, 0, on_idle="until"); s.call("dialog_run", w, 1)
    s.set(g_leave_game=1); s.call("dialog_run", w, 1)


@scene
def dialog_mouse(s):
    callbacks(s); w = everything(s)
    s.set(cfg_mouse_rate=1.0, g_mouse_scale_x=1.0, g_pointer_shape_id=-1, g_pointer_show_count=0, g_use_mouse=1, g_pointer_on=1)
    s.call("pointer_set_shape", 0); s.call("pointer_set_pos", 0, 0); s.call("pointer_show")
    old = [0, 0]
    def to(ms, x, y, buttons=1, hold=20):
        """moves the pointer, presses a button and lets it go"""
        s.mouse(ms, 0, x - old[0], y - old[1]); s.mouse(ms + 20, buttons); s.mouse(ms + 20 + hold, 0); old[:] = [x, y]; return ms + 60 + hold
    t = 40
    for x, y, *b in ((40, 45), (240, 45), (40, 65), (120, 65), (40, 95), (40, 95, 2), (200, 95, 2), (200, 95), (45, 115), (45, 115, 2), (185, 115),
                     (40, 200), (130, 200), (45, 220), (150, 200), (100, 235), (40, 180), (170, 185)):
        t = to(t, x, y, *b)
    # the pointer jumps to the stop of the slider afterwards
    s.mouse(t, 0, -400, -500); s.mouse(t + 20, 0, 180, 67); s.mouse(t + 40, 1); s.mouse(t + 60, 0); t += 100
    s.mouse(t, 0, -400, -500); s.mouse(t + 20, 0, 270, 180); s.mouse(t + 40, 2); s.mouse(t + 60, 0)
    s.call("dialog_run", w, 1); dialog(s, 0)


@scene
def dialog_mouse_fields(s):
    callbacks(s); w = everything(s)
    s.set(cfg_mouse_rate=1.0, g_mouse_scale_x=1.0, g_pointer_shape_id=-1, g_pointer_show_count=0, g_use_mouse=1, g_pointer_on=1)
    s.call("pointer_set_shape", 0); s.call("pointer_set_pos", 100, 135)
    s.mouse(20, 1); s.mouse(40, 0); s.press(60, *scans("new")); s.mouse(130, 1); s.mouse(150, 0)                   # keeps the text
    s.mouse(180, 1); s.mouse(200, 0); s.press(220, *scans("no")); s.mouse(270, 2); s.mouse(290, 0)                  # does not
    s.mouse(320, 1); s.mouse(340, 0); s.mouse(360, 1); s.mouse(380, 0)                                             # nothing typed
    s.mouse(400, 0, -65, 22); s.mouse(420, 1); s.mouse(440, 0); s.press(500, 0x48, ESC, 0x2C); s.mouse(560 + 100, 0)
    s.mouse(700, 1); s.mouse(720, 0); s.mouse(800, 1); s.mouse(820, 0); s.press(900, ENTER)
    s.call("dialog_run", w, 1); dialog(s, 0)
    # the left edge moves the window, a click outside closes it
    s.call("pointer_set_pos", 25, 60); s.mouse(20, 1); s.mouse(40, 1, 30, 5); s.mouse(60, 1, 400, 600); s.mouse(80, 1, -500, -300); s.mouse(100, 0)
    s.mouse(140, 0, 400, 700); s.mouse(160, 1); s.mouse(180, 0); s.call("dialog_run", w, 1); dialog(s, 0)
    option(s, 0, f0c=1, f0a=1); s.call("pointer_set_pos", 40, 100); s.mouse(20, 1); s.mouse(40, 0); s.mouse(60, 0, 400, 700); s.mouse(80, 1)
    s.mouse(100, 0); s.press(120, ENTER); s.call("dialog_run", w, 1)


@scene
def dialog_two(s):
    """two pages of one dialog that share widgets"""
    callbacks(s); ok = F("dialog_ok"); pointer_on(s)
    for k, t in enumerate((b"first", b"second")):
        s.call("dialog_create", 30, 40, 330, 200)
        if k == 0:
            s.call("dialog_add_checkbox", W(0), 10, 10, b"~Both", ok, 0)
        else:
            s.call("dialog_borrow_widget", W(1), W(0), 0)
        s.call("dialog_add_label", W(k), 10, 40, t, ok)
        s.call("dialog_add_button", W(k), 10, 80, -1, -1, b"~Other", ok, 1 - k, F("switch"))
        s.call("dialog_add_button", W(k), 90, 80, -1, -1, b"Other with ~redraw", ok, 1 - k, F("switch_redraw"))
        s.call("dialog_add_button", W(k), 10, 110, -1, -1, b"~Close", ok, 0, F("as_is" if k else "dialog_close_action"))
        s.call("dialog_add_button", W(k), 90, 110, -1, -1, b"~Same", ok, k, F("switch_redraw"))
    s.press(40, *scans("brbobrobc")); s.call("dialog_run", W(0), 1); dialog(s, 0); dialog(s, 1)
    s.press(40, *scans("rc")); s.call("dialog_run", W(0), 1)
    s.press(40, *scans("sc")); s.call("dialog_run", W(0), 1)
    s.press(40, *scans("rc")); s.call("dialog_run", W(0), 0); s.call("dialog_destroy", W(1)); s.call("dialog_destroy", W(0))


@scene
def dialog_numbers(s):
    """%.*lf of a spinner"""
    numbers = (0.0, 0.5, 1.5, 2.5, 0.05, 0.15, 0.25, 0.35, 0.45, 1.005, 2.675, 123.455, -0.05, -1.25, 0.9999, 99.995, 1e6 / 3, 0.1 + 0.2)
    for k, v in enumerate(numbers):
        s.call("dialog_create", 0, 0, 200, 80)
        for d in range(4):
            s.call("dialog_add_spinner", W(k), 10, 5 + 15 * d, b"~%d" % d, F("dialog_ok"), D(v), D(-v), D(v), D(1.0), d)
        s.call("dialog_open", W(k)); s.call("dialog_restore_background", W(k)); s.call("dialog_destroy", W(k))
