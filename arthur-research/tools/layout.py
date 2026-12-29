"""Test a layout file against every object of a class.

Usage:
  python layout.py LAYOUT_FILE                 test, print pass/fail and the values found per field
  python layout.py LAYOUT_FILE --show 5        also print the decoded fields of 5 objects
  python layout.py LAYOUT_FILE --kind global   test the level data of globals (or: --kind game)

Layout file, one instruction per line, # starts a comment:
  class 12 107          which class this describes (must come first)
  use base/hook.txt     insert another layout file (path relative to this one)
  u8 name | u16 name | u32 name | i32 name | f32 name | vec3 name
  bytes N name          N raw bytes you cannot explain. A layout with this is not complete
  uuid name             16-byte id
  str name              u16 length, then the text
  ref name [CAT [CLS]]  object reference. Give CAT CLS only if you expect that class
  event name            XXL2+ event: u32 count, then that many refs to (12,141)
  sector FIELD          later refs to shared objects use sector FIELD - 1 (0 = level file)
  repeat COUNT ... end  COUNT is a number or an earlier field name
  if FIELD OP VALUE ... end     OP: == != < > & (bit test)
  rest name             everything that is left. A layout with this is not complete

A layout passes an object only if it uses exactly the stored number of bytes and every ref exists.
"""
import os
import struct
import sys
from collections import Counter, defaultdict
import common
import kwn


def parse(path, top=True):
    cls, prog, stack = None, [], []
    cur = prog
    for no, raw in enumerate(open(path, encoding="utf-8"), 1):
        w = raw.split("#")[0].split()
        if not w:
            continue
        where = f"{os.path.basename(path)}:{no}"
        op = w[0]
        try:
            if op == "class":
                cls = (int(w[1]), int(w[2]))
            elif op == "use":
                cur.extend(parse(os.path.join(os.path.dirname(path), w[1]), False)[1])
            elif op in ("repeat", "if"):
                block = []
                cur.append((op, w[1:], block, where))
                stack.append(cur)
                cur = block
            elif op == "end":
                cur = stack.pop()
            elif op in ("u8", "u16", "u32", "i32", "f32", "vec3", "str", "ref", "event", "rest", "sector", "uuid"):
                cur.append((op, w[1:], None, where))
                w[1]
            elif op == "bytes":
                cur.append((op, [w[2], int(w[1])], None, where))
            else:
                sys.exit(f"{where}: unknown instruction '{op}'")
        except (IndexError, ValueError):
            sys.exit(f"{where}: cannot read this line: {raw.strip()}")
    if stack:
        sys.exit(f"{path}: 'repeat' or 'if' without 'end'")
    if top and not cls:
        sys.exit(f"{path}: the first line must be: class CAT CLS")
    return cls, prog


def suspects(vals, op):
    """vals: list of (value, Level). Say whether a plain number field is really a reference or a float."""
    v = [(x, L) for x, L in vals if x not in (0, -1, 0xFFFFFFFF)]
    if op not in ("u32", "i32") or not v:
        return None
    if all(x > 255 and common.target_any(L, x) for x, L in v):
        return "every value is the id of an existing object. Use ref"
    if all(x > 65535 and 1e-4 < abs(struct.unpack("<f", struct.pack("<I", x))[0]) < 1e6 for x, L in v):
        return "every value looks like a float. Use f32"
    return None


def packed(vals, op):
    """Hint, not an error: small counters never look like this, colours and groups of flags do."""
    v = [x & 0xFFFFFFFF for x, L in vals if x not in (0, -1, 0xFFFFFFFF)]
    return op in ("u32", "i32") and v and not suspects(vals, op) and all(0x1000000 <= x < 0xFFFF0000 for x in v)


