"""Tanks, shields, status bar, panels, talking tanks and the course of a round."""
import itertools
import random
import struct

from oracle_scenes import DATA, DG, FN, P, S, at, far_ptr, game, scene

TYPES = [1, 7, 3, 0, 5, 2]
OFFSETS = dict(tank_type=0, half_width=8, height=0xA, parachute_open=0xC, x=0xE, y=0x10, barrel_x=0x12, barrel_y=0x14,
               weapon=0x16, alive=0x18, color=0x1A, computer_type=0x22, parachute_ready=0x28, trigger_on=0x2A,
               parachute_threshold=0x2C, team=0x30, angle=0x92, facing=0x94, shield_energy=0x96, mag_charge=0x98,
               guidance=0x9A, max_power=0x9C, power=0x9E)


def ready(until="sequential_round_loop", types=TYPES, tanks=(0, 1, 2, 3, 4, 5), **settings):
    """a landscape with six tanks at the start of round 1; `until` runs from now on"""
    def start():
        m = game(types, until=until, tanks=tanks, **settings)()
        seg, off = FN[until]; m.hooks[seg * 16 + off].pop()
        m.set(at("g_last_scan"), 0x9C)                  # as after the menus: somebody has pressed Enter and released it
        return m
    return start


def change(s, **v):
    """compares everything before Python changes the memory: the load after it would hide a difference"""
    if not s.stale:
        s.compare()
    s.set(**v)


def player(s, i, **v):
    """fields of a player"""
    change(s)
    for n, x in v.items():
        o = DATA["g_players"] + 0xCA * i
        if n == "health":
            s.m.wr(DG + o + 0xA2, struct.pack("<i", x))
        elif n == "shield":
            s.m.wr(DG + o + 0xC6, struct.pack("<I", far_ptr(DATA["g_shield_types"] + 16 * x)))
        else:
            s.m.wr(DG + o + OFFSETS[n], struct.pack("<h", x))


def stock(s, i, **items):
    """the inventory of a player: g_item_... without the first part, or w5 for weapon 5"""
    change(s)
    o, g = struct.unpack("<HH", s.m.rd(DG + DATA["g_players"] + 0xCA * i + 0xB2, 4))
    for n, x in items.items():
        item = int(n[1:]) if n[1:].isdigit() else s.m.g(at("g_item_" + n))
        s.m.wr(g * 16 + o + 2 * item, struct.pack("<h", x))


def current(s, i):
    """whose turn it is"""
    change(s); s.m.wr(DG + DATA["g_current_player"], struct.pack("<I", far_ptr(DATA["g_players"] + 0xCA * i)))


def current_shield(s, k):
    change(s); s.m.wr(DG + at("g_current_shield"), struct.pack("<I", far_ptr(DATA["g_shield_types"] + 16 * k)))


@scene(start=ready())
def tanks(s):
    s.call("draw_all_tanks")
    for i in range(6):
        s.call("erase_tank", P(i)); s.call("draw_tank", P(i), 0, 0); s.call("draw_tank", P(i), 1, 0); s.call("draw_tank", P(i), 1, 1)
        for facing, angle in ((1, 0), (-1, 0), (1, 90), (-1, 37), (1, 64)):
            player(s, i, facing=facing, angle=angle); s.call("update_barrel", P(i)); s.call("update_barrel", P(i))
            s.call("draw_tank", P(i), 1, 0); s.call("draw_tank_body", P(i), 1); s.call("draw_tank_body", P(i), 0)
        current(s, i); s.call("current_aim_angle")
    left, right, top, bottom = (s.m.g("g_field_" + n) for n in ("left", "right", "top", "bottom"))
    for i, (x, y) in zip(range(6), ((left, 200), (right - 2, 200), (left + 3, bottom), (100, top), (right, bottom), (150, top + 4))):
        for wrap in (0, 1):
            change(s, g_walls_wrap=wrap); player(s, i, x=x, y=y, barrel_x=0, barrel_y=0, parachute_open=wrap and i in (3, 5))
            s.call("update_barrel", P(i)); s.call("draw_tank", P(i), 1, 0); s.call("draw_tank", P(i), 1, 1)
            s.call("draw_tank", P(i), 1, 0); s.call("erase_tank", P(i))
    s.call("draw_parachute", 180, 100, 9, 0x78); s.call("draw_parachute", 183, 102, 0x78, 9); s.call("draw_parachute", 9, 20, 9, 0x78)
    s.call("draw_barrel_line", 100, 100, 160, 130, 0, 7); s.call("draw_barrel_line", 100, 100, 160, 130, 7, 0x78)
    s.call("draw_barrel_line", -5, 100, 20, 130, 0, 7)
    for i, x, y, facing, angle in ((0, 100, 200, 1, 45), (4, 300, 220, -1, 0), (5, 20, 60, -1, 90)):
        s.call("draw_tank_at", P(i), x, y, facing, angle)
    for x, y in ((left - 1, 200), (right + 1, 200), (5, bottom + 1), (100, top - 1), (100, 100), (-700, 5)):
        for wrap in (0, 1):
            change(s, g_walls_wrap=wrap); s.call("put_pixel_wrap", x, y, 11); s.call("draw_sky_pixel_wrap", x, y)


