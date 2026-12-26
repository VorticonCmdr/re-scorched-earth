"""Wave 1: drawing, text, pointer, numbers."""
from oracle_scenes import D, DG, STUB, far_ptr, game, scene


@scene
def drawing(s):
    s.call("set_draw_color", 3)
    for a in ((10, 10, 100, 60), (300, 400, 20, 5), (50, 5, 50, 300), (5, 200, 340, 200), (100, 100, 100, 100), (200, 30, 180, 90)):
        s.call("draw_line", *a)
    s.call("draw_raised_box", 20, 20, 120, 40, 9); s.call("draw_raised_box", 200, 20, 14, 14, 5)
    s.set(g_box_edge_rows=3); s.call("draw_raised_box", 20, 120, 120, 40, 9); s.set(g_box_edge_rows=2)
    s.call("draw_sunken_frame", 30, 200, 200, 300); s.call("draw_groove", 210, 200, 300)
    for r in (0, 1, 2, 7, 30, 61):
        s.call("ui_draw_disc", 180, 240, r, r + 1); s.call("ui_draw_ring", 60 + r, 350, r, r + 20)
    s.call("ui_draw_disc", 5, 5, 20, 33); s.call("ui_draw_ring", 355, 470, 30, 34)
    for c, t in ((152, b"~Hot ~keys and @A keys @\x18"), (7, b"~no hot key"), (12, b"The quick brown fox jumps over the lazy dog, twice."), (12, bytes(range(128, 200)))):
        s.call("set_draw_color", c); s.call("draw_text", 4, 60 + c * 2, b"%s", t)
    s.call("set_hotkey_color", 200); s.call("set_draw_color", 152); s.call("draw_text", 40, 440, b"%s", b"~File ~Quit")
    for t in (b"Scorched", b"Wg@&%8"):
        s.call("draw_big_text", 10, 260, t); s.call("draw_title_text", 100, 300, t); s.call("text_width", t)
    for c in (0, 1, 65, 200, 255, 256):
        s.call("font_has_char", c)
    s.call("set_vga_color", 5, 63, 10, 200)
    for a in (0.5, 1.0, 1.3, -0.7):
        s.call("set_pixel_aspect", D(a)); s.call("ui_draw_disc", 100, 100, 20, 8)


@scene
def pointer(s):
    m = s.m
    s.set(g_pointer_shape_id=-1, g_pointer_show_count=0, g_use_mouse=1, g_pointer_on=1)
    s.call("x360_fill_box", 100, 100, 250, 380, 77)
    s.call("pointer_set_colors", 1, 2, 3, 4, 5, 6); s.call("pointer_set_shape", 0); s.call("pointer_set_pos", 120, 130); s.call("pointer_show")
    s.call("pointer_is_visible")
    for x, y in ((3, 4), (-300, 20), (30, -500), (500, 7), (1, 900), (-9, -13), (0, 0)):
        for f in ("pointer_update", "pointer_track"):
            m.mouse[1:] = [x, y]; s.line("mouse %d %d" % (x, y)); s.call(f)
            if f == "pointer_track":
                s.call("pointer_hide"); s.call("pointer_show")
    s.call("pointer_hide"); s.call("pointer_set_pos", 700, -4); s.call("pointer_show"); s.call("pointer_reset_show")


@scene
def numbers(s):
    for v in (0, 7, 10, 999, 1000, 65535, 123456, 9999999, 2147483647, -1, -1000, -52915):
        m = s.m; r = m.call("long_to_string_commas", "i", v)
        s.line("text long_to_string_commas %d = $%s" % (v, m.cstr(r[1] * 16 + r[0]).hex()))
    for i in range(300):
        s.call("key_to_scancode", i)
    for i in range(0x59):       # up to F12; above, the original reads variables that change
        for shift in (0, 1, 2, 4, 0x40):
            s.call("scancode_to_char", i, shift)


@scene
def scattering(s):
    m = s.m
    for a in ((0, 0, 40, 30), (5, 7, 30, 40), (1, 1, 32, 32), (0, 0, 360, 480), (3, 3, 1, 1)):
        s.call("scatter_begin", *a)
        L = []
        for i in range(500):
            r = m.call("scatter_next", "2I", far_ptr(0xF000), far_ptr(0xF002))[0]
            L.append("end" if r else "%d,%d" % (m.g(0xF000), m.g(0xF002)))
            if r: break
        s.line("points " + " ".join(L))


@scene
def dissolving(s):
    m = s.m; places = []
    m.wr(STUB * 16 + 0x300, b"\xcb")                    # the callback: a far return
    m.hook((STUB, 0x300), lambda m: places.append(m.args("2h")))
    for f, *a in (("dissolve_all", 9, 7), ("dissolve_all", 64, 33), ("dissolve_some", 360, 480, 300), ("dissolve_some", 200, 90, 1)):
        places.clear(); m.call(f, "%dhI" % len(a), *a, STUB << 16 | 0x300)
        s.line(" ".join([f] + [str(x) for x in a]) + " = " + " ".join("%d,%d" % p for p in places))


@scene
def last_words(s):
    m = s.m; before = m.rd(DG, 0x10000)                  # the original cuts the quotation in place; it is called only once
    for seed in range(40):
        m.wr(DG, before); m.seed = seed; m.call("random_init", "H", seed); del m.text[:]
        m.call("print_exit_quote"); s.line("exit_quote %d = $%s" % (seed, bytes(m.text).hex()))


@scene(start=game([1, 7]))
def after_a_round(s):
    s.call("set_draw_color", 3); s.call("ui_draw_disc", 200, 200, 40, 200); s.call("pointer_hide")


@scene(start=game([1, 7]))
def palette(s):
    for a in ((0, 16), (200, 5), (250, 6), (80, 120), (0, 0)):
        s.call("palette_read", *a)
        if a[1]:                                        # with 0 the original overwrites its data segment; nobody does that
            s.call("palette_rotate", *a)
        s.call("palette_buffer_set", 3, 70, 5, 63); s.call("palette_write", *a)


@scene(start=game([1, 7]))
def saved_areas(s):
    m = s.m; s.load()
    for x1, y1, x2, y2 in ((10, 300, 100, 420), (0, 0, 359, 100), (7, 7, 7, 7), (33, 100, 36, 200)):
        ax, dx = m.call("save_screen_area", "4h", x1, y1, x2, y2); s.line("save %d %d %d %d" % (x1, y1, x2, y2))
        s.call("x360_fill_box", 0, 90, 300, 450, 5)
        m.call("restore_screen_area", "I", dx << 16 | ax); s.line("restore"); s.call("set_draw_color", 1)


@scene
def speaker(s):
    m = s.m; s.set(cfg_sound=1); s.load(); m.speaker.clear()
    for a in ((200, 40), (19, 1), (18, 5), (12000, 0), (440, 300)):
        s.call("beep", *a)
    for hz in (5, 19, 1000, 30000):
        s.call("speaker_tone_on", hz); s.call("speaker_off")
    s.set(cfg_sound=0); s.call("beep", 100, 10)
    s.line("tones " + " ".join("%d,%d" % t for t in m.speaker))