def hidden_floats(objs):
    """objs: list of (bytes, fields) of passing objects. Offsets where every object holds a float that the layout cuts apart."""
    if len(objs) < 5 or len({len(b) for b, _ in objs}) > 1:
        return []
    size, bad = len(objs[0][0]), set()
    for _, out in objs[:200]:
        for i, (pos, op, _, v) in enumerate(out):
            if op in ("f32", "ref", "vec3", "str", "uuid", "event"):
                end = out[i + 1][0] if i + 1 < len(out) else size
                bad.update(range(pos - 3, end))
    found = []
    for p in range(size - 3):
        if p in bad:
            continue
        v = [struct.unpack_from("<f", b, p)[0] for b, _ in objs]
        nz = [x for x in v if x != 0]
        if len(nz) >= 0.8 * len(v) and all(1e-3 <= abs(x) <= 1e5 for x in nz) and len(set(v)) > 1:
            found.append(p)
    return found


def hidden_refs(objs):
    """objs: list of (bytes, fields, Level). Places outside ref fields where every object holds the id of an existing object.
    Places are counted from the end of the last list or text, so classes with varying sizes work too."""
    if len(objs) < 3:
        return []
    hits, total = defaultdict(list), Counter()
    for b, out, L in objs[:: max(1, len(objs) // 150)]:
        taken = set()
        for i, (pos, op, name, v) in enumerate(out):
            if op in ("ref", "str", "uuid", "event", "vec3", "f32"):
                end = out[i + 1][0] if i + 1 < len(out) else len(b)
                taken.update(range(pos, end))
        for i, (pos, op, name, v) in enumerate(out):
            end = out[i + 1][0] if i + 1 < len(out) else len(b)
            for p in range(pos, end):
                if p + 4 <= len(b) and not taken & set(range(p, p + 4)):
                    x = struct.unpack_from("<I", b, p)[0]
                    key = (name, p - pos)
                    total[key] += 1
                    if x == 0xFFFFFFFF:
                        continue
                    t = common.target_any(L, x) if x > 63 else None
                    hits[key].append((x, t and (t.cat, t.cls)))
    found = []
    for (name, off), h in hits.items():
        good = [c for x, c in h if c]
        if len(h) >= 3 and len(good) == len(h) and len({x for x, c in h}) >= 3 and len(set(good)) <= 6 and len(h) >= 0.1 * total[(name, off)]:
            found.append((name, off, Counter(good).most_common(1)[0][0]))
    return found


class Bad(Exception):
    pass


def run(prog, c, L, sector, env, out):
    for op, a, block, where in prog:
        sector = env.get("(sector)", sector)
        if op == "repeat":
            n = int(a[0]) if a[0].isdigit() else env.get(a[0])
            if n is None:
                sys.exit(f"{where}: no earlier field named '{a[0]}'")
            if n > len(c.d) - c.p:
                raise Bad(f"count {a[0]}={n} is larger than the bytes left", where)
            for _ in range(n):
                run(block, c, L, sector, env, out)
            continue
        if op == "if":
            if a[0] not in env:
                sys.exit(f"{where}: no earlier field named '{a[0]}'")
            x, y = env[a[0]], float(a[2]) if "." in a[2] else int(a[2], 0)
            ok = {"==": lambda: x == y, "!=": lambda: x != y, "<": lambda: x < y, ">": lambda: x > y, "&": lambda: bool(x & y)}
            if a[1] not in ok:
                sys.exit(f"{where}: unknown comparison '{a[1]}'")
            if ok[a[1]]():
                run(block, c, L, sector, env, out)
            continue
        if op == "sector":
            if a[0] not in env:
                sys.exit(f"{where}: no earlier field named '{a[0]}'")
            sector = env["(sector)"] = env[a[0]] - 1
            continue
        name, pos = a[0], c.p
        if op == "event":
            n = c.u32()
            if n * 4 > len(c.d) - c.p:
                raise Bad(f"{name}: event count {n} is too large", where)
            for _ in range(n):
                run([("ref", [name + "[]", "12", "141"], None, where)], c, L, sector, env, out)
            env[name] = n
            out.append((pos, op, name, n))
            continue
        if op == "ref":
            r = kwn.read_ref(c)
            if r[0] == "uuid":
                t = L.by_uuid.get(r[1])
                if not t:
                    raise Bad(f"{name}: unknown UUID", where)
            elif r[1] == 0xFFFFFFFF:
                t = None
            else:
                t = common.target(L, r[1], sector)
                if not t and "(sector)" not in env and (t := common.target_any(L, r[1])):
                    env["(nosector)"] = env.get("(nosector)", set()) | {name}
                if not t:
                    raise Bad(f"{name}: 0x{r[1]:08X} is not an existing object", where)
            if t and len(a) > 1 and (t.cat != int(a[1]) or (len(a) > 2 and t.cls != int(a[2]))):
                raise Bad(f"{name}: points to {common.cname(t.cat, t.cls)}", where)
            v = t
        elif op == "vec3":
            v = (c.f32(), c.f32(), c.f32())
        elif op == "bytes":
            v = c.raw(a[1]).hex(" ")
        elif op == "uuid":
            v = c.raw(16).hex()
        elif op == "str":
            v = c.raw(c.u16()).decode("latin-1")
        elif op == "rest":
            v = c.raw(len(c.d) - c.p).hex(" ")
        else:
            v = getattr(c, op)()
        env[name] = v
        out.append((pos, op, name, v))


def text(v):
    if v is None:
        return "null"
    if isinstance(v, kwn.Obj):
        return f"-> {common.cname(v.cat, v.cls)} #{v.index}" + (f" '{v.name}'" if v.name else "")
    if isinstance(v, float):
        return f"{v:.6g}"
    if isinstance(v, tuple):
        return "(" + ", ".join(f"{x:.6g}" for x in v) + ")"
    return str(v)[:120]


def check(path, kind="object"):
    """(class, passed, total, incomplete, bytes named, bytes total, suspect fields). Used by progress.py."""
    (cat, cls), prog = parse(path)
    passed = total = named = size = 0
    rest, plain = False, defaultdict(list)
    for n, L, o in common.instances(cat, cls, kind):
        total += 1
        size += o.size
        c, out = kwn.Cur(o.bytes), []
        try:
            run(prog, c, L, o.sector if isinstance(o.sector, int) else -1, {}, out)
        except (Bad, kwn.FormatError):
            continue
        if c.p != len(c.d):
            continue
        passed += 1
        tail = sum(len(v.split()) for _, op, _, v in out if op in ("rest", "bytes"))
        for _, op, name, v in out:
            if op in ("u32", "i32"):
                plain[(name, op)].append((v, L))
        rest |= tail > 0
        named += o.size - tail
    return (cat, cls), passed, total, rest, named, size, [k[0] for k, v in plain.items() if suspects(v, k[1])]


def main():
    args = sys.argv[1:]
    if not args or args[0].startswith("-"):
        sys.exit(__doc__)
    kind = args[args.index("--kind") + 1] if "--kind" in args else "object"
    show = int(args[args.index("--show") + 1]) if "--show" in args else 0
    (cat, cls), prog = parse(args[0])
    total = passed = shown = 0
    fails, stats, order, nosec = defaultdict(list), defaultdict(Counter), [], Counter()
    types, has_rest, plain, good, withlevel = {}, False, defaultdict(list), [], []
    for n, L, o in common.instances(cat, cls, kind):
        total += 1
        c, out, why, env = kwn.Cur(o.bytes), [], None, {}
        try:
            run(prog, c, L, o.sector if isinstance(o.sector, int) else -1, env, out)
            if c.p != len(c.d):
                why = ("bytes left over at the end", "end")
        except Bad as e:
            why = e.args
        except kwn.FormatError:
            why = ("object is shorter than the layout", "end")
        if why:
            fails[why[1] + ": " + (why[0].split(":")[0] if why[1] != "end" else why[0])].append((n, o, why[0], c.p))
        else:
            passed += 1
            good.append((o.bytes, out))
            withlevel.append((o.bytes, out, L))
        for pos, op, name, v in out:
            if name not in types:
                types[name] = op
                order.append(name)
            has_rest |= op in ("rest", "bytes") and bool(v)
            if not why:
                if op == "ref":
                    stats[name]["null" if v is None else common.cname(v.cat, v.cls)] += 1
                else:
                    stats[name][v] += 1
                    if op in ("u32", "i32"):
                        plain[name].append((v, L))
        nosec.update(env.get("(nosector)", ()))
        if shown < show:
            shown += 1
            print(f"--- LVL{n:03} {o.label()} size {o.size}" + ("" if not why else f"  FAILED: {why[0]}"))
            for pos, op, name, v in out:
                print(f"  +0x{pos:<4X} {op:5} {name:24} {text(v)}")
    if not total:
        sys.exit(f"No objects of class ({cat},{cls}) with kind '{kind}'.")
    print(f"\nCLASS {common.cname(cat, cls)}  kind={kind}")
    print(f"RESULT: {passed} of {total} objects pass." + (" COMPLETE LAYOUT." if passed == total and not has_rest else ""))
    if has_rest:
        print("The layout still has unexplained bytes ('rest' or 'bytes').")
    for k, v in sorted(fails.items(), key=lambda t: -len(t[1])):
        n, o, why, p = v[0]
        print(f"  FAIL x{len(v)} at {k}\n      example LVL{n:03} {o.label()} size {o.size}, stopped at +0x{p:X}: {why}")
    for name, off, c in hidden_refs(withlevel):
        print(f"HINT: HIDDEN REF. The 4 bytes at {name} + {off} are the id of an existing object, usually ({c[0]},{c[1]}). Test a ref there")
    for p in hidden_floats(good):
        print(f"HINT: the 4 bytes at +0x{p:X} look like a float in every object. Test an f32 there, with u8 fields around it if needed")
    print("\nVALUES FOUND (objects that pass)")
    for name in order:
        s = stats[name]
        if not s:
            continue
        op, tot = types[name], sum(s.values())
        if op == "ref":
            print(f"  {op:5} {name:24} " + ", ".join(f"{k} x{v}" for k, v in s.most_common(6)) + (f", +{len(s) - 6} more classes" if len(s) > 6 else ""))
        else:
            keys = list(s)
            rng = f"range {text(min(keys))} .. {text(max(keys))}, " if op in ("u8", "u16", "u32", "i32", "f32", "event") else ""
            print(f"  {op:5} {name:24} {rng}{len(s)} different; most common: " + ", ".join(f"{text(k)[:40]} x{v}" for k, v in s.most_common(4)))
        if s_ := suspects(plain[name], op):
            print(f"        SUSPECT: {s_}")
        if packed(plain[name], op):
            print("        HINT: every value is very large. This is probably four u8 (a colour or flags). Check the bytes and split it")
        if nosec[name]:
            print(f"        NOTE: in {nosec[name]} objects the target is in a sector file, and the layout does not say which sector")
        if op == "f32" and any(k != k or abs(k) > 1e7 or 0 < abs(k) < 1e-7 for k in s):
            print("        WARNING: some values are not plausible floats")



def count_try(limit=6):
    """Only in tasks started by run_queue.py: tell Qwen when it has tested often enough."""
    path = os.environ.get("QWEN_TRIES")
    if not path or len(sys.argv) < 2:
        return
    with open(path, "a") as f:
        f.write("x")
    n = os.path.getsize(path)
    if n >= limit:
        print(f"\nTEST {n} OF {limit}. STOP CHANGING THE LAYOUT. If it fails, put the unexplained part in 'rest tail' and test once more. Then write the fact file and finish.")
    else:
        print(f"\nTest {n} of {limit}.")


if __name__ == "__main__":
    main()
    count_try()
