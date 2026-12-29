"""Compare saved levels with the originals and name the object behind every changed byte.
Usage: python compare_levels.py ORIGINAL_FOLDER SAVED_FOLDER
"""
import sys
from collections import Counter, defaultdict
import kwn

orig, saved = sys.argv[1:3]
game = kwn.load_game(orig + "/GAME.KWN")
total = Counter()
for n in kwn.levels(orig):
    A = kwn.load_level(orig, n, game)
    B = kwn.load_level(saved, n, game)
    same_str = sum(a.data == b.data for a, b in zip(A.sectors, B.sectors))
    a, b = A.lvl.data, B.lvl.data
    print(f"LVL{n:03}: size {len(a)} -> {len(b)}, sectors identical {same_str}/{len(A.sectors)}", end="")
    if len(a) != len(b):
        print("  SIZE DIFFERS, comparing object by object")
        ao = {(o.cat, o.cls, o.index, o.kind): o.bytes for o in A.lvl.objects}
        for o in B.lvl.objects:
            if ao.get((o.cat, o.cls, o.index, o.kind)) != o.bytes:
                print("   ", o.label())
        continue
    diffs = [i for i in range(len(a)) if a[i] != b[i]] if a != b else []
    print(f", {len(diffs)} bytes differ")
    spans = sorted([(o.start, o.end, o) for o in A.lvl.objects] + [(s, e, d) for s, e, d in A.lvl.regions], key=lambda t: t[0])
    hits = defaultdict(list)
    si = 0
    for p in diffs:
        while si < len(spans) and spans[si][1] <= p:
            si += 1
        if si < len(spans) and spans[si][0] <= p:
            hits[spans[si][2]].append(p - spans[si][0])
        else:
            hits["(offset field between objects)"].append(p)
    for k, off in hits.items():
        name = k if isinstance(k, str) else k.label()
        total[k if isinstance(k, str) else f"({k.cat},{k.cls})"] += len(off)
        base = 0
        if not isinstance(k, str):
            base = k.start
        elif k[0] != "(":
            base = next(s for s, e, d in A.lvl.regions if d == k)
        print(f"    {name}: {len(off)} bytes, first at +0x{off[0]:X}, last +0x{off[-1]:X}")
        s = base + (off[0] & ~3)
        print(f"        was {a[s:s+16].hex(' ')}\n        now {b[s:s+16].hex(' ')}")
print("\nTotals:", dict(total))
