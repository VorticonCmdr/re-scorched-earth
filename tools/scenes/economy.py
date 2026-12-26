"""Players, teams, money, items, prices and the files that hold them."""
import random
import struct

from oracle import FN, LOAD
from oracle_scenes import D, DATA, DG, L, P, T, far_ptr, game, scene

FOPEN, FCLOSE, NEW = (LOAD, 0x45A2), (LOAD, 0x40D0), 0x9FF00
WHO, NAME = "SCORCH.MKT", "T.SAV"


def big(s, name, who):
    """a function that returns a big number: the words, highest first"""
    m = s.m
    m.call(name, "II", (NEW >> 4) << 16, far_ptr(DATA["g_players"] + 0xCA * who if isinstance(who, P) else DATA["g_teams"] + 0x16 * who))
    ptr = lambda a: (lambda o, g: g * 16 + o)(*struct.unpack("<HH", m.rd(a, 4)))
    record = ptr(NEW); n = struct.unpack("<H", m.rd(record + 4, 2))[0]
    s.line("big %s %s%d = %s" % (name, "p" if isinstance(who, P) else "m", who, m.rd(ptr(record), 2 * n).hex()))


def text(s, name, *a):
    """a function that returns a text"""
    m = s.m; r = m.call(name, "Ih", far_ptr(DATA["g_players"] + 0xCA * a[0]), a[1])
    s.line("type_name %s p%d %d = $%s" % (name, *a, m.cstr(r[1] * 16 + r[0]).hex()))


def put(s, name, data):
    s.m.files[name] = bytearray(data); s.line("put %s $%s" % (name, bytes(data).hex()))


def file(s, name):
    s.line("file %s = %s" % (name, "$" + bytes(s.m.files[name]).hex() if name in s.m.files else "none"))


def farstr(s, at, t):
    s.m.wr(at, t + b"\0"); return (at >> 4) << 16 | at & 15


def with_file(s, name, mode, f, p):
    m = s.m; r = m.call(FOPEN, "II", farstr(s, NEW, name.encode()), farstr(s, NEW + 0x20, mode)); fp = r[1] << 16 | r[0]
    m.call(f, "II", far_ptr(DATA["g_players"] + 0xCA * p), fp); m.call(FCLOSE, "I", fp)
    s.line("%s p%d %s" % (f, p, name))


def check(s):
    """compares everything before Python changes the memory: the load after it would hide a difference"""
    if not s.stale:
        s.compare(); s.stale = True


def change(s, **v):
    check(s); s.set(**v)


def set_p(s, i, offset, value, f="<h"):
    """a field of a player"""
    check(s); s.m.wr(DG + DATA["g_players"] + 0xCA * i + offset, struct.pack(f, value))


def stock(s, i, item, n):
    check(s); m = s.m; o, g = struct.unpack("<HH", m.rd(DG + DATA["g_players"] + 0xCA * i + 0xB2, 4))
    m.wr(g * 16 + o + 2 * item, struct.pack("<h", n))


def all_players(s, n=10, **settings):
    change(s, cfg_maxplayers=n, **settings)
    for i in range(n):
        s.call("player_init", P(i), i); s.call("player_set_name", P(i), b"Player %d" % i)
    s.call("init_teams")


@scene
def players(s):
    all_players(s); r = random.Random(1)
    for n in (b"  Bob  ", b"", b"\t \n", b"Bob", b" Ann B. \t", b"x"):
        s.call("player_set_name", P(3), n); s.call("team_set_name", T(3), n)
    for i in range(10):
        s.call("player_start_round", P(i))
    change(s, cfg_sound=1)
    for i, (hp, most) in enumerate(((100, 100), (57, 100), (0, 100), (-30, 100), (1, 100))):
        set_p(s, i, 0xA2, hp, "<i"); set_p(s, i, 0xA6, most, "<i")
        s.call("player_update_max_power", P(i))
        for d in (-10, 30, 1000, -2000, 5):
            s.call("player_change_power", P(i), d)
    tank = s.m.g("g_item_fuel_tank")
    for i in range(20):
        p = i % 10
        stock(s, p, tank, r.randrange(4)); s.call("player_fuel", P(p))
        s.call("player_use_fuel", P(p), r.randrange(25)); s.call("player_fuel", P(p))
    for i in range(10):
        set_p(s, i, 0, i % 7); set_p(s, i, 0x98, i - 1); s.call("tank_can_move", P(i))
        s.call("player_use_magnet", P(i)); s.call("player_get_mag_charge", P(i)); s.call("player_shield_percent", P(i))
        shield = i % 5 + 1
        set_p(s, i, 0xC6, far_ptr(DATA["g_shield_types"] + 16 * shield), "<I")
        for e in (1, 50, 99, 100, 149, 199, 200):
            set_p(s, i, 0x96, e); s.call("player_shield_percent", P(i)); s.call("player_get_mag_charge", P(i))
        s.call("player_set_mag_charge", P(i), i - 3)
    change(s, cfg_status_bar=0); heat = s.m.g("g_item_heat_guidance")
    stock(s, 2, heat, 2); set_p(s, 2, 0x9A, heat)
    for i in range(4):
        s.call("player_use_guidance", P(2))
    s.call("player_set_guidance", P(2), heat); s.call("player_set_palette")
    set_p(s, 4, 0x96, 0); s.call("tank_falls_dead", P(4))