@scene(start=ready(cfg_status_bar=1))
def tank_shields(s):
    change(s, cfg_play_mode=0, cfg_status_bar=1); current(s, 0)
    for k in range(6):
        i = k % 6
        stock(s, i, mag_deflector=1, shield=1, force_shield=1, heavy_shield=1, super_mag=1); current(s, i); current_shield(s, k)
        s.call("status_draw_shield", P(i)); s.call("shield_activate", P(i), S(k), 0, 0)
        s.call("has_magnetic_shield", P(i)); s.call("draw_shield", P(i), 1); s.call("draw_shield", P(i), 0)
        s.call("shield_recharge", P(i), 0); s.call("shield_prepare_dirt_fall", P(i)); s.call("draw_shield", P(i), 1)
        s.call("draw_shield", P(i), 0); s.call("shield_absorb", P(i), 0); s.call("shield_absorb", P(i), 30); s.call("status_draw_shield", P(i))
        s.call("shield_recharge", P(i), 10); s.call("shield_recharge", P(i), 1000); s.call("draw_tank", P(i), 1, 0)
    # another one while the first is still there; none in the inventory
    current(s, 1); s.call("shield_activate", P(1), S(3), 0, 0); s.call("shield_activate", P(1), S(3), 0, 0)
    current(s, 2); s.call("hit_tank", P(3), 20, 1); s.call("hit_tank", P(3), 500, 0); s.call("hit_tank", P(3), 20, 0)
    s.call("shield_absorb", P(4), 60); s.call("shield_absorb", P(4), 90)
    change(s, cfg_play_mode=1); s.call("shield_absorb", P(5), 60); s.call("shield_recharge", P(5), 5); s.call("shield_absorb", P(5), 600)
    for i in range(48):
        s.call("is_shield_item", i)


SIX = dict(cfg_status_bar=1)


@scene(start=ready(**SIX))
def status_bar(s):
    for i in range(6):
        kind = i % 6
        player(s, i, shield=kind, shield_energy=i * 20, power=i * 199, trigger_on=i & 1, parachute_ready=i % 3)
        stock(s, i, fuel_tank=i, battery=i * 7, parachute=i, contact_trigger=1, heat_guidance=2, w1=3, w5=120, w20=2)
        current_shield(s, kind); s.call("draw_player_status", P(i))
        for f in ("status_draw_shield", "status_draw_guidance", "status_draw_trigger", "status_draw_parachute", "status_draw_battery",
                  "status_draw_power_bar", "status_draw_shield_bar", "status_draw_health_bar"):
            s.call(f, P(i))
        s.call("status_draw_fuel", P(i), 0); s.call("status_draw_fuel", P(i), 1); s.call("status_draw_weapon")
        for step in (1, 1, 1, 1, -1, -1, -1, -1):
            s.call("cycle_weapon", step)
        for item in (5, 0, 20):
            s.call("select_weapon", item)
        for n in range(4):
            s.call("cycle_guidance")
        stock(s, i, mag_deflector=1, force_shield=i & 1, super_mag=2)
        for n in range(4):
            s.call("cycle_shield")
        player(s, i, health=(100, 57, 0, -5, 1, 99)[i]); s.call("status_draw_health_bar", P(i))
    for mode, bar in ((1, 1), (1, 0), (0, 0)):
        change(s, cfg_play_mode=mode, cfg_status_bar=bar)
        if mode:
            s.call("layout_status_simultaneous"); s.call("draw_status_simultaneous")
            s.call("status_draw_power_bar", P(2)); s.call("status_draw_battery", P(2)); s.call("cycle_weapon", 1); s.call("select_weapon", 1)
        else:
            s.call("layout_status_bar"); s.call("draw_player_status", P(2)); s.call("cycle_weapon", 1); s.call("cycle_shield"); s.call("cycle_guidance")


