"""Adds a tenth sector with a big flat floor to the test level (level 11) of a COPY of the game. The hero starts on it.

Usage: python add_test_floor.py FOLDER_OF_THE_COPY
Run make_test_level.py first. Other changes in the test level are kept. It stops if the level already has ten sectors.
"""
import collections
import os
import struct
import sys

import common
import kwn

LEVEL = 11
CENTER, HALF = (-28.0, 200.0, 61.0), 60.0     # inside the sky dome of level 3, above everything else
CELLS, GROUND_CELLS = 20, 8
COLOR = (170, 160, 130, 255)                  # brighter than the rest of the level, easier to see things on
TEXTURE = "mousse_solvillage"                 # a texture of the shared part, so the new sector needs none
NONE = 0xffffffff
IDENTITY = struct.pack("<3fI3fI3fI3fI", 1, 0, 0, 0x20003, 0, 1, 0, 0xdddddddd, 0, 0, 1, 0xdddddddd, 0, 0, 0, 0xdddddddd)


def u16(*v): return struct.pack("<%dH" % len(v), *v)
def u32(*v): return struct.pack("<%dI" % len(v), *v)
def f32(*v): return struct.pack("<%df" % len(v), *v)
def get(b, q): return struct.unpack_from("<I", b, q)[0]
def put(b, q, v): return b[:q] + u32(v) + b[q + 4:]
def oid(cat, cls, i): return cat | cls << 6 | i << 17
def chunk(kind, data): return u32(kind, len(data), 0x1C020065) + data


STATE, LISTS = (12, 32), 7


def positions(b, start):
    """Where a game state (12,32) stores file positions: after the link of every entry, the end of that entry.
    This part is at the end of the object: seven lists and a number. No other type stores positions."""
    for first in range(0, len(b) - 19):
        q, found = first, []
        try:
            for _ in range(LISTS):
                n = get(b, q); q += 4
                if n > 5000: raise ValueError
                for _ in range(n):
                    q += 20 if get(b, q) == 0xfffffffd else 4
                    end = get(b, q) - start
                    if not q + 4 <= end <= len(b): raise ValueError
                    found.append(q); q = end
        except (struct.error, ValueError):
            continue
        if q + 4 == len(b):
            return found
    raise ValueError("game state not understood")


