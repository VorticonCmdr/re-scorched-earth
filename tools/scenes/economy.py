"""Players, teams, money, items, prices and the files that hold them."""
import random
import struct

from oracle import LOAD
from oracle_scenes import D, DATA, DG, L, P, T, far_ptr, game, scene

FOPEN, FCLOSE, NEW = (LOAD, 0x45A2), (LOAD, 0x40D0), 0x9FF00
WHO, NAME = "SCORCH.MKT", "T.SAV"


def big(s, name, who):
    """a function that returns a big number: the words, highest first"""
    m = s.m
    m.call(name, "II", (NEW >> 4) << 16, far_ptr(DATA["g_players"] + 0xCA * who if isinstance(who, P) else DATA["g_teams"] + 0x16 * who))
    ptr = lambda a: (lambda o, g: g * 16 + o)(*struct.unpack("<HH", m.rd(a, 4)))
    record = ptr(NEW); n = struct.unpack("<H", m.rd(record + 4, 2))[0]
    s.line("big %s %s%d = %s" % (name, "p" if isinstance(who, P) else "t", who, m.rd(ptr(record), 2 * n).hex()))


def text(s, name, *a):
    """a function that returns a text"""
    m = s.m; r = m.call(name, "Ih", far_ptr(DATA["g_players"] + 0xCA * a[0]), a[1])
    s.line("text %s p%d %d = $%s" % (name, *a, m.cstr(r[1] * 16 + r[0]).hex()))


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
