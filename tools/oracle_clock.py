#!/usr/bin/env python3
"""Compares the virtual clock of oracle.py with the original in DOSBox (through the DOSBox bridge's web interface).

    oracle_clock.py dosbox out.json [seed] [types] [speed]   plays a round in DOSBox, which must be at a prompt with
                                                             the game on drive E:
    oracle_clock.py oracle out.json [seed] [types] [speed]   the same round in oracle.py

Both write the time of each event. The seed, the players and (if given) the result of measure_mips are the same."""
import base64, json, struct, sys, time, urllib.parse, urllib.request
import oracle
from oracle import FN, DATA, STUB

EVENTS = ["setup_round_environment", "place_tanks", "sequential_round_loop", "computer_turn", "fire_shot", "detonate_shot",
          "settle_after_shot", "settle_dirt", "tank_dies", "explode", "death_siren", "death_flames", "death_melt", "death_static_ball", "tank_fly_apart",
          "death_star_burst", "funky_explode", "drop_tanks", "draw_nuke_blast", "hostile_sky_event", "show_rankings"]
# places inside of functions: from here to the end of a blast nothing waits for the screen
FN["blast_drawing"] = (0x4D1E, 0x186); EVENTS.append("blast_drawing")
how, out = sys.argv[1:3]
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
types = [int(c) for c in (sys.argv[4] if len(sys.argv) > 4 else "1111")]
speed = int(sys.argv[5]) if len(sys.argv) > 5 else 0
LIMIT = 90                      # events; a round can go on for ever


def from_oracle():
    m = oracle.Machine(seed=seed); log = []
    def event(name):
        def f(m):
            m.now(); log.append([name, m.now() / 1e9, m.g("g_machine_speed", "<i"), list(m.count), m.extra, m.g("g_random_index"), m.args("4h")])
        return f
    for n in EVENTS:
        m.hook(n, event(n))
    loops = []
    m.hook((0x2A4A, 0x11D), lambda m: loops.append(struct.unpack("<i", m.rd(m.reg(oracle.UC_X86_REG_SS) * 16 + m.reg(oracle.UC_X86_REG_BP) - 8, 4))[0]))
    s = dict(cfg_fast_computers=0)
    if speed:
        s["g_machine_speed"] = speed
    oracle.play_round(m, types, settings=s)
    return log, loops


class Dosbox:
    url = "http://127.0.0.1:8386/api/v1/"
    def req(self, method, path, body=None, **q):
        r = urllib.request.Request(self.url + path + ("?" + urllib.parse.urlencode(q) if q else ""), method=method,
                                   data=None if body is None else json.dumps(body).encode(), headers={"Content-Type": "application/json", "Accept": "application/json"})
        with urllib.request.urlopen(r, timeout=40) as f:
            return json.load(f)
    def rd(self, a, n):
        r = self.req("GET", "memory/%d/%d" % (a, n)); return base64.b64decode(r["memory"]["data"])
    def wr(self, a, b): self.req("PUT", "memory/%d" % a, {"data": base64.b64encode(b).decode()})
    def brk(self, seg, off): return self.req("POST", "debug/breakpoints", {"type": "execute", "segment": seg, "offset": off})
    def stop(self, since, limit=600):
        t = time.time()
        while time.time() - t < limit:
            r = self.req("GET", "debug/wait", since_stop_id=since, timeout_ms=15000)
            if r["satisfied"]:
                return r
        raise RuntimeError("no stop")
    def go(self): return self.req("POST", "debug/continue")["resumed_from_stop_id"]
    def type(self, s): self.req("POST", "input/type", {"text": s})