@scene(start=ready())
def tank_distances(s):
    current(s, 3)
    r = random.Random(1)
    for a in ((0, 0, 0, 0), (0, 0, 3, 4), (-5, 7, 300, 400), (0, 0, 1, 1)):
        s.call("int_distance", *a)
    for n in range(40):
        s.call("int_distance", *(r.randrange(-50, 500) for _ in range(4)))
        s.line("nearest %d %d %d = %s" % nearest(s, r.randrange(360), r.randrange(480), (5, 60, 999)[n % 3]))
    for n in range(8):
        s.line("nth %d = %s" % (n, pointer(s, s.m.call("target_nth_tank", "h", n))))


def pointer(s, r):
    return "nobody" if r[1] == 0 and r[0] == 0 else "p%d" % ((r[0] - DATA["g_players"]) // 0xCA)


def nearest(s, x, y, most):
    return x, y, most, pointer(s, s.m.call("nearest_tank", "3h", x, y, most))


@scene(start=ready())
def placing(s):
    """the start of a round, with each sky and each order"""
    for order, sky in itertools.product(range(4), (0, 5, 6)):
        for last in (-1, 5, 2) if order == 3 else (-1,):
            change(s, cfg_play_order=order, cfg_sky=sky, g_last_first_player=last, g_sky_was_random=0, g_in_round=0)
            s.call("setup_round_environment"); s.call("place_tanks")
    for i in range(6):
        s.call("round_is_over"); player(s, i, alive=0); change(s, g_living_players=5 - i); s.call("human_is_alive")
    for i in range(3):
        for mode in range(4):
            change(s, cfg_team_mode=mode); player(s, i, alive=1, team=i // 2); s.call("round_is_over")
    for scale, icon, low in itertools.product(range(3), range(3), (0, 1)):
        change(s, cfg_explosion_scale=scale, cfg_bomb_icon=icon, cfg_lowmem=low); s.call("prepare_weapon_settings")


@scene(start=ready())
def mass_kill(s):
    player(s, 1, shield=4, shield_energy=100); s.call("mass_kill_everyone")


ESC, ENTER, BACKSPACE, TAB, SHIFT, LEFT, RIGHT, UP, DOWN = 1, 0x1C, 0x0E, 0x0F, 0x2A, 0x4B, 0x4D, 0x48, 0x50
KEY = {c: i for row, first in (("1234567890-", 2), ("qwertyuiop", 0x10), ("asdfghjkl", 0x1E), ("zxcvbnm,.", 0x2C)) for i, c in enumerate(row, first)}


def press(s, ms, *keys, gap=100, hold=60):
    """keys one after the other: characters, or scan codes; the first after `ms`"""
    for k in keys:
        k = KEY.get(k, k); s.key(ms, k); s.key(ms + hold, k | 0x80); ms += gap + hold
        if k == KEY["e"]:
            ms += 1100                                  # a shield starts, and nobody looks at the keys
    return ms


def pause(s, ms):
    """nothing happens for some time"""
    change(s); s.m.wait_until(s.m.now() + ms * 1000000); s.load()


@scene(start=ready(cfg_status_bar=1))
def identify(s):
    for team in range(4):
        change(s, cfg_team_mode=team); current(s, team)
        for i in range(6):
            player(s, i, team=i // 2)
            x, y = (s.m.g(DATA["g_players"] + 0xCA * i + o) for o in (0xE, 0x10))
            press(s, 200, ESC); s.call("identify_tank", x + 3, y - 2)
    s.call("identify_tank", 5, 60)


@scene(start=ready())
def target_choice(s):
    # a tank by its number (not the own one), a place in the air, a place on the ground, the tank next to a place
    for i in range(6):
        current(s, i); press(s, 200, "8", KEY["1"] + i, KEY["1"] + (i + 1) % 6); s.call("choose_target_dialog"); pause(s, 1000)
    current(s, 0)
    for dy, buttons in ((-200, 1), (150, 1), (-10, 2)):
        s.call("pointer_set_pos", 180, 300); s.mouse(200, 0, 20, dy); s.mouse(300, buttons); s.mouse(400, 0)
        press(s, 600, "2" if buttons == 2 else "0"); s.call("choose_target_dialog")
        pause(s, 1000)


@scene(start=ready(cfg_status_bar=1))
def ballistic_guidance(s):
    """moves the power the wrong way (bug 18): from below and from above the needed power, for both directions"""
    bal = s.m.g("g_item_bal_guidance")
    for i, j, power in ((0, 1, 300), (0, 1, 900), (5, 4, 300), (5, 4, 900), (2, 3, 500)):
        current(s, i); player(s, i, guidance=bal, power=power, angle=60, facing=1 if i < j else -1); stock(s, i, bal_guidance=2)
        press(s, 200, KEY["1"] + j); s.call("apply_guidance"); pause(s, 1000)


@scene(start=ready(cfg_status_bar=1, cfg_sound=1))
def giving_up(s):
    for i, wind in ((0, 5), (3, -5)):
        change(s, g_wind=wind); player(s, i, facing=1 - i // 2 * 2, angle=70); current(s, i)
        press(s, 300, "n"); s.call("retreat_dialog"); pause(s, 1000)
        press(s, 300, "y"); s.call("retreat_dialog")
    change(s, cfg_play_mode=1); s.call("layout_status_simultaneous"); s.call("draw_status_simultaneous"); s.call("pointer_show")
    s.call("player_retreat", P(2)); s.call("draw_status_simultaneous"); s.call("player_retreat", P(1))


@scene(start=ready(cfg_status_bar=1))
def driving(s):
    """only some kinds of tanks can move"""
    for i in range(6):
        player(s, i, tank_type=3 + i % 3); stock(s, i, fuel_tank=1 + i % 2); current(s, i); s.call("draw_player_status", P(i))
        press(s, 200, *([LEFT, RIGHT, RIGHT][i % 3],) * (12 + 25 * (i & 1)), "x", ESC if i < 3 else "d", gap=40); s.call("tank_move_panel")
        pause(s, 3000)
    stock(s, 0, fuel_tank=0); current(s, 0); s.call("tank_move_panel"); player(s, 0, tank_type=0); s.call("tank_move_panel")
    # with the mouse: fuel for one step, and the wall
    for i in (1, 2):
        stock(s, i, fuel_tank=2); current(s, i); s.call("pointer_set_pos", 133, 30)
        t = 200
        for n in range(6):
            s.mouse(t, 1, 0, 0); s.mouse(t + 50, 0); t += 100
        s.mouse(t, 0, 95, 0)
        for n in range(6):
            s.mouse(t + 100, 1); s.mouse(t + 150, 0); t += 100
        press(s, t + 500, ESC); s.call("tank_move_panel"); pause(s, 3000)


@scene(start=ready(cfg_status_bar=1))
def control_panel(s):
    for i in range(6):
        if i:
            stock(s, i, fuel_tank=i % 3, battery=2, parachute=i & 1, contact_trigger=i % 3, heat_guidance=2, lazy_boy=1, mag_deflector=1,
                  shield=i & 1, super_mag=2)
        player(s, i, health=100 - 15 * i, parachute_ready=i & 1); current(s, i); s.call("draw_player_status", P(i))
        keys = ["g", "g", "s", "e", "t", "p", "b", "v", BACKSPACE, BACKSPACE, "7", ENTER, "s", "s", "e", "e", "p", "t", "g"]
        press(s, 300, *keys[i:], ESC, gap=100); s.call("tank_control_panel"); pause(s, 40000)
    stock(s, 4, fuel_tank=2); current(s, 4); press(s, 300, "f", LEFT, LEFT, ESC, gap=200); s.call("tank_control_panel"); pause(s, 9000)
    for i in range(6):
        stock(s, i, auto_defense=i & 1, force_shield=1); player(s, i, computer_type=0)
    for k in range(3):
        press(s, 300 + 6500 * k, "s", "s", "e", "p", ESC, gap=700)
    s.call("auto_defense_setup"); pause(s, 9000)


@scene(start=ready(types=[0, 0, 7], tanks=(0, 5, 2), cfg_status_bar=1))
def human(s):
    """what the keys do in a turn; each turn ends with Enter, which only aims in synchronous play"""
    change(s, cfg_play_mode=2, g_fast_mode=0)
    stock(s, 0, w1=5, w3=2, fuel_tank=1, battery=3, parachute=2, contact_trigger=1, heat_guidance=1, mag_deflector=1, shield=1)
    player(s, 0, shield_energy=0)
    for keys in ((LEFT, LEFT, RIGHT, UP, UP, DOWN, 0x49, 0x51, ",", ".", ","), (TAB, TAB, TAB, "2", ESC, "8", ESC),
                 ("b", "p", "p", "-", "s", "s", "e", "g", "g"), ("t", ESC, "f", LEFT, LEFT, ESC, "r", "n", "x")):
        current(s, 0); s.call("draw_player_status", P(0)); t = press(s, 200, *keys, gap=300)
        press(s, t + 500, ENTER); s.call("human_turn"); pause(s, 5000)
    # a held key repeats; with Shift slower; with Alt not at all
    for with_, k in ((None, LEFT), (SHIFT, UP), (0x38, RIGHT), (SHIFT, TAB)):
        t = 200
        for c, up in (((with_, 0),) if with_ else ()) + ((k, 0), (k, 0x80)) + (((with_, 0x80),) if with_ else ()):
            s.key(t, c | up); t += 200
        press(s, 1500, ENTER); s.call("human_turn"); pause(s, 3000)
    # the mouse on the status line
    s.call("draw_player_status", P(0)); areas = [struct.unpack("<6h", s.m.rd(DG + 0x56AE + 12 * i, 12)) for i in range(11)]
    for buttons in (1, 2):
        for i, (x1, y1, x2, y2, _, _) in enumerate(areas):
            if i in (8, 9) and buttons == 1:
                continue                                # the panel of the fuel waits for keys
            s.call("pointer_set_pos", (x1 + x2) // 2, (y1 + y2) // 2); s.mouse(200, buttons); s.mouse(260, 0)
            press(s, 1500, ESC, ENTER, gap=300); s.call("human_turn"); pause(s, 3000)
    s.call("pointer_set_pos", 100, 200); s.mouse(500, 3); s.mouse(600, 0); s.call("human_turn")


@scene(start=ready("human_turn", types=[0, 1, 3], tanks=(0, 1, 2), cfg_fast_computers=0))
def menu_keys(s):
    """the keys that open the System Menu in a turn, which Esc closes; Ctrl is 1D, Alt 38"""
    change(s, cfg_play_mode=2, g_fast_mode=0)
    for with_, k in ((None, 0x3B), (0x38, 0x1F), (0x1D, 0x2E), (0x1D, 0x10), (0x1D, 0x1F), (None, 0x10)):
        current(s, 0); s.call("draw_player_status", P(0)); t = 200
        for c in ([with_] if with_ else []) + [k, k | 0x80] + ([with_ | 0x80] if with_ else []):
            s.key(t, c); t += 50
        press(s, 1500, ESC, ENTER, ENTER, gap=800); s.call("human_turn"); pause(s, 3000)


@scene(start=ready(cfg_talking_tanks=2, cfg_talk_probability=100, cfg_fast_computers=0))
def talking(s):
    m = s.m
    for i in range(6):
        for n in range(4):
            s.call("say_attack_comment", P(i)); s.call("say_die_comment", P(i))
    change(s, cfg_talk_probability=50, cfg_talk_delay=3); player(s, 0, x=12); player(s, 5, x=350)
    for n in range(60):
        s.call("say_attack_comment", P(n % 6)); s.call("say_die_comment", P(n % 6))
    for i in (0, 1):                                    # a human as the target: sometimes a request to register
        change(s); m.wr(DG + DATA["g_players"] + 0xCA * (i * 4 + 1) + 0xAE, struct.pack("<I", far_ptr(DATA["g_players"] + 0xCA * 3)))
    change(s, cfg_talk_probability=100, cfg_talk_delay=1)
    for n in range(150):
        s.call("say_attack_comment", P(n % 2 * 4 + 1))
    change(s, g_fast_mode=1); s.call("say_die_comment", P(1)); change(s, g_fast_mode=0, cfg_talking_tanks=0); s.call("say_die_comment", P(1))


def round_scene(name, *args, types=(1, 7, 3), tanks=(0, 3, 5), keys=None, **settings):
    """a whole round, compared at each shot; `keys` presses the keys of the human players"""
    def play(s):
        change(s); s.patience = 600 * 10**9; files = []; line = len(s.lines) + 1   # behind the first `load`
        s.m.hook("fire_weapon", lambda m: files.append(s.dump()))
        if keys:
            keys(s)
        s.load(); line = len(s.lines); s.call(name, *args)
        s.lines.insert(line, "shots " + " ".join(files))
        print("    %d shots" % len(files))
    play.__name__ = "round_" + "_".join([name.split("_")[-1 if name.startswith("play") else 0]] + ["".join(map(str, types))])
    scene(start=ready(name, types=list(types), tanks=tanks, **settings))(play)


round_scene("sequential_round_loop", types=(1, 1), tanks=(0, 1))
round_scene("sequential_round_loop")
round_scene("play_round_synchronous", 0, cfg_play_mode=2)
round_scene("play_round_simultaneous", cfg_play_mode=1)


def held_keys(s):
    """the keys of a player for a simultaneous round; each is held for some time"""
    m = s.m; codes = (LEFT, RIGHT, UP, DOWN, ENTER, TAB); m.wr(DG + at("g_player_keys"), bytes(codes))
    stock(s, 0, w1=9, w3=5, w5=5)
    # in the oracle keys come only when the game asks for one; here the interrupt puts them into the table that is read next
    m.hook("simultaneous_poll_players", lambda m: m.poll_keys() if m.events and m.events[0][0] <= m.now() else None)
    t = 50
    for n in range(48):
        for k, hold in ((codes[n % 4], 40 + 23 * (n % 5)), (codes[5], 30), (codes[4], 30)):
            s.key(t, k); s.key(t + hold, k | 0x80); t += hold + 20


def one_human(s):
    """aims, takes another weapon and is ready, again and again"""
    stock(s, 0, w1=9, w3=5); t = 200
    for n in range(12):
        t = press(s, t, *([UP, LEFT, LEFT][: 1 + n % 3]), TAB, ENTER, gap=100) + 2500


round_scene("play_round_simultaneous", types=(0, 1, 7), tanks=(0, 3, 5), keys=held_keys, cfg_play_mode=1)


def two_keyboards(s):
    """two players, each with six keys of their own, at the same time"""
    m = s.m; sets = ((LEFT, RIGHT, UP, DOWN, ENTER, TAB), tuple(KEY[c] for c in "adwsqe"))
    for i, codes in enumerate(sets):
        m.wr(DG + at("g_player_keys") + 12 * i, bytes(codes)); stock(s, i, w1=9, w3=5)
    m.hook("simultaneous_poll_players", lambda m: m.poll_keys() if m.events and m.events[0][0] <= m.now() else None)
    events = []
    for i, codes in enumerate(sets):
        t = 50 + 37 * i
        for n in range(48):
            for k, hold in ((codes[(n + i) % 4], 40 + 23 * ((n + 2 * i) % 5)), (codes[5], 30), (codes[4], 30)):
                events += [(t, k), (t + hold, k | 0x80)]; t += hold + 25
    # in the end Mass Kill, because two players who do nothing play for ever
    end = max(events)[0] + 500
    events += [(end + 700 * i + up, k | (0x80 if up else 0)) for i, k in enumerate((0x3B, KEY["m"], KEY["y"])) for up in (0, 100)]
    for t, k in sorted(events):
        s.key(t, k)
    # When the last computer player is dead, the original goes on with number -1 of its list and crashes (bug 41). Leave that out.
    def no_computer(m):
        i = m.g("g_simul_computers")
        if m.g("g_simul_computer_count") == 1 and not struct.unpack("<h", m.rd(DG + DATA["g_players"] + 0xCA * i + OFFSETS["alive"], 2))[0]:
            m.set("g_simul_computer_count", 0); m.set("g_simul_computer_turn", 0); m.ret()
    m.hook("simultaneous_computer_step", no_computer)


round_scene("play_round_simultaneous", types=(0, 0, 7), tanks=(0, 3, 5), keys=two_keyboards, cfg_play_mode=1)
round_scene("play_round_synchronous", 0, types=(0, 1, 2), tanks=(0, 3, 5), keys=one_human, cfg_play_mode=2)