class Editable:
    """A level as lists of bytes that can be changed and written again."""

    def __init__(self, L):
        self.L, self.classes = L, L.classes
        self.globals = collections.defaultdict(list)
        self.objects = collections.defaultdict(list)          # (sector, cat, cls) -> bytes, sector -1 is the level file
        self.positions = {}                                   # bytes of a game state -> places of its positions
        for o in L.lvl.objects:
            b = o.bytes
            if (o.cat, o.cls) == STATE:
                places = positions(b, o.start)
                for q in places:
                    b = put(b, q, get(b, q) - o.start)
                self.positions[b] = places
            (self.globals[(o.cat, o.cls)] if o.kind == "global" else self.objects[(-1, o.cat, o.cls)]).append(b)
        for s, f in enumerate(L.sectors):
            for o in f.objects:
                self.objects[(s, o.cat, o.cls)].append(o.bytes)
        self.sectors = L.num_sectors
        self.names = [list(t) for t in L.names]
        self.columns = [1 + max(c for k, c in self.classes if k == cat) if any(k == cat for k, _ in self.classes) else 0 for cat in range(15)]

    def count(self, s, k): return len(self.objects.get((s,) + k, []))

    def total(self, k):
        per = [self.count(s, k) for s in range(self.sectors)]
        return self.count(-1, k) + (max(per, default=0) if self.classes[k]["inst"] == 2 else sum(per))

    def add(self, s, k, data, name="", first_name=False):
        """Adds an object at the end of its type and returns its id. Only allowed where no other id changes."""
        inst = self.classes[k]["inst"]
        if s == -1:
            assert not any(self.count(i, k) for i in range(self.sectors)), "this would renumber the sectors"
            index = self.count(-1, k)
        else:
            assert s == self.sectors - 1
            index = self.count(-1, k) + (0 if inst == 2 else sum(self.count(i, k) for i in range(s))) + self.count(s, k)
        assert not self.classes[k]["globByte"]
        self.objects[(s,) + k].append(data)
        ref = oid(*k, index)
        same = [i for i, t in enumerate(self.names[s + 1]) if t[0][0] == "id" and t[0][1] & 0x1ffff == k[0] | k[1] << 6]
        number = 1 + max([t[2] for table in self.names for t in table if t[0][0] == "id" and t[0][1] & 0x1ffff == k[0] | k[1] << 6 and t[2] < 1 << 20], default=-1)
        self.names[s + 1].insert(same[-1] + 1 if same else len(self.names[s + 1]), (("id", ref), name, number, ("id", NONE), ("id", NONE)))
        return ref

    def _write(self, out, k, b):
        start = len(out) + 4
        if k == STATE:
            places, b = self.positions[b], bytearray(b)
            for q in places:
                struct.pack_into("<I", b, q, get(b, q) + start)
        out += u32(start + len(b)) + b

    def _body(self, out, s, running):
        for cat in kwn.ORDER:
            used = [c for c in range(self.columns[cat]) if self.count(s, (cat, c)) or (s == -1 and self.classes[(cat, c)]["globs"])]
            out += u16(len(used))
            cat_at = len(out); out += u32(0)
            for c in used:
                k = (cat, c)
                cls_at = len(out); out += u32(0)
                if s != -1:
                    out += u16(self.count(-1, k) if self.classes[k]["inst"] == 2 else running[k])
                elif self.classes[k]["inst"] != 0:
                    out += u16(len(self.globals[k]))
                    for b in self.globals[k]:
                        self._write(out, k, b)
                    out += u16(0)
                for b in self.objects.get((s,) + k, []):
                    self._write(out, k, b)
                out[cls_at:cls_at + 4] = u32(len(out))
            out[cat_at:cat_at + 4] = u32(len(out))

    def build(self):
        L, files = self.L, []
        out = bytearray(u32(0) + bytes([self.sectors]) + L.game_uuid + u32(L.unk2))
        for cat in range(15):
            out += u16(self.columns[cat])
            for c in range(self.columns[cat]):
                i = self.classes[(cat, c)]
                out += u16(self.total((cat, c)), self.count(-1, (cat, c)), len(i["globs"])) + bytes([i["globByte"], i["inst"]])
                out += b"".join(i["globs"]) + b"".join(i["uuids"])
        out += L.eight
        out[:4] = L.lvl.data[:4] if L.header_end != L.table_end + 8 else u32(len(out))
        self._body(out, -1, None)
        out += u32(len(out) + 4) + u32(len(self.names))
        ref = lambda r: u32(r[1]) if r[0] == "id" else u32(0xfffffffd) + r[1]
        for table in self.names:
            out += u32(len(table))
            for r, name, other, user, user2 in table:
                n = name.encode("latin-1")
                out += ref(r) + u16(len(n)) + n + u32(other) + ref(user) + bytes(16) + ref(user2) + u32(NONE)
        files.append(bytes(out + L.tail))
        running = {k: self.count(-1, k) for k in self.classes}
        for s in range(self.sectors):
            out = bytearray()
            for cat in range(15):
                out += u16(self.columns[cat], *[self.count(s, (cat, c)) for c in range(self.columns[cat])])
            self._body(out, s, running)
            for k in self.classes:
                running[k] += self.count(s, k)
            files.append(bytes(out))
        return files


def grid(cells, hole=None):
    """The points of the floor. hole: (x0, z0, x1, z1), a rectangle inside one cell. Its corners are the last four."""
    x0, z0, step = CENTER[0] - HALF, CENTER[2] - HALF, 2 * HALF / cells
    points = [(x0 + step * i, CENTER[1], z0 + step * j) for j in range(cells + 1) for i in range(cells + 1)]
    if hole:
        points += [(x, CENTER[1], z) for z in (hole[1], hole[3]) for x in (hole[0], hole[2])]
    return points


def triangles(cells, up, hole=None):
    """Two triangles per cell, eight around a hole. up: their normal points up (counter-clockwise seen from above)."""
    out, w, step = [], cells + 1, 2 * HALF / cells
    cell = None
    if hole:
        x0, z0, x1, z1 = [(v - c + HALF) / step for v, c in zip(hole, (CENTER[0], CENTER[2]) * 2)]
        cell = int(x0), int(z0)
        assert cell[0] < x0 < x1 < cell[0] + 1 and cell[1] < z0 < z1 < cell[1] + 1, "the hole must be inside one cell"
    for j in range(cells):
        for i in range(cells):
            a, b, c, d = j * w + i, j * w + i + 1, (j + 1) * w + i, (j + 1) * w + i + 1
            quads = [(a, b, c, d)]
            if (i, j) == cell:
                e, f, g, h = range(w * w, w * w + 4)
                quads = [(a, b, e, f), (g, h, c, d), (a, e, c, g), (f, b, h, d)]
            for a, b, c, d in quads:
                out += [(a, c, b), (b, c, d)] if up else [(a, b, c), (b, d, c)]
    return out


