"""Menus: the dialogs and everything that is made of them."""
import struct

from oracle_scenes import D, DS, F, Ints, Texts, W, at, game, scene, signed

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


def start(s, **v):
    """as before a call from the game: the pointer is there, keys come from the queue"""
    callbacks(s); pointer_on(s); s.call("pointer_show"); s.set(**v)


@scene
def menu_boxes(s):
    start(s)
    for item, keys in ((0, [ENTER]), (17, scans("d")), (40, [ESC])):
        s.press(40, *keys); s.call("show_item_description", b"", item)
    s.press(40, ESC); s.call("show_no_kibitzing")
    for text, keys in ((b"Short?", "y"), (b"A question that is much longer than its answers?", "n"), (b"?", "xy")):
        s.press(40, *scans(keys)); s.call("ask_yes_no", text)
    s.press(40, ESC); s.call("ask_yes_no", b"The last answer again?")
    for text, keys in ((b"Something is wrong", [ENTER]), (b"", scans("o")), (b"No such file: A.SAV", [ESC])):
        s.press(40, *keys); s.call("show_error_message", text)


@scene
def menu_file_name(s):
    start(s); ask = lambda *k: (s.press(40, *k), s.call("ask_file_name", b"Save Game", b"~Save"))
    ask(*scans("game1.sav"), ENTER, ENTER); ask(*scans("a b/c,d;12345678901234567890"), ENTER, *scans("s"))
    ask(ENTER, ENTER, *scans("sfa"), ENTER, *scans("s")); ask(ESC, *scans("c")); ask(*scans("abc"), ENTER, *scans("c"))
    ask(*scans("abc"), ENTER, *scans("f"), BACK, BACK, BACK, ENTER, *scans("s"), ESC); ask(*scans("x"), ENTER, ESC)


@scene
def menu_system(s):
    start(s, g_traces_on_screen=0, g_can_reassign=0, g_game_running=0)
    s.press(40, *scans("cmptgnss"), ESC); s.call("system_menu")
    s.set(g_in_round=1, g_mass_kill=0, g_game_running=1, cfg_fly_sound=2, cfg_sound=1)
    s.press(40, *scans("mn")); s.call("system_menu"); s.press(40, *scans("nn")); s.call("system_menu"); s.press(40, *scans("qn")); s.call("system_menu")
    s.press(40, *scans("s"), ESC); s.call("system_menu"); s.press(40, *scans("s"), ESC); s.call("system_menu")
    s.set(g_can_reassign=1, g_in_round=0, cfg_team_mode=1, g_traces_on_screen=1); s.press(40, *scans("g")); s.press(300, ESC, *scans("c")); s.call("system_menu")
    s.press(40, *scans("r")); s.press(300, ESC, *scans("c")); s.call("system_menu")
    s.set(g_leave_game=1); s.call("system_menu"); s.set(g_leave_game=0)
    s.set(g_screen_bottom=199); s.press(40, ESC); s.call("system_menu")


def submenu(s, n, keys, *runs):
    """opens a submenu of the main menu three times: nothing changes, all values go up, all go down. Then with other keys."""
    start(s, g_joystick_present=1, cfg_fire_delay=100, cfg_falling_delay=10); w = W(0)
    s.call("dialog_create", 0, 0, 100, 400); s.call("dialog_add_spinner", w, 5, 5, b"~Players:", F("dialog_ok"), D(2.0), D(2.0), D(10.0), D(1.0), 0)
    s.call("dialog_add_button", w, 5, 40, -1, -1, b"~Submenu", F("dialog_ok"), n, F("stay")); s.call("dialog_open", w)
    def reset():                                                # the oracle has no joystick and no BIOS keyboard
        s.set(cfg_bios_keyboard=0, g_use_joystick=0, g_use_mouse=1, g_pointer_on=1)
    def run(*k):
        s.press(40, *k, ESC); s.call("run_settings_submenu", w, 1); s.compare(); dialog(s, 0)
        reset()
    run(); run(*keys); s.key(40, ALT); t = s.press(60, *(k for k in keys if k != LETTERS["s"]))      # Alt-S is the System Menu
    s.key(t, ALT | 0x80); s.press(t + 20, ESC)
    s.call("run_settings_submenu", w, 1); s.compare(); reset()
    for k in runs:
        s.set(g_settings_unsaved=0); run(*k)


