#!/usr/bin/env python3
"""Plays rounds between computer players in the original program and prints a hash of the final picture.

    oracle_round.py [seed] [types] [picture.png]        e.g. oracle_round.py 1 1111 round.png
types: one digit for each player, 1 Moron, 2 Shooter, 3 Poolshark, 4 Tosser, 5 Chooser, 6 Spoiler, 7 Cyborg
"""
import hashlib, sys
from oracle import *

seed = int(sys.argv[1]) if len(sys.argv) > 1 else 1
types = [int(c) for c in (sys.argv[2] if len(sys.argv) > 2 else "1111")]
m = Machine(seed=seed); shots = []
m.hook("fire_shot", lambda m: shots.append(m.args("4h")))
play_round(m, types, settings=dict(cfg_fast_computers=1))
print("seed %d: %d shots, %.2f s of game time, picture %s" % (
    seed, len(shots), m.now() / 1e9, hashlib.sha256(m.rd(0xA0000, 0x40000) + bytes(m.dac)).hexdigest()[:16]))
if len(sys.argv) > 3:
    m.png(sys.argv[3])
