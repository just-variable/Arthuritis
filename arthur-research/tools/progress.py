"""Check every layout file and show what is left.

Usage:
  python progress.py             table of layouts, totals, and the next 15 classes to do
  python progress.py --all       the whole to-do list
  python progress.py --save      also write ../out/progress.txt
Only this script decides whether a class is done.
"""
import glob
import os
import struct
import sys
from collections import defaultdict
import common
import kwn
import layout

HERE = os.path.dirname(os.path.abspath(__file__))


def todo():
    """Classes that are raw or have a raw tail, with a size-based difficulty and a count of id-like values."""
    reg = common.registered()
    st = defaultdict(lambda: dict(n=0, sizes=set(), hits=0, bytes=0, ids=0))
    for n in kwn.levels(common.GAME):
        L = common.level(n)
        for o in L.objects():
            k = (o.cat, o.cls)
            if o.kind != "object" or (k in reg and reg[k]["mode"] == "full"):
                continue
            s = st[k]
            s["n"] += 1
            s["sizes"].add(o.size)
            s["bytes"] += o.size
            if s["n"] <= 200 and o.size < 5000:
                b = o.bytes
                found = 0
                for i in range(len(b) - 3):
                    v = struct.unpack_from("<I", b, i)[0]
                    if v >> 17 and v != 0xFFFFFFFF and common.target_any(L, v):     # index 0 is too easy to hit by chance
                        found += 1
                s["ids"] += found > 0
    return st


def group(k, s):
    big = max(s["sizes"])
    if big == 0:
        return 9
    if k[0] in (2, 4, 6, 7, 5, 3):
        return 3 if big <= 150 else 4
    if len(s["sizes"]) == 1 and big <= 120:
        return 1
    return 2 if big <= 300 else 5


def main():
    lines = []
    say = lambda t="": (print(t), lines.append(t))
    done, tried = set(), {}
    say("LAYOUT FILES")
    for f in sorted(glob.glob(os.path.join(HERE, "..", "layouts", "*.txt"))):
        k, ok, total, rest, named, size, sus = layout.check(f)
        good = ok == total and total and not rest and not sus
        tried[k] = 1
        if good:
            done.add(k)
        say(f"  {'DONE   ' if good else 'PARTIAL' if ok == total else 'FAILS  '} {common.cname(*k):45} {ok}/{total} objects, {100 * named // max(size, 1)}% of bytes named  [{os.path.basename(f)}]" + (f"  SUSPECT fields: {', '.join(sus)}" if sus else ""))
    st = todo()
    empty = [k for k, s in st.items() if max(s["sizes"]) == 0]
    left = sorted((k for k in st if k not in done and k not in empty), key=lambda k: (group(k, st[k]), -st[k]["n"], k))
    say(f"\nTOTAL: {len(done & set(st))} of {len(st) - len(empty)} classes done. {len(empty)} more hold no bytes in any level.")
    say(f"Objects covered: {sum(st[k]['n'] for k in done if k in st)} of {sum(s['n'] for k, s in st.items() if k not in empty)}")
    say("\nTO DO (batch | class | objects | sizes | sampled objects that hold ids)")
    for k in left if "--all" in sys.argv else left[:15]:
        s = st[k]
        sz = f"{min(s['sizes'])}" + (f"-{max(s['sizes'])}" if len(s["sizes"]) > 1 else "")
        say(f"  {group(k, s)} | {common.cname(*k):50} | {s['n']:6} | {sz:12} | {100 * s['ids'] // min(s['n'], 200)}%" + ("  (started)" if k in tried else ""))
    if "--save" in sys.argv:
        open(os.path.join(HERE, "..", "out", "progress.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