@scene
def menu_sound(s): submenu(s, 0, scans("sf"), scans("f"), scans("ff"))
@scene
def menu_hardware(s): submenu(s, 1, scans("gbspmfd"), scans("p"), scans("p"), scans("p"), scans("mmmmmmmmm"), scans("g"))
@scene
def menu_economics(s): submenu(s, 2, scans("icbfs"), scans("i" * 33), scans("cc"), scans("s"))
@scene
def menu_physics(s): submenu(s, 3, scans("agsfbe"), scans("ggg"), scans("e"), scans("e"), scans("aaas"))
@scene
def menu_landscape(s): submenu(s, 4, scans("smchblfrp"), scans("s"), scans("pppp"))
@scene
def menu_options(s):
    submenu(s, 5, [*scans("mtboflpa"), *scans("one.txt"), ENTER, *scans("d"), *scans("two"), ENTER], scans("o"), scans("mm"), [*scans("a"), ENTER])
@scene
def menu_weapons(s): submenu(s, 6, scans("abtspeu"), scans("bb"), scans("ss"), scans("aaaaa"))


@scene
def menu_without_pointer(s):
    """the hardware menu if there is no device, one, or the other"""
    s.set(g_joystick_present=0, g_mouse_present=1, g_use_mouse=0, g_use_joystick=0); callbacks(s); w = W(0)
    s.call("dialog_create", 0, 0, 100, 400); s.call("dialog_add_button", w, 5, 40, -1, -1, b"~Submenu", F("dialog_ok"), 1, F("stay")); s.call("dialog_open", w)
    for mouse, stick, keys in ((1, 0, "p"), (1, 0, "p"), (0, 1, "p"), (0, 1, "p"), (0, 0, "pm")):
        s.set(g_mouse_present=mouse, g_joystick_present=stick); s.press(40, *scans(keys), ESC); s.call("run_settings_submenu", w, 0); s.compare()
        s.set(g_use_joystick=0)


@scene
def menu_filename_char(s):
    for c in range(-1, 256):
        s.call("is_filename_char", c)


@scene
def menu_update(s):
    start(s, g_round=3, cfg_maxrounds=10, cfg_mouse_rate=1.0, g_mouse_scale_x=1.0); s.m.set(at("g_terrain"), DS << 16 | 0xD4BE, f="<I")
    for wall in (0, 7):
        s.set(g_wall_type=wall); s.press(40, ESC); s.call("show_update", 0)
    # the left edge moves the window
    s.call("pointer_set_pos", 112, 240); s.mouse(20, 1); s.mouse(40, 1, 30, 50); s.mouse(60, 0); s.press(100, ESC); s.call("show_update", 0)
    s.press(40, ESC); s.call("show_update", 0)


# --- the scenes below need modules of other areas: `put` and `file` are lines of economy.py ---


def put(s, name, data):
    s.m.files[name] = bytearray(data); s.line("put %s $%s" % (name, bytes(data).hex()))


def file(s, name):
    s.line("file %s = %s" % (name, "$" + bytes(s.m.files[name]).hex() if name in s.m.files else "none"))


@scene(start=game([1, 3, 5]))
def menu_update_shop(s):
    start(s); s.m.set(at("g_current_player"), DS << 16 | at("g_players"), f="<I"); s.press(40, ESC); s.call("show_update", 1); s.press(40, ESC); s.call("show_update", 0)


@scene(start=game([1, 3, 5]))
def menu_clear_traces(s):
    start(s, g_can_reassign=1)
    for y in range(120, 200):
        s.call("x360_fill_box", 20, y, 300, y, 0x6A + y % 16)
    s.set(g_traces_on_screen=1); s.press(40, *scans("c")); s.call("system_menu"); s.press(40, ESC); s.call("system_menu")


@scene(start=game([1, 3, 5]))
def menu_save_load(s):
    start(s, g_in_round=0, g_can_reassign=1); name = scans("a.sav")
    s.press(40, *name, ENTER, ENTER); s.call("save_game"); file(s, "A.SAV")
    s.set(g_round=7); s.press(40, *name, ENTER, ENTER, *scans("y")); s.call("save_game"); file(s, "A.SAV")
    s.press(40, *name, ENTER, ENTER, *scans("n")); s.press(500, ESC, *scans("c")); s.call("save_game"); file(s, "A.SAV")
    good = bytes(s.m.files["A.SAV"])
    s.set(g_round=1, cfg_maxrounds=3); s.press(40, *name, ENTER, ENTER); s.call("load_game"); s.compare(); s.set(g_leave_game=0)
    s.press(40, *scans("b.sav"), ENTER, ENTER); s.press(600, ENTER); s.press(900, ESC, *scans("c")); s.call("load_game")
    for i, x in ((0, 1), (6, 1), (8, 1), (10, 1)):
        bad = bytearray(good); bad[i] ^= x; put(s, "A.SAV", bad)
        s.press(40, *name, ENTER, ENTER); s.press(600, ENTER); s.call("load_game")


