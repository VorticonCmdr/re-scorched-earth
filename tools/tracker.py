#!/usr/bin/env python3
"""Update the tracker in RECONSTRUCTION.md from the OBJs of the last rebuild:
the total, and "n/m" with a short note for each module named on the command line.

    python3 tools/tracker.py [module "note" ...]
"""
import contextlib, io, re, sys, collections
import rebuild as R

f = io.StringIO()
with contextlib.redirect_stdout(f):
    R.check([], True)
out = f.getvalue()
ok = collections.defaultdict(set)
for m in re.finditer(r"^ok\s+(\S+)\s+\S+\s+([0-9a-f]{4}):([0-9a-f]{4}) ", out, re.M):
    ok[m[1]].add((m[2], m[3]))
total = collections.Counter(a.split(":")[0] for a, n in R.symbols().values())
n, size, bad = re.search(r"(\d+) functions byte-exact, (\d+) bytes; (\d+) not", out).groups()
p = "RECONSTRUCTION.md"; s = open(p).read()
s, k = re.subn(r"\*\*\d+ functions,\n[\d,]+ bytes, \d+ differences\*\*",
               "**%s functions,\n%s bytes, %s differences**" % (n, format(int(size), ","), bad), s)
assert k == 1
args = sys.argv[1:]
lines = s.split("\n")
for name, note in zip(args[::2], args[1::2]):
    seg = collections.Counter(a for a, _ in ok[name]).most_common(1)[0][0]
    have = sum(1 for a, _ in ok[name] if a == seg)
    row = "| %s (`%s`) | %d/%d%s | %s |" % (name, seg, have, total[seg],
                                            " COMPLETE" if have == total[seg] else "", note)
    at = [i for i, l in enumerate(lines) if re.match(r"\| %s \(`" % name, l)]
    if at:
        lines[at[0]] = row
    else:
        last = max(i for i, l in enumerate(lines) if re.match(r"\| \w+ \(`[0-9a-f]{4}`\)", l))
        lines.insert(last + 1, row)
    print(row)
open(p, "w").write("\n".join(lines))
print(n, "functions,", size, "bytes,", bad, "not matching")