def from_dosbox():
    d = Dosbox(); log = []; loops = []
    if not d.req("GET", "status")["is_shell"] or d.req("GET", "debug/breakpoints")["count"]:
        sys.exit("DOSBox is in use")
    since = d.req("GET", "debug/status").get("stop", {}).get("stop_id", 0)
    try:
        d.req("POST", "debug/breakpoints", {"type": "interrupt", "int": 0x21, "ah": 0x30, "once": True})
        d.type("e:\nscorch\n")
        s = d.stop(since); base = s["registers"]["cs"]              # the start of the C runtime, 1000:0 in Ghidra
        head = d.rd(base * 16, 16); want = oracle.Machine().rd(0x10000, 16)
        if head[4:] != want[4:]:
            sys.exit("not SCORCH.EXE at %04x: %s" % (base, head.hex()))
        live = lambda seg: seg - 0x1000 + base
        ds = live(oracle.DS) * 16
        at = {}
        for n in EVENTS + ["random_init", "run_main_menu", "player_setup_run"]:
            g, o = FN[n]; d.brk(live(g), o); at[live(g) * 16 + o] = n
        d.brk(live(0x2A4A), 0x11D); at[live(0x2A4A) * 16 + 0x11D] = "loops"
        word = lambda n, f="<h": struct.unpack(f, d.rd(ds + DATA[n], struct.calcsize(f)))
        put = lambda n, v, f="<h": d.wr(ds + DATA[n], struct.pack(f, v))
        far = lambda n: struct.pack("<HH", FN[n][1], live(FN[n][0]))
        base_t = None; last = 0; total = 0
        while True:
            s = d.stop(d.go()); r = s["registers"]; here = r["cs"] * 16 + (r["eip"] & 0xFFFF); n = at.get(here)
            sp = r["ss"] * 16 + (r["esp"] & 0xFFFF); t = word("g_timer_ticks", "<H")[0]
            total += (t - last) & 0xFFFF; last = t; slow = struct.unpack("<I", d.rd(0x46C, 4))[0]
            if n == "random_init":
                d.wr(sp + 4, struct.pack("<H", seed))
            elif n == "run_main_menu":
                put("cfg_maxplayers", len(types)); put("cfg_fast_computers", 0)
                if speed:
                    put("g_machine_speed", speed, "<i")
                d.wr(here, b"\xcb")
            elif n == "player_setup_run":
                o, g = word("g_current_player", "<HH"); a = g * 16 + o
                i = struct.unpack("<h", d.rd(a + 0xA0, 2))[0]
                d.wr(a + 0x22, struct.pack("<h", types[i])); d.wr(a, struct.pack("<h", i % 6))
                name = (r["eip"] & 0xFFFF) + 0x40
                d.wr(here + 0x40, b"Player %d\0" % (i + 1))
                cur = DATA["g_current_player"]
                code = b"\x0e" + b"\x68" + struct.pack("<H", name) + b"\xff\x36" + struct.pack("<H", cur + 2) + b"\xff\x36" + \
                       struct.pack("<H", cur) + b"\x9a" + far("player_set_name") + b"\x83\xc4\x08\xcb"
                d.wr(here, code)
            elif n == "loops":
                loops.append(struct.unpack("<i", d.rd(r["ss"] * 16 + (r["ebp"] & 0xFFFF) - 8, 4))[0])
            else:
                log.append([n, total * 327 / 1193182, word("g_machine_speed", "<i")[0], slow, word("g_random_index")[0], struct.unpack("<4h", d.rd(sp + 4, 8))])
                json.dump(dict(log=log, loops=loops), open(out, "w"))
                if n == "show_rankings" or len(log) == LIMIT:
                    d.wr(here, b"\x9a" + far("quit_program")); break
    finally:
        d.req("DELETE", "debug/breakpoints")
        if d.req("GET", "debug/status").get("debugging"):
            d.go()
    time.sleep(2); d.type(" "); time.sleep(2); d.type("c:\n")
    return log, loops


def leave():
    """ends a game that this script has started and not finished"""
    d = Dosbox(); base = d.req("GET", "debug/status")["stop"]["registers"]["ds"] - 0x4F38; sid = d.req("GET", "debug/status")["stop"]["stop_id"]
    g, o = FN["kb_poll_key"]; d.brk(g - 0x1000 + base, o); 
    if d.req("GET", "debug/status")["debugging"]:
        d.go()
    d.stop(sid, 30)
    g2, o2 = FN["quit_program"]
    if d.rd(base * 16, 16)[4:] != oracle.Machine().rd(0x10000, 16)[4:]:
        sys.exit("SCORCH.EXE is not at %04x" % base)
    d.wr((g - 0x1000 + base) * 16 + o, b"\x9a" + struct.pack("<HH", o2, g2 - 0x1000 + base))
    d.req("DELETE", "debug/breakpoints"); d.go(); time.sleep(3); d.type(" ")


if how == "leave":
    leave(); sys.exit()
log, loops = from_oracle() if how == "oracle" else from_dosbox()
json.dump(dict(log=log, loops=loops), open(out, "w"))
print(how, "loops", loops, "events", len(log))
for e in log[:8] + log[-2:]:
    print("  %-26s %9.3f s  speed %d  %s" % (e[0], e[1] - log[0][1], e[2], e[-1] if e[0] == "fire_shot" else ""))
