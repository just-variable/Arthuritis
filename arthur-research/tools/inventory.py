"""List every class found in the files: how many objects, where, how big, and what the editor knows.
Usage: python inventory.py GAME_FOLDER > ../out/inventory.txt
"""
import sys
from collections import defaultdict
import classinfo
import kwn

folder = sys.argv[1]
reg, _ = classinfo.arthur_classes()
other = classinfo.other_names()
game = kwn.load_game(folder + "/GAME.KWN")
st = defaultdict(lambda: dict(n=0, bytes=0, levels=set(), sizes=set(), lsizes=set(), glob=0, names=[], inst=set(), str=0, gb=False))
nums = kwn.levels(folder)
for o in game.objects:
    s = st[(o.cat, o.cls)]
    s["glob"] += 1
    if o.name and len(s["names"]) < 3: s["names"].append(o.name)
for n in nums:
    L = kwn.load_level(folder, n, game)
    for k, v in L.classes.items():
        if v["n"] or v["globs"]:
            st[k]["gb"] |= bool(v["globByte"])
    for o in L.objects():
        s = st[(o.cat, o.cls)]
        s["levels"].add(n)
        if o.kind == "global":
            s["lsizes"].add(o.size); continue
        s["inst"].add(L.classes[(o.cat, o.cls)]["inst"])
        s["n"] += 1; s["bytes"] += o.size; s["sizes"].add(o.size); s["str"] += o.sector != -1
        if o.name and len(s["names"]) < 3 and o.name not in s["names"]: s["names"].append(o.name)

def rng(x): return "-" if not x else (str(min(x)) if len(x) == 1 else f"{min(x)}-{max(x)}")
print("mode: full = all fields listed, tail = ends in raw bytes, raw = not registered")
for mode in ("raw", "tail", "full"):
    rows = [(k, s) for k, s in st.items() if (reg[k]["mode"] if k in reg else "raw") == mode]
    print(f"\n== {mode}: {len(rows)} classes, {sum(s['n'] for _, s in rows)} level objects, {sum(s['glob'] for _, s in rows)} globals, {sum(s['bytes'] for _, s in rows)} bytes")
    print("id | category | name in source | objects | in STR | globals | levels | size | level-data size | storage | uuid | example names")
    for k, s in sorted(rows, key=lambda r: (-r[1]["n"], r[0])):
        nm = reg[k]["name"] if k in reg else "/".join(other.get(k, ["?"]))
        print(f"({k[0]},{k[1]}) | {kwn.CATEGORIES[k[0]]} | {nm} | {s['n']} | {s['str']} | {s['glob']} | {len(s['levels'])} | {rng(s['sizes'])} | {rng(s['lsizes'])} | {','.join(kwn.INST[i] for i in sorted(s['inst'])) or '-'} | {'yes' if s['gb'] else 'no'} | {' ; '.join(s['names'])[:110]}")
missing = [k for k in reg if k not in st]
print(f"\n== registered but never present: {len(missing)}")
print(", ".join(f"({k[0]},{k[1]}) {reg[k]['name']}" for k in sorted(missing)))