def points_up(vertices, tris):
    """How many triangles have a normal that points up, and how many down. Steep ones are ignored."""
    up = down = 0
    for t in tris:
        p, q, r = [vertices[i] for i in t]
        e, f = [q[i] - p[i] for i in range(3)], [r[i] - p[i] for i in range(3)]
        n = (e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0])
        size = sum(x * x for x in n) ** .5
        if size and n[1] / size > .7: up += 1
        if size and n[1] / size < -.7: down += 1
    return up, down


def read_model(b):
    """Offsets and arrays of a model with one texture and colors: (vertices, triangles, uvs, material list bytes)."""
    q = 28
    assert b[28] == 1 and get(b, 29) == 0x14 and get(b, 69) == 0x0F and get(b, 81) == 1
    fmt, nt, nv, nm = struct.unpack_from("<4I", b, 93)
    assert fmt == 0x1004f and nm == 1
    q = 109 + 4 * nv
    uv = [struct.unpack_from("<2f", b, q + 8 * i) for i in range(nv)]
    q += 8 * nv
    tris = [(t[1], t[0], t[3]) for t in (struct.unpack_from("<4H", b, q + 8 * i) for i in range(nt))]
    q += 8 * nt + 16
    assert struct.unpack_from("<2I", b, q) == (1, 0)
    q += 8
    vertices = [struct.unpack_from("<3f", b, q + 12 * i) for i in range(nv)]
    q += 12 * nv
    assert get(b, q) == 8
    return vertices, tris, uv, b[q:q + 12 + get(b, q + 4)]


