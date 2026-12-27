"""Show what the bytes of one class look like. Makes suggestions, not conclusions.

Usage:
  python classview.py CAT CLS                 summary, size groups and byte columns
  python classview.py CAT CLS --size N        columns for objects of N bytes only
  python classview.py CAT CLS --hex 3         also print 3 objects as hex
  python classview.py CAT CLS --kind global   level data of globals (or: --kind game)
  python classview.py CAT CLS --users         which raw data or known classes hold ids of this class

Each column is 4 bytes at a fixed offset. "ref 100%" means: in every object the value is null or
the id of an existing object, and at least one is not null.
"""
import struct
import sys
from collections import Counter, defaultdict
import common
import kwn


def columns(objs):
    size = min(o.size for _, _, o in objs)
    pos = 0
    while pos + 4 <= size:
        raw = [o.bytes[pos:pos + 4] for _, _, o in objs]
        vals = [struct.unpack("<I", r)[0] for r in raw]
        n, uniq = len(vals), Counter(vals)
        notes = []
        tg, null, bad, far = Counter(), 0, 0, 0
        for v, (lv, L, o) in zip(vals, objs):
            if v == 0xFFFFFFFF:
                null += 1
                continue
            t = common.target(L, v, o.sector if isinstance(o.sector, int) else -1)
            if not t and (t := common.target_any(L, v)):
                far += 1
            if t:
                tg[common.cname(t.cat, t.cls)] += 1
            else:
                bad += 1
        if tg and (bad == 0 or sum(tg.values()) / n > .5) and max(uniq) > 255:
            notes.append(f"ref {100 * (n - bad) // n}% ({null} null) " + ", ".join(f"{k} x{c}" for k, c in tg.most_common(3)) + (f" (sector objects in {far})" if far else ""))
        elif null == n:
            notes.append("always FFFFFFFF (null ref or -1)")
        if not notes or bad:
            fl = [struct.unpack("<f", r)[0] for r in raw]
            nz = [f for f in fl if f]
            if nz and all(1e-5 < abs(f) < 1e6 for f in nz):
                notes.append(f"float {min(fl):.5g} .. {max(fl):.5g}")
            if max(uniq) < 65536:
                notes.append(f"small int {min(uniq)} .. {max(uniq)}")
            elif all(v < 65536 or v >= 2**32 - 65536 for v in uniq):
                sg = [v if v < 2**31 else v - 2**32 for v in uniq]
                notes.append(f"signed int {min(sg)} .. {max(sg)}")
        if len(uniq) == 1:
            notes.insert(0, "CONSTANT")
        top = " ".join(f"{struct.pack('<I', k).hex(' ')} x{c}" for k, c in uniq.most_common(2))
        print(f"  +0x{pos:<4X} {len(uniq):6} different | {' ; '.join(notes) or '?'} | {top}")
        pos += 4
        if pos >= 0x100:
            print(f"  ... stopped at 0x100, smallest object has {size} bytes")
            return
    if pos < size:
        print(f"  +0x{pos:<4X} last {size - pos} bytes: " + ", ".join(f"{k.hex(' ')} x{c}" for k, c in Counter(o.bytes[pos:size] for _, _, o in objs).most_common(4)))


def main():
    a = sys.argv[1:]
    if len(a) < 2:
        sys.exit(__doc__)
    cat, cls = int(a[0]), int(a[1])
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    kind = opt("--kind", "object")
    reg = common.registered().get((cat, cls))
    if "--users" in a:
        users(cat, cls)
        return
    objs = list(common.instances(cat, cls, kind))
    if not objs:
        sys.exit(f"No objects of class ({cat},{cls}) with kind '{kind}'.")
    print(f"CLASS {common.cname(cat, cls)} category {kwn.CATEGORIES[cat]}, editor storage: {reg['mode'] if reg else 'raw'}")
    print(f"{len(objs)} objects in levels {sorted({n for n, _, _ in objs})}")
    names = Counter(o.name for _, _, o in objs if o.name)
    print("names:", " ; ".join(k for k, _ in names.most_common(8)) or "none")
    sizes = Counter(o.size for _, _, o in objs)
    print("sizes:", ", ".join(f"{k} x{v}" for k, v in sizes.most_common(12)) + (f", +{len(sizes) - 12} more" if len(sizes) > 12 else ""))
    if len(sizes) > 1:
        g = 0
        for s in sizes:
            from math import gcd
            g = gcd(g, s - min(sizes))
        print(f"smallest {min(sizes)}, sizes grow in steps of {g}")
    if opt("--size"):
        objs = [x for x in objs if x[2].size == int(opt("--size"))]
        if not objs:
            sys.exit("no objects of that size")
    print(f"\nCOLUMNS over {len(objs)} objects (columns after a variable-length field are not reliable)")
    columns(objs)
    for n, L, o in objs[:int(opt("--hex", 0))]:
        print(f"\nLVL{n:03} {o.label()} size {o.size}")
        for i in range(0, min(o.size, 512), 16):
            b = o.bytes[i:i + 16]
            print(f"  {i:04X}  {b.hex(' '):47}  {''.join(chr(x) if 32 <= x < 127 else '.' for x in b)}")


def users(cat, cls):
    """Search every 4-byte position. Chance matches are possible, so rare hits prove nothing."""
    hits, holders = Counter(), defaultdict(set)
    for n in kwn.levels(common.GAME)[:4]:
        L = common.level(n)
        pat = [struct.pack("<I", o.id) for o in L.objects() if (o.cat, o.cls) == (cat, cls) and o.kind == "object" and o.index]
        ids, lo = set(pat), (cat | (cls << 6)) & 255
        for h in L.objects():
            if h.kind != "object" or h.size > 20000 or h.cat in (10,):
                continue
            b = h.bytes
            for i in range(len(b) - 3):
                if b[i] == lo and b[i:i + 4] in ids:
                    hits[(h.cat, h.cls)] += 1
                    holders[(h.cat, h.cls)].add((h.sector, h.index, n))
    print(f"Ids of {common.cname(cat, cls)} (index 0 skipped) in the first 4 levels:")
    for k, v in hits.most_common(25):
        print(f"  {v:6} times in {len(holders[k]):5} objects of {common.cname(*k)}")


if __name__ == "__main__":
    main()