KEYS = """MAXPLAYERS=5 MAXROUNDS=33 SOUND=off FLY_SOUND=Vel. GRAPHICS_MODE=360x480x256 BIOS_KEYBOARD=On LOWMEM=on POINTER=mouse
MOUSE_RATE=1.75 FIRE_DELAY=-3 FALLING_DELAY=40000 INTEREST_RATE=.125x INITIAL_CASH=1234567 COMPUTERS_BUY=OFF FREE_MARKET=ON SCORING=greedy
AIR_VISCOSITY=17.9 GRAVITY=9.81 SUSPEND_DIRT=40 FALLING_TANKS=OFF EDGES_EXTEND=200 ELASTIC=Erratic SKY=Storm MAX_WIND=5
CHANGING_WIND=ON HOSTILE_ENVIRONMENT=OFF LAND1=1 LAND2=2 FLATLAND=ON RANDOM_LAND=ON MTN_PERCENT=33.333333 FAST_COMPUTERS=ON
TALKING_TANKS=all TALK_PROBABILITY=7 TALK_DELAY=8 ATTACK_COMMENTS=a.txt DIE_COMMENTS=b.txt PLAY_MODE=Synchronous STATUS_BAR=ON
PLAY_ORDER=Round-Robin TEAM_MODE=Vicious ARMS=2 BOMB_ICON=Invisible TUNNELLING=OFF EXPLOSION_SCALE=Large TRACE=ON EXTRA_DIRT=ON
USELESS_ITEMS=ON DAMAGE_TANKS_ON_IMPACT=OFF""".split()


@scene
def menu_config(s):
    pointer_on(s); cfg = "SCORCH.CFG"
    def load(lines, graphics=1, **v):
        put(s, cfg, "".join(l + "\r\n" for l in lines).encode()); s.set(**v); s.call("load_config", cfg.encode(), graphics); s.compare()
        s.call("save_config"); file(s, cfg); file(s, "SCORCH.BAK")
        s.set(cfg_bios_keyboard=0)
    load([]); load(KEYS); load(["; comment", *KEYS], 0); load(KEYS[::-1])
    other = dict(FLY_SOUND="POS.", POINTER="joystick", SCORING="basic", SKY="nothing", TALKING_TANKS="computers", PLAY_MODE="NONE",
                 PLAY_ORDER="sequential", TEAM_MODE="None", BOMB_ICON="small", EXPLOSION_SCALE="medium", GRAVITY="", ELASTIC="?", SOUND="maybe")
    change = lambda **o: ["%s=%s" % (k, o.get(k, v)) for k, v in (l.split("=") for l in KEYS)]
    load(change(**other)); load(change(**other), g_joystick_present=1); load(change(POINTER=""), g_joystick_present=1, g_mouse_present=0)
    load(change(POINTER="none"), g_joystick_present=0, g_mouse_present=1)
    for n, names in dict(ELASTIC="None Wrap Padded Rubber Spring Concrete Random", SKY="Plain Shaded Stars Sunset Cavern Black Random",
                         PLAY_ORDER="Random Losers-First Winners-First", TEAM_MODE="Standard Corporate", PLAY_MODE="Simultaneous").items():
        for t in names.split():
            put(s, cfg, ("%s=%s\r\n" % (n, t)).encode()); s.call("load_config", cfg.encode(), 0); s.compare()
    s.set(g_color_count=16); s.call("load_config", b"NOTHERE.CFG", 0); s.compare()


@scene
def menu_main(s):
    s.call("load_config", b"SCORCH.CFG", 0)                     # the port knows the name only from here
    s.set(g_mountains_available=0); callbacks(s); pointer_on(s)
    s.press(1500, *scans("prro")); s.press(1800, *scans("s"), ESC); s.press(2200, *scans("s")); s.call("run_main_menu"); s.compare()
    # with a land from a file, a settings menu, Save Changes; at the end no sound and an invisible bomb icon
    s.set(g_mountains_available=1, cfg_bomb_icon=2, cfg_sound=1, cfg_sky=7, g_settings_unsaved=0)
    s.press(1500, *scans("po")); s.press(1800, *scans("s"), ESC); s.press(2200, *scans("c")); s.press(2600, *scans("s")); s.call("run_main_menu"); file(s, "SCORCH.CFG")


@scene
def menu_main_small(s):
    """the places on a screen with 200 lines; the drawing functions are those of 360x480"""
    s.set(g_mountains_available=0, g_screen_bottom=199, g_screen_right=319, g_field_bottom=198, g_field_right=318, g_color_count=16); callbacks(s); pointer_on(s)
    s.press(1500, *scans("s")); s.call("run_main_menu")