def make_floor(E, hole=None):
    L = E.L
    model = [o for s in L.sectors for o in s.objects if (o.cat, o.cls) == (10, 2) and o.name == "BIG_bas - Tex: " + TEXTURE][0]
    b = model.bytes
    v, t, uv, materials = read_model(b)
    up, down = points_up(v, t)
    assert max(up, down) > 5 * min(up, down), "winding of the example is not clear"
    scale = sorted(((uv[a][0] - uv[c][0]) ** 2 + (uv[a][1] - uv[c][1]) ** 2) ** .5 / max(1e-6, sum((v[a][i] - v[c][i]) ** 2 for i in range(3)) ** .5)
                   for a, c, _ in t)[len(t) // 2]
    points, tris = grid(CELLS, hole), triangles(CELLS, up > down, hole)
    data = u32(0x1004f, len(tris), len(points), 1) + bytes(COLOR) * len(points)
    data += b"".join(f32((p[0] - points[0][0]) * scale, (p[2] - points[0][2]) * scale) for p in points)
    data += b"".join(u16(q, p, 0, r) for p, q, r in tris)
    data += f32(*CENTER, HALF * 2 ** .5) + u32(1, 0) + b"".join(f32(*p) for p in points)
    mesh = u32(0, 1, 3 * len(tris), 3 * len(tris), 0) + b"".join(u32(*x) for x in tris)
    geometry = chunk(0x0F, chunk(1, data) + materials + chunk(3, chunk(0x50E, mesh)))
    print(f"floor: {len(tris)} triangles, texture repeats every {1 / scale:.1f}, color {COLOR[:3]}")
    material = oid(12, 175, E.count(-1, (12, 175)))
    # everything in front of the model, with this material and no next model. The last byte stays as it is
    head = u32(NONE, NONE) + b[8:12] + u32(NONE, material) + b[20:29]
    return material, head + chunk(0x14, b[41:69] + geometry + chunk(3, b"")) + b[-1:]


def make_ground(E, sector, hole=None):
    L = E.L
    sample = [o.bytes for s in L.sectors for o in s.objects if (o.cat, o.cls) == (12, 18)]
    ups = downs = 0
    for b in sample:
        nt, nv = struct.unpack_from("<2H", b, 4)
        t = [struct.unpack_from("<3H", b, 8 + 6 * i) for i in range(nt)]
        x = points_up([struct.unpack_from("<3f", b, 8 + 6 * nt + 12 * i) for i in range(nv)], t)
        ups += x[0]; downs += x[1]
    print("floors of level 3: triangles facing up", ups, "down", downs)
    assert max(ups, downs) > 20 * min(ups, downs), "winding of the grounds is not clear"
    v, t = grid(GROUND_CELLS, hole), triangles(GROUND_CELLS, ups > downs, hole)
    edges = {(a[i], a[(i + 1) % 3]) for a in t for i in range(3)}
    border = [e for e in sorted(edges) if (e[1], e[0]) not in edges and min(e) < (GROUND_CELLS + 1) ** 2]     # no walls around the hole
    # The walls of the game run in the same direction as the edges of the triangles
    same = other = 0
    for b in sample:
        nt, nv = struct.unpack_from("<2H", b, 4)
        e = {(x[i], x[(i + 1) % 3]) for x in (struct.unpack_from("<3H", b, 8 + 6 * j) for j in range(nt)) for i in range(3)}
        q = 8 + 6 * nt + 12 * nv + 33
        for i in range(struct.unpack_from("<H", b, q)[0]):
            w = struct.unpack_from("<2H", b, q + 2 + 4 * i)
            same += w in e; other += w[::-1] in e and w not in e
    print("walls of level 3: same direction as the triangles", same, "other", other)
    assert max(same, other) > 10 * min(same, other), "direction of the walls is not clear"
    if other > same:
        border = [e[::-1] for e in border]
    assert len(border) == 4 * GROUND_CELLS
    body = u16(len(t), len(v)) + b"".join(u16(*x) for x in t) + b"".join(f32(*x) for x in v)
    body += box(0, 0) + u16(0, 1) + b"\0" + u32(sector) + u16(len(border)) + b"".join(u16(*x) for x in border) + u16(0) + f32(0, 0)
    return body


def box(below, above):
    x, y, z = CENTER
    return f32(x + HALF, y + above, z + HALF, x - HALF, y - below, z - HALF)


def ground_size(b, L):
    """The size in front of a ground: triangles, vertices and walls, rounded up to 4. Checked with all original ones."""
    size = lambda nt, nv, nw, nf: (6 * nt + 12 * nv + 4 * nw + 12 * nf + 3) // 4 * 4
    for s in L.sectors:
        for o in s.objects:
            if (o.cat, o.cls) == (12, 18):
                nt, nv = struct.unpack_from("<2H", o.bytes, 4)
                q = 8 + 6 * nt + 12 * nv + 33
                nw = struct.unpack_from("<H", o.bytes, q)[0]
                nf = struct.unpack_from("<H", o.bytes, q + 2 + 4 * nw)[0]
                assert get(o.bytes, 0) == size(nt, nv, nw, nf)
    nt, nv = struct.unpack_from("<2H", b)
    return size(nt, nv, 4 * GROUND_CELLS, 0)


def add_to_list(b, q, count_size, expected, item, item_size=4):
    """Adds an item at the end of a list with a count in front."""
    n = b[q] if count_size == 1 else get(b, q)
    assert n == expected, (n, expected)
    e = q + count_size + n * item_size
    return b[:q] + (bytes([n + 1]) if count_size == 1 else u32(n + 1)) + b[q + count_size:e] + item + b[e:]


def add_sector(E):
    L, s, n = E.L, E.sectors, E.sectors + 1          # s: position of the sector file, n: number of the sector
    lists = n                                        # entries in lists per sector, with the shared one
    single = lambda k: E.objects[(-1,) + k][0]
    E.sectors += 1
    E.names.append([])
    root = oid(11, 2, 1)
    assert E.count(-1, (11, 2)) == 1
    # The six objects every sector has, like the empty sectors of level 5
    E.add(s, (9, 2), bytes(5))
    sounds = E.add(s, (9, 3), bytes([n]) + u32(0))
    material, model = make_floor(E)
    floor = E.add(s, (10, 2), model, "Test floor - Tex: " + TEXTURE)
    background = oid(11, 10, E.count(-1, (11, 10)) + sum(E.count(i, (11, 10)) for i in range(s)))
    enemies = oid(11, 9, E.count(-1, (11, 9)))
    E.add(s, (11, 2), IDENTITY + u32(NONE, 0x10, NONE) + b"\xff" + u32(background, floor) + f32(1) + u32(n, oid(9, 2, 1)), f"Secteur {n:02}")
    E.add(s, (11, 9), IDENTITY + u32(root, 4) + b"\xff" + u32(NONE, NONE), f"Branch Root Enemy secteur {n:02} (Secteur {n:02})")
    assert E.add(s, (11, 10), IDENTITY + u32(root, 4) + b"\xff" + u32(enemies, NONE, NONE) + f32(1), f"Noeud Background Secteur {n:02} (Secteur {n:02})") == background
    sector = oid(12, 4, E.count(-1, (12, 4)))
    ground = make_ground(E, sector)
    ground = E.add(s, (12, 18), u32(ground_size(ground, L)) + ground, "Ground statique test")
    shared = None
    for i in range(s):
        b = E.objects[(i, 12, 66)][0]
        g = struct.unpack_from("<%dI" % struct.unpack_from("<H", b, 24)[0], b, 30)
        x = [r for r in g if r >> 17 < E.count(-1, (12, 19 if r & 0x1ffff == 12 | 19 << 6 else 18))]
        shared = x if shared is None else [r for r in shared if r in x]
    meshes = E.add(s, (12, 66), box(1, 40) + u16(1 + len(shared), 0, 0) + u32(*shared, ground, NONE))
    assert E.add(s, (12, 175), u32(oid(10, 2, E.count(-1, (10, 2))), 0), "Test floor - Tex: " + TEXTURE) == material
    animations = E.add(s, (13, 55), u32(0), f"CSectorAnimation_{s:03}")
    print("sector", n, "with", len(shared), "moving grounds of the shared part")

    # In the level file
    detector = E.add(-1, (12, 157), u32(0))
    assert E.add(-1, (12, 4), u32(0, 0, root) + u16(n, 2) + u32(0, sounds, NONE, meshes) + box(1, 40) + u32(detector), f"Secteur {n:02}") == sector
    set_ = lambda k, b: E.objects[(-1,) + k].__setitem__(0, b)
    set_((12, 5), add_to_list(single((12, 5)), 0, 4, lists, u32(sector)))
    set_((0, 3), add_to_list(single((0, 3)), 0, 4, lists, u32(sounds)))
    set_((13, 8), add_to_list(single((13, 8)), 0, 4, lists, u32(animations)))
    b = single((13, 26))
    assert len(b) == 13 + 24 * lists
    set_((13, 26), add_to_list(b, 12, 1, lists, u32(background) + b[-20:], 24))
    b = single((1, 11))
    q = 5 + 10 * get(b, 1)
    assert get(b, q) == lists
    set_((1, 11), b[:q] + u32(lists + 1, 0, 0, 0, 0, 0) + b[q + 4:])      # stored backwards: last sector first, shared part last

    # Enemies: a group for their zones, a node, and one slot in every enemy
    enemy = single((4, 94))
    assert get(enemy, 83) == lists and get(enemy, 127) == lists
    first = oid(4, 100, 0)
    old_bundle = [i for i, x in enumerate(E.objects[(-1, 12, 3)]) if get(x, 8) == first][0]
    bundle_bytes = E.objects[(-1, 12, 3)][old_bundle]
    bundle = E.add(-1, (12, 3), b"", "Bundle de groupe test")
    zones = E.add(-1, (4, 100), u32(4, n, NONE, first, oid(4, 94, 0), NONE, bundle, NONE, NONE), f"Zone(s) secteur {n:02}")
    E.objects[(-1, 12, 3)][-1] = bundle_bytes[:8] + u32(zones, NONE, NONE)
    E.objects[(-1, 12, 3)][old_bundle] = put(bundle_bytes, 0, bundle)
    pools = single((4, 99))
    assert get(pools, 12) == first
    set_((4, 99), put(pools, 12, zones))
    enemy = add_to_list(enemy, 127, 4, lists, u32(enemies))
    set_((4, 94), add_to_list(enemy, 83, 4, lists, u32(zones)))
    for k in ((2, 25), (2, 32)):
        for i, b in enumerate(E.objects.get((-1,) + k, [])):
            E.objects[(-1,) + k][i] = add_to_list(b, 24, 1, lists, u32(NONE))
    for i, b in enumerate(E.objects[(-1, 13, 47)]):
        b = add_to_list(b, 4 + 4 * lists, 4, lists, b[4 + 8 * lists:8 + 8 * lists])
        E.objects[(-1, 13, 47)][i] = add_to_list(b, 0, 4, lists, b[4 * lists:4 + 4 * lists])
    print("slots added: enemies", sum(E.count(-1, k) for k in ((2, 25), (2, 32))), "pools", E.count(-1, (13, 47)))
    return n


def move_start(E, uuid):
    """Puts the beacons of the start point on the floor and takes away its event, which starts the first cutscene."""
    i = E.classes[(12, 35)]["globs"].index(uuid)
    b = E.globals[(12, 35)][i]
    sector, kluster, _, _ = struct.unpack_from("<4H", b)
    assert sector == 0 and struct.unpack_from("<H", b, 14)[0] == 0
    n = struct.unpack_from("<H", b, 12)[0]
    E.globals[(12, 35)][i] = b[:12] + u32(0) + b[16 + 4 * n:]
    service = E.objects[(-1, 1, 11)][0]
    q = 5 + 10 * get(service, 1) + 4
    for _ in range(E.sectors):                 # the shared part comes last
        q += 16 + (get(service, q + 12) + 7) // 8
        q += 4 + 4 * get(service, q)
    q += 16 + (get(service, q + 12) + 7) // 8
    assert get(service, q) == E.count(-1, (12, 73)) and q + 4 + 4 * get(service, q) == len(service)
    ref = get(service, q + 4 + 4 * kluster)
    k = ref >> 17
    b = bytearray(E.objects[(-1, 12, 73)][k])
    target = (CENTER[0], CENTER[1], CENTER[2])
    q, moved = 28, []
    for _ in range(struct.unpack_from("<H", b, 24)[0]):
        active = b[q]; q += 1
        if not active:
            continue
        count = get(b, q); body = q + 23
        for j in range(count):
            p = struct.unpack_from("<3h", b, body + 8 * j)
            moved.append((body + 8 * j, p))
        q = body + 8 * count
    assert q == len(b) and moved
    base = moved[0][1]
    for at, p in moved:
        struct.pack_into("<3h", b, at, *[p[a] - base[a] + round(target[a] * 10) + (5 if a == 1 else 0) for a in range(3)])
    center = struct.unpack_from("<3f", b, 4)
    struct.pack_into("<3f", b, 4, *[center[a] - base[a] / 10 + target[a] + (.5 if a == 1 else 0) for a in range(3)])
    E.objects[(-1, 12, 73)][k] = bytes(b)
    print("start moved: beacon group", kluster, "with", len(moved), "beacons")


def main(target):
    if os.path.realpath(target) == os.path.realpath(common.GAME):
        sys.exit("This is the original game. Use a copy.")
    folder = os.path.join(target, f"LVL{LEVEL:03}")
    if not os.path.exists(folder):
        sys.exit("There is no level 11 in this folder. Run make_test_level.py first.")
    game_file = os.path.join(target, "GAME.KWN")
    game = kwn.load_game(game_file)
    L = kwn.load_level(target, LEVEL, game)
    if L.num_sectors != 9:
        sys.exit(f"The test level already has {L.num_sectors} sectors. Nothing was changed.")
    E = Editable(L)
    old = [L.lvl.data] + [s.data for s in L.sectors]
    assert E.build() == old, "taking the level apart does not work"
    start = [o for o in game.objects if (o.cat, o.cls) == (12, 35) and o.name and o.name.startswith("N11_S??_Spwn_Start ")][0]
    at = start.start + 2 + struct.unpack_from("<H", start.bytes)[0] + 24
    assert get(game.data, at) == 1

    n = add_sector(E)
    move_start(E, start.uuid)
    files = E.build()
    changed = [i for i in range(1, 10) if files[i] != old[i]]
    assert not changed, changed
    path = lambda i: os.path.join(folder, f"LVL{LEVEL:02}.KWN" if i == 0 else f"STR{LEVEL:02}_{i - 1:02}.KWN")
    for i in (n, 0):
        open(path(i), "wb").write(files[i])
    open(game_file, "wb").write(put(game.data, at, n))
    M = kwn.load_level(target, LEVEL, kwn.load_game(game_file))
    print("test level can be read again:", M.num_sectors, "sectors,", len(M.sectors[-1].objects), "objects in the new one")


if __name__ == "__main__":
    main(sys.argv[1])