@scene
def friends(s):
    all_players(s); r = random.Random(2)
    for i in range(10):
        s.call("player_start_round", P(i))
    for mode in range(4):
        change(s, cfg_team_mode=mode); s.call("init_teams"); s.call("teams_valid"); s.call("count_team_members")
        for n in range(8):
            for i in range(10):
                set_p(s, i, 0x30, r.randrange((1, 2, 3, 10)[n % 4])); set_p(s, i, 0x18, r.randrange(3) > 0)
            s.call("teams_valid"); s.call("count_team_members"); s.call("count_living_teams")
            for i in range(6):
                s.call("is_enemy", P(r.randrange(10)), P(r.randrange(10)))


@scene
def money(s):
    r = random.Random(3)
    all_players(s, 10, cfg_initial_cash=0)
    for n in range(12):
        mode, scoring = n % 4, n % 3
        change(s, cfg_team_mode=mode, cfg_scoring=scoring); s.m.set("cfg_interest_rate", r.choice((0.0, 0.05, 0.3, 0.123)), f="<d")
        s.m.set("cfg_initial_cash", r.choice((0, 30000, 1000000, 70000)), f="<i")
        players = (10, 2, 7)[n // 4 % 3]; change(s, cfg_maxplayers=players)
        if n % 8 == 0 or mode == 2:
            for i in range(players):
                s.call("player_init", P(i), i)
        s.call("init_teams"); living = 0
        for i in range(players):
            alive = r.randrange(4) > 0; living += alive
            set_p(s, i, 0x18, alive); set_p(s, i, 0x30, r.randrange(min(3, players)))     # a team is below MAXPLAYERS, as in the game
            set_p(s, i, 0xA2, r.randrange(-20, 101), "<i")
            set_p(s, i, 0x96, r.randrange(200))
            for k in range(6):
                stock(s, i, r.randrange(1, 48), r.randrange(12))
        change(s, g_living_players=living); s.call("count_team_members")
        for i in range(12):
            a, b = P(r.randrange(players)), P(r.randrange(players))
            s.call("award_damage", a, b, L(r.randrange(101)), r.randrange(3)); s.call("award_kill", b, a); s.call("award_kill", a, a)
            s.call("award_money", a, L(r.randrange(-100000, 10 ** r.randrange(5, 9))))
            s.call("player_add_cash", b, L(r.choice((-1, 1)) * r.randrange(10 ** r.randrange(1, 9))))
            s.call("player_compare_rank", a, b); s.call("team_compare_rank", T(int(a)), T(int(b)))
        if living:
            s.call("award_survivors")
        s.call("award_round_win"); s.call("pay_interest"); s.call("pay_interest")
        for i in range(players):
            for f in ("player_get_cash", "player_get_interest", "player_get_score"):
                big(s, f, P(i))
            for f in ("team_get_cash", "team_get_interest", "team_get_score"):
                big(s, f, T(i))
            for kind, hidden in ((0, -1), (i % 7 + 1, i % 7), (i % 7 + 1, -2)):
                set_p(s, i, 0x22, kind); set_p(s, i, 0x24, hidden)
                for reveal in (0, 1):
                    text(s, "player_type_name", i, reveal)
            set_p(s, i, 0x22, 0)
        s.load()


@scene
def goods(s):
    r = random.Random(4); m = s.m
    m.wr(DG + DATA["g_weapons"], b"".join(bytes(4) + m.rd(DG + DATA["g_weapons"] + 0x34 * i + 4, 0x30) for i in range(48)))
    s.stale = True; s.call("set_item_names")
    for k in range(30):
        change(s, g_items_dirty=k % 7 == 0, cfg_arms=r.randrange(5), cfg_useless_items=r.randrange(4) == 0,
              cfg_suspend_dirt_inv=r.choice((100, 50)), cfg_tunnelling=r.randrange(2), cfg_trace=r.randrange(2),
              cfg_falling_tanks=r.randrange(2), cfg_play_mode=k % 4, g_mayhem=k % 2)
        if k % 7 == 0:
            change(s, g_weapon_count=0, g_accessory_count=0, g_item_battery=0, g_item_super_mag=0, g_item_no_guidance=0)
        s.call("setup_items")
        for i in range(10):
            s.call("player_init", P(i), i)


@scene
def prices(s):
    r = random.Random(5); m = s.m; w = DG + DATA["g_weapons"]
    def sell():
        check(s)
        for i in range(48):
            m.wr(w + 0x34 * i + 0x1E, struct.pack("<h", r.choice((0, 0, 1, 2, 7, 40))))
    change(s, cfg_arms=4, cfg_maxplayers=3); s.call("setup_items"); s.call("save_market"); file(s, WHO)
    change(s, cfg_free_market=1); m.files.pop(WHO, None); s.line("put %s none" % WHO); s.call("load_market"); s.call("save_market"); file(s, WHO)
    for k in range(40):
        change(s, cfg_maxplayers=k % 9 + 2, cfg_free_market=k != 5); m.set("cfg_interest_rate", r.choice((0.0, 0.05, 0.3, 0.123)), f="<d")
        sell(); s.call("update_market")
    s.call("save_market"); file(s, WHO); good = bytes(m.files[WHO])
    odd = bytearray(good)
    for i, price in enumerate((0, 1, 39, 40, 41, 40000, 1000001, -5, 70000, 2147483647)):
        struct.pack_into("<i", odd, 4 + 22 * i, price); struct.pack_into("<h", odd, 8 + 22 * i, i * 9 - 20)
    for data in (good, odd, b"\1" + good[1:], good[:2] + b"\x2f\0" + good[4:], good + b"more"):
        put(s, WHO, data); s.call("load_market"); s.call("update_market"); s.call("save_market"); file(s, WHO)
    change(s, cfg_free_market=0); s.call("load_market")


@scene
def settings_file(s):
    m = s.m
    lines = b"; a comment=1\r\nMAXPLAYERS=4\r\nnothing\r\nSOUND=on\r\n=\r\nEMPTY=\r\nA=b=c\r\nMAXPLAYERS=5\r\nLONG=" + b"x" * 140 + b"\r\nTAIL=1\r\nLAST=7"
    def open_(name):
        r = m.call("config_open", "I", farstr(s, NEW, name)); s.line("config_open $%s = %d" % (name.hex(), r[0]))
    def get(*keys):
        for k in keys:
            r = m.call("config_get_value", "I", farstr(s, NEW, k)); s.line("config_get_value $%s = $%s" % (k.hex(), m.cstr(r[1] * 16 + r[0]).hex()))
    open_(b"none.cfg"); get(b"A"); put(s, "MY.CFG", lines); open_(b"my.cfg")
    get(b"MAXPLAYERS", b"SOUND", b"MAXPLAYERS", b"MAXPLAYERS", b"SOUND", b"sound", b"EMPTY", b"A", b"nothing", b"", b"LONG", b"TAIL", b"LAST", b"SOUND")
    get(b"; a comment"); s.call("config_close"); get(b"SOUND"); s.call("config_open_file", b"rt")
    for name in (b"my.cfg", b"plain", b"new.cfg"):
        put(s, "PLAIN", b"old\r\n") if name == b"plain" else None
        open_(name)
        for i in range(2):
            r = m.call("config_create"); m.call(FCLOSE, "I", r[1] << 16 | r[0]); s.line("config_create = %d" % (r != (0, 0)))
            for n in ("MY.CFG", "MY.BAK", "PLAIN", "PLAIN.BAK", "NEW.CFG", "NEW.BAK"):
                file(s, n)
    s.call("config_free"); get(b"SOUND")


@scene(start=game([1, 7, 3]))
def saved_players(s):
    for i in range(3):
        with_file(s, NAME, b"ab", "player_save", i)
    file(s, NAME); s.m.files["B.SAV"] = bytearray(s.m.files[NAME]); put(s, "B.SAV", s.m.files[NAME])
    for i in (4, 0, 2):
        put(s, "B.SAV", s.m.files[NAME][:])
        with_file(s, "B.SAV", b"rb", "player_load", i)
    m = s.m; ground = far_ptr(0xDD4C)
    for t in (0, ground, far_ptr(DATA["g_players"] + 0xCA)):
        set_p(s, 1, 0xAE, t, "<I"); m.files.pop(NAME); s.line("put %s none" % NAME)
        with_file(s, NAME, b"ab", "player_save", 1); file(s, NAME); with_file(s, NAME, b"rb", "player_load", 0)


@scene(start=game([1, 7, 3]))
def status_line(s):
    """power and contrast during a turn"""
    change(s, cfg_play_mode=0, g_turn_active=1, cfg_status_bar=1); p = P(1)
    s.m.set("g_current_player", far_ptr(DATA["g_players"] + 0xCA), f="<I"); s.stale = True
    for x in (100, 7, 7, 5000, -1):
        s.call("player_set_power", p, x); s.call("player_set_power", P(0), x)
    for x in range(0, 360, 7):
        s.call("contrast_check_pixel", x, 400)


@scene(start=game([1, 7, 3], until="fire_shot"))
def damage(s):
    """waits for sky, drawtank, simround and statshld"""
    r = random.Random(6)
    for mode in range(3):
        change(s, cfg_play_mode=mode, cfg_scoring=1, cfg_status_bar=mode != 1, g_tanks_settling=0)
        for i in range(12):
            p = P(r.randrange(3)); set_p(s, int(p), 0xA2, r.randrange(1, 101), "<i"); stock(s, int(p), s.m.g("g_item_battery"), i % 3)
            s.call("player_damage", p, r.randrange(-40, 140), i & 1); s.call("player_draw_max_power", p)
    change(s, g_tanks_settling=1); set_p(s, 1, 0xA2, 9, "<i"); set_p(s, 1, 0x96, 30); s.call("player_damage", P(1), 50, 0)
    change(s, cfg_play_mode=0)
    for i in range(30):
        s.call("player_turn_barrel", P(0), 1 if i < 20 else -1)
    for a in ((1, 0), (-1, 0), (1, 90), (-1, 89)):
        s.call("player_set_angle", P(0), *a); s.call("player_turn_barrel", P(0), 1); s.call("player_turn_barrel", P(0), -1)
    change(s, g_auto_defense_panel=0, cfg_status_bar=1); s.call("player_set_guidance", P(0), s.m.g("g_item_heat_guidance"))
    s.call("adjust_tank_contrast")


# --- the screens. What needs dialogs, icons, the sky or the bars waits for those modules (see web/PORTING.md).
SHOP_ROWS = 0xCAC6


def let_run(s, name):
    """`game` stops at this function; from here on it has to run"""
    seg, o = FN[name]; s.m.hooks[seg * 16 + o].clear()


def ready(s, n=3):
    """what the setup screens leave behind: `game` has skipped them"""
    s.call("init_teams")
    for i in range(n):
        s.call("team_set_name", T(i), b"Team %d" % (i + 1))
        kind = struct.unpack("<h", s.m.rd(DG + DATA["g_players"] + 0xCA * i + 0x22, 2))[0]; set_p(s, i, 0x24, kind - 1)


def cash(s, i, amount):
    s.call("player_add_cash", P(i), L(-2000000000)); s.call("player_add_cash", P(i), L(amount))


def turn_of(s, i):
    change(s); s.m.set("g_current_player", far_ptr(DATA["g_players"] + 0xCA * i), f="<I")


def human(s, i, **settings):
    """player i sits at the keyboard and has the turn"""
    turn_of(s, i); set_p(s, i, 0x22, 0); change(s, **settings)


def rows(s, n):
    check(s)
    for i in range(n):
        s.m.wr(DG + SHOP_ROWS + 4 * i, struct.pack("<2h", 14, 40 + 20 * i))
    change(s, g_shop_rows=n)


def order(s, name, *a, count=None):
    """a function that fills a list: `sort_players_by_rank`, `shuffle_ints`"""
    m = s.m; s.line("order %s %s = " % (name, " ".join(map(str, a)))); at = (NEW >> 4) << 16
    if name == "shuffle_ints":
        m.wr(NEW, struct.pack("<%dh" % a[0], *range(a[0]))); m.call(name, "Ih", at, a[0]); n = a[0]
    else:
        n = m.g("cfg_maxplayers"); m.call(name, "Ih", at, *(a or (0,)))
    s.lines[-1] += ",".join(map(str, struct.unpack("<%dh" % n, m.rd(NEW, 2 * n))))


def long(s, name):
    """a function that returns a long"""
    s.line("long %s = " % name); ax, dx, *_ = s.m.call(name); s.lines[-1] += str(struct.unpack("<i", struct.pack("<HH", ax & 0xFFFF, dx & 0xFFFF))[0])


def pair(s, name):
    """a function that gives back two numbers"""
    m = s.m; at = (NEW >> 4) << 16; s.line("pair %s = " % name); m.call(name, "II", at, at | 2)
    s.lines[-1] += "%d,%d" % struct.unpack("<2h", m.rd(NEW, 4))


@scene(start=game([1, 7, 3]))
def buying(s):
    r = random.Random(7); m = s.m
    change(s, cfg_status_bar=0, cfg_arms=4); s.call("setup_items"); human(s, 0); change(s, cfg_maxrounds=10)
    for rate in (0.0, 0.05, 0.3, 1.0):
        for n in (0, 1, 5, 9, 12):
            check(s); m.set("cfg_interest_rate", rate, f="<d"); change(s, g_round=n); long(s, "auto_defense_price")
    s.set(g_shop_player=0); check(s); m.set("g_shop_player", far_ptr(DATA["g_players"]), f="<I")
    s.call("shop_init_header_columns"); s.call("shop_init_header_columns"); s.call("shop_draw_cash")
    for i in range(3):
        cash(s, i, 1000000)
    for k in range(250):
        p = r.randrange(3); item = r.randrange(48)
        if k % 5 == 0:
            stock(s, p, item, r.choice((0, 90, 95, 98, 99)))
        if k % 40 == 39:
            cash(s, p, r.choice((0, 100, 5000, 1000000)))
        s.call("buy_item", P(p), item)
    s.call("update_market"); change(s, g_item_auto_defense=m.g("g_item_auto_defense"))
    for free in (0, 1, 0):
        for k in range(15):
            change(s, cfg_free_market=free, g_sell_item=r.randrange(1, 48), g_sell_quantity=r.randrange(1, 100)); long(s, "sell_offer")


@scene(start=game([1, 7, 3]))
def shop_parts(s):
    human(s, 0, cfg_status_bar=0, cfg_arms=4); s.call("setup_items"); rows(s, 20); m = s.m
    s.call("shop_draw_cursor", 0); s.call("shop_draw_cursor", 19); s.call("shop_move_cursor", 0, 4); s.call("shop_move_cursor", 4, 4)
    change(s, g_shop_first_item=0, g_shop_last_item=-1); s.call("shop_draw_cursor", -1)     # "up" in an empty list
    change(s, g_shop_first_item=0, g_shop_last_item=300); s.call("shop_draw_cursor", -1)
    s.call("shop_erase_rows", 4)
    for i in range(210):
        s.call("shop_animate_palette")
    cash(s, 0, 0); s.call("shop_build_list", 0, P(0)); s.call("shop_build_list", 1, P(0)); s.call("shop_update_cash_bars", P(0))
    s.call("shop_draw_status_bar"); s.call("shop_draw_cash_bar", P(0)); s.call("shop_draw_interest_bar", P(0))
    cash(s, 0, 20000); check(s)
    m.wr(DG + 0xCBAE, struct.pack("<48h", *range(48))); change(s, g_shop_item_count=48)
    for n in (0, 1, 0):
        stock(s, 0, m.g("g_item_auto_defense"), n)
        for row in (0, 5, 20, 47):
            at = (NEW >> 4) << 16; s.line("unaffordable %d = " % row); m.wr(NEW, struct.pack("<h", 0))
            c = m.call("shop_count_unaffordable", "hII", row, at, at | 2)[0]
            s.lines[-1] += "%d,%d,%d" % (c, *struct.unpack("<2h", m.rd(NEW, 4)))


@scene(start=game([1, 7, 3, 2, 5]))
def ranks(s):
    r = random.Random(8); m = s.m
    names = (b"Al", b"A much longer name", b"Bob", b"bob", b"Eve")
    for i, n in enumerate(names):
        s.call("player_set_name", P(i), n); s.call("player_name_taken", P(i))
    for n in range(24):
        change(s, cfg_team_mode=n % 4, cfg_scoring=n % 3, cfg_maxrounds=10, g_round=10 if n % 5 == 0 else 3, cfg_maxplayers=n % 4 + 2)
        for i in range(5):
            set_p(s, i, 0x30, r.randrange(min(3, n % 4 + 2))); set_p(s, i, 0xAC, r.randrange(3))
            s.call("award_money", P(i), L(r.choice((0, 100, 500, -500, 70000))))
            if n % 2:
                s.call("team_set_name", T(i), names[r.randrange(5)])
        s.call("count_team_members"); pair(s, "ranking_column_widths")
        order(s, "sort_players_by_rank", 0); order(s, "sort_players_by_rank", 1); order(s, "sort_teams_by_rank")
        order(s, "shuffle_ints", n % 10 + 1); s.call("any_computer_players")
    for show in (0, 1):
        change(s, g_rankings_show_teams=show); s.call("final_players_shown")
    for t in (-2, 0, 2):
        check(s); m.set("g_rankings_close_time", 0, f="<i"); s.call("rankings_timeout")
        check(s); m.set("g_rankings_close_time", 2147483647, f="<i"); s.call("rankings_timeout")


@scene(start=game([1, 7, 3]))
def setup_parts(s):
    s.set(cfg_sky=6)
    for i in range(3):
        s.call("set_setup_background_palette", P(i)); s.call("final_rotate_palette"); s.call("set_player_palette", P(i))
    s.call("set_all_player_palettes")
    for c in (0, 32, 65, 200, 255, 300):
        s.call("key_has_glyph", c)
    s.call("is_unregistered"); s.call("player_setup_done_enabled")
    for i in range(103):
        s.call("player_setup_idle")
    change(s, g_use_joystick=1); s.call("player_setup_idle"); change(s, g_use_joystick=0)
    pair(s, "reassign_measure_columns"); s.call("reassign_type_width"); s.call("player_set_name", P(1), b"A quite long name"); pair(s, "reassign_measure_columns")
    change(s, cfg_team_mode=0)
    s.call("shop_can_scroll")


@scene(start=game([1, 7, 3]))
def palettes(s):
    """waits for sky"""
    for sky in range(7):
        change(s, cfg_sky=sky); s.call("set_all_player_palettes")


def typed(s, *codes, start=300, step=150):
    """each key goes down and up again"""
    for i, c in enumerate(codes):
        e = [0xE0] if c > 255 else []
        s.key(start + step * i, *e, c & 255); s.key(start + step * i + 60, *e, c & 255 | 0x80)


SPACE, ENTER, TAB, ESC = 0x39, 0x1C, 0x0F, 1
UP, DOWN, LEFT, RIGHT, HOME, END, PGUP, PGDN = (0x100 | c for c in (0x48, 0x50, 0x4B, 0x4D, 0x47, 0x4F, 0x49, 0x51))


@scene(start=game([1, 7, 3]))
def shop_screen(s):
    """waits for dialog, drawicon, simround"""
    human(s, 0, cfg_status_bar=1, cfg_arms=4, cfg_maxrounds=10, g_round=2); s.call("setup_items")
    for i, c in enumerate((60000, 1000, 250000)):
        cash(s, i, c)
    typed(s, SPACE, SPACE, DOWN, DOWN, SPACE, END, SPACE, HOME, UP, UP, PGDN, SPACE, PGUP, PGUP, TAB, SPACE, DOWN, SPACE, PGDN, TAB, UP, SPACE, ENTER, 0x20)
    s.call("human_shopping", P(0), 0)
    cash(s, 0, 300); typed(s, SPACE, UP, DOWN, UP, END, TAB, UP, SPACE, 0x20); s.call("human_shopping", P(0), 1)
    cash(s, 0, 5000); typed(s, *[SPACE] * 30, 0x20); s.call("human_shopping", P(0), 0)


@scene(start=game([1, 7, 3]))
def selling(s):
    """waits for dialog, drawicon, simround"""
    human(s, 0, cfg_status_bar=1, cfg_arms=4, g_shop_header_new=1); s.call("setup_items"); check(s)
    s.m.set("g_shop_player", far_ptr(DATA["g_players"]), f="<I"); s.call("shop_init_header_columns"); s.call("shop_draw_status_bar")
    for item in (3, 20, s.m.g("g_item_parachute")):
        stock(s, 0, item, 12); set_p(s, 0, 0x28, 1)
        typed(s, UP, UP, UP, DOWN, 0x1E); s.call("sell_item_dialog", P(0), item)
        typed(s, UP, 0x13); s.call("sell_item_dialog", P(0), item)
    typed(s, *[UP] * 12, 0x1E); s.call("sell_item_dialog", P(0), item)


@scene(start=game([1, 7, 3], until="fire_shot"))
def inventory_window(s):
    """waits for dialog, drawicon, play, shield, guidance, controlpanel"""
    human(s, 0, cfg_status_bar=1, cfg_play_mode=0, g_turn_active=1)
    for count in (10, 20, 30, 45):
        for i in range(48):
            stock(s, 0, i, 7 if i < count else 0)
        typed(s, RIGHT, DOWN, LEFT, LEFT, UP, UP, END, HOME, PGDN, PGUP, RIGHT, SPACE, ESC); s.call("inventory_panel", P(0), 0)
    for item in ("g_item_battery", "g_item_parachute", "g_item_shield", "g_item_heat_guidance", "g_item_contact_trigger"):
        for i in range(1, 48):
            stock(s, 0, i, 3 if i == s.m.g(item) else 0)
        set_p(s, 0, 0xA2, 60, "<i"); typed(s, RIGHT, SPACE, ESC); s.call("inventory_panel", P(0), 0)


def clicks(s, places, start=1500, step=400):
    """The mouse goes to each place, and a button goes down and up again; returns the time after the last. The key at the
    start: after `game` the first look for a key waits for one."""
    change(s, cfg_mouse_rate=1.0, g_mouse_scale_x=1.0); typed(s, 0x10)
    for i, (x, y, button) in enumerate(places):
        t = start + step * i
        s.mouse(t, 0, -400, -500); s.mouse(t + 20, 0, x, y); s.mouse(t + 40, button); s.mouse(t + 80, 0)
    return start + step * len(places)


@scene(start=game([1, 7, 3]))
def shop_clicks(s):
    """waits for dialog, drawicon, simround"""
    human(s, 0, cfg_status_bar=1, cfg_arms=4, cfg_maxrounds=10, g_round=2); s.call("setup_items")
    items = [(100, 45 + 20 * i) for i in (0, 3, 10, 20, 11, 11, 4, 1)]
    for cash_now, button in ((60000, 1), (3000, 1), (400000, 2)):
        cash(s, 0, cash_now)
        places = items + [(207, 445), (207, 445), (100, 245), (207, 45), (100, 65), (190, 300)]
        typed(s, 0x20, start=clicks(s, [(x, y, button) for x, y in places]) + 500); s.call("human_shopping", P(0), 0)


def click_cells(s, button):
    for i in range(48):
        stock(s, 0, i, 7 if i < 30 else 0)
    t = clicks(s, [(x, y, button) for y in (222, 237, 252, 290) for x in (95, 155, 265)])
    typed(s, ESC, start=t + 500); s.call("inventory_panel", P(0), 0)


@scene(start=game([1, 7, 3], until="fire_shot"))
def inventory_descriptions(s):
    """waits for itemdesc and for what inventory_clicks needs"""
    human(s, 0, cfg_status_bar=1, cfg_play_mode=0, g_turn_active=1); click_cells(s, 2)


@scene(start=game([1, 7, 3], until="fire_shot"))
def inventory_clicks(s):
    """waits for dialog, drawicon, play, shield, guidance, controlpanel"""
    human(s, 0, cfg_status_bar=1, cfg_play_mode=0, g_turn_active=1)
    click_cells(s, 1)
    shields = [s.m.g("g_item_shield"), s.m.g("g_item_parachute"), s.m.g("g_item_battery")]
    for i in range(1, 48):
        stock(s, 0, i, 3 if i in shields else 0)
    set_p(s, 0, 0xA2, 60, "<i"); t = clicks(s, [(x, 245, 1) for x in (130, 160, 190, 220)])
    typed(s, ESC, start=t + 500); s.call("inventory_panel", P(0), 0)


@scene(start=game([1, 7, 3]))
def teams_dialog(s):
    """waits for dialog, drawtank, tankicon"""
    s.call("init_teams"); change(s, cfg_team_mode=1)
    typed(s, 0x10, 2, 3, 3, 4, 2, 2, SPACE, 5, 2, ENTER, start=500, step=300); s.call("configure_teams_dialog")
    t = clicks(s, [(x, y, b) for y in (233, 248, 262) for b in (1, 2) for x in (185, 205, 225, 240)])
    typed(s, 2, 3, 3, SPACE, start=t + 500); s.call("configure_teams_dialog")


@scene(start=game([1, 7, 3]))
def rankings_screen(s):
    """waits for dialog, drawicon, sky, environment, screenwipe, computer"""
    ready(s)
    let_run(s, "show_rankings")
    for n in range(8):
        change(s, cfg_team_mode=n % 4, cfg_maxrounds=10, g_round=9 if n == 1 else 3, g_mass_kill=n == 2, cfg_computers_buy=n % 2, g_leave_game=0)
        for i in range(3):
            set_p(s, i, 0x30, i % 2); set_p(s, i, 0x22, 0 if n % 2 and i == 0 else i + 1); cash(s, i, 100 if n % 4 == 1 else 50000)
        s.call("count_team_members")
        if n % 2:
            typed(s, TAB, TAB, TAB, SPACE, start=1500)
            typed(s, 0x20, start=4000)                   # "Done" in the shop
        else:
            s.key(1900, SPACE | 0x80)                    # nothing happens, but the oracle waits longer for the end
        s.call("show_rankings")


@scene(start=game([1, 7, 3]))
def final_screen(s):
    """waits for dialog, sky"""
    ready(s)
    let_run(s, "show_rankings")
    for n in range(4):
        change(s, cfg_team_mode=n % 4, cfg_maxrounds=3, g_round=3, g_rankings_show_teams=0)
        for i in range(3):
            set_p(s, i, 0x30, i % 2)
        s.call("count_team_members")
        typed(s, *([0x15, 0x31, 0x14, 0x19, 0x10] if n else [0x14, 0x31, 0x10]), start=1500); s.call("show_rankings")


def setup_scene(s, mode):
    change(s, cfg_play_mode=mode, cfg_maxplayers=2, cfg_team_mode=0, g_leave_game=0, g_setup_first_page=1, g_setup_last_page=1)
    keys = [0x1F, 2, 3, 4, 5, 6, 7] if mode == 1 else []
    more = [0x1F, 8, 9, 10, 11, 0x1E, 0x2C] if mode == 1 else []             # `Done` waits for all six keys
    typed(s, 0x30, 0x18, 0x30, ENTER, *keys, 0x17, 0x17, 0x20, TAB, 0x21, ENTER, *more, ENTER, 0x20); s.call("setup_players")


@scene
def player_setup(s):
    """waits for dialog, drawicon, tankicon, drawtank, sky, aiplayer, screenwipe"""
    setup_scene(s, 0)


@scene
def player_setup_keys(s):
    """waits for the same"""
    setup_scene(s, 1)


@scene(start=game([1, 7, 3], until="fire_shot"))
def reassign(s):
    """waits for the same"""
    ready(s)
    change(s, cfg_status_bar=1); turn_of(s, 1)
    typed(s, 2, 2, 0x17, 0x20, 3, TAB, 0x20, 4, 0x31, 0x2D, 0x2D, ENTER, 0x20, ESC, start=2500, step=600); s.call("reassign_players_dialog")


@scene(start=game([1, 7, 3]))
def selling_amount(s):
    """with the mouse; the keys H and P of this window (the scan codes of the arrows) cannot arrive: a dialog turns every capital
    letter into a small one, and looks for the key itself"""
    human(s, 0, cfg_status_bar=1, cfg_arms=4, g_shop_header_new=1); s.call("setup_items"); check(s)
    s.m.set("g_shop_player", far_ptr(DATA["g_players"]), f="<I"); s.call("shop_init_header_columns"); s.call("shop_draw_status_bar")
    more, less, accept, reject = (127, 242, 1), (127, 247, 1), (150, 277, 1), (208, 275, 1)
    for item, places in ((3, [more] * 3 + [less, accept]), (20, [(127, 242, 2)] * 3 + [more] * 4 + [accept]), (3, [more, more, reject])):
        stock(s, 0, item, 12); set_p(s, 0, 0x28, 1); clicks(s, places); s.call("sell_item_dialog", P(0), item)


@scene(start=game([1, 7, 3]))
def shop_buttons(s):
    human(s, 0, cfg_status_bar=1, cfg_arms=4, cfg_maxrounds=10, g_round=2); s.call("setup_items"); cash(s, 0, 60000)
    stock(s, 0, 3, 12)
    typed(s, SPACE, TAB, 0x17, ESC, 0x17, RIGHT, SPACE, 0x1E, ESC, 0x16, ESC, SPACE, 0x20, step=2500); s.call("human_shopping", P(0), 0)
