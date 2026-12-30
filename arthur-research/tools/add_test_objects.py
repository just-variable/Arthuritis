"""Puts a copy of the first pressure plate and gate of level 3 on the floor of the test level, with two rules:
plate pressed = gate opens, plate released = gate closes.

Usage: python add_test_objects.py FOLDER_OF_THE_COPY
Run make_test_level.py and add_test_floor.py first. Other changes in the test level are kept.
"""
import os
import struct
import sys

import common
import kwn
import add_test_floor as F
from add_test_floor import LEVEL, NONE, chunk, f32, get, oid, put, u16, u32

SECTOR = 10
PLATE = (-19.0, 200.0, 64.0)                  # the hero starts at (-28, 200, 61)
GATE = (-9.0, 200.0, 64.0)                    # middle of the closed gate
PLATE_HOOK, GATE_HOOK = 2, 0                  # the originals in level 3: s01_mec_Dalle_pression_Grille and s01_mec_Porte
OPEN, CLOSE = 0x0996, 0x0997
GEO, MATERIAL, NODE = (10, 2), (12, 175), (11, 3)


def move(b, q, d, sign=1):
    p = struct.unpack_from("<3f", b, q)
    return b[:q] + f32(*[p[i] + sign * d[i] for i in range(3)]) + b[q + 12:]


class Copier:
    """Copies parts of sector 1 of the original level 3 into the last sector of the test level."""

    def __init__(self, E, source):
        self.E, self.L, self.s, self.textures, self.done = E, source, E.sectors - 1, [], {}

    def object(self, ref):
        o = common.target(self.L, ref, 0)
        assert o, hex(ref)
        return o

    def put_in(self, k, data):
        self.E.objects[(self.s,) + k][-1] = data

    def add(self, o, data=b""):
        ref = self.E.add(self.s, (o.cat, o.cls), data, (o.name or "").split(" (")[0])
        self.done[o.id] = ref
        return ref

    def model(self, ref):
        """A model, its material and the models after it."""
        if ref == NONE:
            return NONE
        o = self.object(ref); b = o.bytes
        assert (o.cat, o.cls) == GEO and o.sector == 0 and b[:8] == b"\xff" * 8
        new = self.add(o)
        at = len(self.E.objects[(self.s,) + GEO]) - 1
        m = self.object(get(b, 16))
        assert (m.cat, m.cls) == MATERIAL and m.size == 8 and get(m.bytes, 0) == ref, "not a simple material"
        material = self.add(m, u32(new) + m.bytes[4:])
        for name, entry in self.texture_list:
            if name + b"\0" in b and entry not in self.textures:
                self.textures.append(entry)
        following = self.model(get(b, 12))
        self.E.objects[(self.s,) + GEO][at] = b[:12] + u32(following, material) + b[20:]
        return new

    def read_textures(self):
        b = [o for o in self.L.sectors[0].objects if (o.cat, o.cls) == (9, 2)][0].bytes
        q, self.texture_list = 5, []
        for _ in range(get(b, 1)):
            size = 44 + 12 + get(b, q + 48)
            assert get(b, q + 44) == 0x18
            self.texture_list.append((b[q:q + 32].split(b"\0")[0], b[q:q + size]))
            q += size
        assert q == len(b)

    def node(self, ref, parent, position=None):
        """A node with its models. Links to the next node and the child are set by the caller."""
        o = self.object(ref); b = o.bytes
        assert (o.cat, o.cls) == NODE and len(b) == 89
        new = self.add(o)
        at = len(self.E.objects[(self.s,) + NODE]) - 1
        b = b[:64] + u32(parent) + b[68:73] + u32(NONE, NONE, self.model(get(b, 81))) + b[85:]
        self.E.objects[(self.s,) + NODE][at] = b[:48] + f32(*position) + b[60:] if position else b
        return new

    def link(self, node, q, target):
        x = self.E.objects[(self.s,) + NODE]
        i = (node >> 17) - self.E.count(-1, NODE)
        x[i] = put(x[i], q, target)

    def ground(self, ref, d, sector):
        o = self.object(ref); b = o.bytes
        nt, nv = struct.unpack_from("<2H", b, 4)
        q = 8 + 6 * nt
        moving = (o.cat, o.cls) == (12, 19)
        if not moving:                         # points of moving grounds are relative to their node
            for i in range(nv):
                b = move(b, q + 12 * i, d)
        q += 12 * nv
        b = move(move(b, q, d), q + 12, d)
        assert get(b, q + 29) == oid(12, 4, 1)
        b = put(b, q + 29, sector)
        if moving:
            assert len(b) == q + 33 + 4 + 12 * struct.unpack_from("<H", b, q + 35)[0] + 8 + 24 + 4 + 64
            b = put(b, len(b) - 68, self.done[get(b, len(b) - 68)])
            b = move(b, len(b) - 16, d, -1)    # the matrix is the inverse of the node
        return self.add(o, b)

    def sounds(self, ref):
        """A sound list with its sounds and their recordings."""
        o = self.object(ref); b = o.bytes
        n = get(b, 0)
        assert len(b) == 8 + 4 * n and get(b, 4 + 4 * n) == 1
        new = []
        for i in range(n):
            x = self.object(get(b, 4 + 4 * i)); c = x.bytes
            assert len(c) == 76 and get(c, 72) == 1 and get(c, 28) & 16
            w = self.object(get(c, 0))
            wave = self.done.get(w.id) or self.wave(w)
            new.append(self.add(x, u32(wave) + c[4:32] + u32(self.done[get(c, 32)]) + c[36:72] + u32(SECTOR)))
        return self.add(o, u32(n, *new, SECTOR))

    def wave(self, w):
        b = [o for o in self.L.sectors[0].objects if (o.cat, o.cls) == (9, 3)][0].bytes
        n = get(b, 1)
        refs, q = [get(b, 5 + 4 * i) for i in range(n)], 5 + 4 * n
        assert get(b, q) == 0x809 and get(b, q + 12) == 0x80A
        info = b[q + 12:q + 24 + get(b, q + 16)]
        q += 12 + len(info)
        assert get(b, q + 12) == n
        head = get(b, q); q += 16
        parts = []
        for _ in range(n):
            size = 12 + get(b, q + 4); parts.append(b[q:q + size]); q += size
        assert q == len(b)
        self.recordings = getattr(self, "recordings", [])
        new = self.add(w, w.bytes)
        self.recordings.append((new, parts[refs.index(w.id)]))
        r = self.recordings
        everything = info + chunk(head, u32(len(r)) + b"".join(x for _, x in r))
        old = self.E.objects[(self.s, 9, 3)][0]
        self.E.objects[(self.s, 9, 3)][0] = old[:1] + u32(len(r), *[x for x, _ in r]) + chunk(0x809, everything)
        return new


def hole_of(ring, d):
    nt, nv = struct.unpack_from("<2H", ring, 4)
    v = [struct.unpack_from("<3f", ring, 8 + 6 * nt + 12 * i) for i in range(nv)]
    return min(p[0] for p in v) + d[0], min(p[2] for p in v) + d[2], max(p[0] for p in v) + d[0], max(p[2] for p in v) + d[2]


def add_hook(E, hook, name):
    """Adds a hook to the group of mechanisms, at the start of its two chains: all hooks, and the ones that are on."""
    group = E.objects[(-1, 4, 6)]
    bundles = E.objects[(-1, 12, 3)]
    i = [i for i, b in enumerate(bundles) if get(b, 8) == oid(4, 6, 0)][0]
    k = (hook[0], hook[1])
    new = E.add(-1, k, hook[2][:4] + u32(SECTOR, get(bundles[i], 12), get(group[0], 32)) + hook[2][16:], name)
    bundles[i] = put(bundles[i], 12, new)
    group[0] = put(group[0], 32, new)
    return new


def add_rule(E, source, name, event_name, example, sender, command):
    """WHEN the event happens DO one command. Returns the links to the trigger and to the event value."""
    trigger = oid(12, 142, E.count(-1, (12, 142)))
    original = common.target(source, oid(12, 142, example), -1).bytes
    comparison = common.target(source, get(original, 0), -1).bytes
    event, true = [common.target(source, get(comparison, q), -1).bytes for q in (4, 8)]
    assert get(original, 0) & 0x1ffff == 12 | 140 << 6 and get(event, 5) == oid(12, 142, example) and get(event, 0) >> 2 & 3 == 2
    left = E.add(-1, (12, 141), event[:5] + u32(trigger), event_name)
    right = E.add(-1, (12, 141), true, "Vrai")
    condition = E.add(-1, (12, 140), comparison[:4] + u32(left, right), "Egal")
    assert E.add(-1, (12, 142), u32(condition, 1, sender) + u16(command) + u32(0) + b"\0" + b"\1", name) == trigger
    return trigger, left


def add_objects(E, source):
    s = E.sectors - 1
    c = Copier(E, source)
    c.read_textures()
    plate = common.target(source, oid(2, 21, PLATE_HOOK), -1)
    gate = common.target(source, oid(2, 101, GATE_HOOK), -1)
    assert plate.name.startswith("s01_mec_Dalle_pression_Grille") and gate.name.startswith("s01_mec_Porte")
    p, g = plate.bytes, gate.bytes
    position = lambda ref: struct.unpack_from("<3f", c.object(ref).bytes, 48)
    old = position(get(p, 20))
    move_plate = [PLATE[i] - old[i] for i in range(3)]
    barrier = c.object(get(g, 43)).bytes
    old = position(get(g, 20))
    v = [struct.unpack_from("<3f", barrier, 20 + 12 * i) for i in range(4)]
    middle = [(min(x[i] for x in v) + max(x[i] for x in v)) / 2 for i in range(3)]
    move_gate = [GATE[0] - middle[0], GATE[1] - old[1], GATE[2] - middle[2]]

    # A hole in the floor: the walkable one fits the ring around the plate, the visible one is hidden under its edge
    sector = oid(12, 4, SECTOR)
    floor = [i for i, b in enumerate(E.objects[(s, 12, 18)])]
    assert len(floor) == 1 and E.objects[(s, 12, 18)][0][4:] == F.make_ground(E, sector), "the floor is not the one from add_test_floor.py"
    ring = c.object(get(p, 32)).bytes
    hole = hole_of(ring, move_plate)
    ground = F.make_ground(E, sector, hole)
    E.objects[(s, 12, 18)][0] = u32(F.ground_size(ground, E.L)) + ground
    x, _, z = PLATE
    material, model = F.make_floor(E, (x - .65, z - .65, x + .65, z + .65))
    E.objects[(s, 10, 2)][0] = model

    # Models. The new nodes come after the background node of the sector
    root = oid(11, 2, 1)
    stone_ring = c.node(get(p, 20), root, PLATE)
    stone = c.node(get(p, 24), stone_ring)
    c.link(stone_ring, 77, stone)
    right = c.node(get(g, 20), root, [old[i] + move_gate[i] for i in range(3)])
    left = c.node(get(g, 47), right)
    c.link(right, 77, left)
    c.link(stone_ring, 73, right)
    background = E.objects[(s, 11, 10)][0]
    assert get(background, 73) & 0x1ffff == 11 | 9 << 6          # the node of the enemies is the last one
    c.link(right, 73, get(background, 73))
    E.objects[(s, 11, 10)][0] = put(background, 73, stone_ring)
    assert E.objects[(s, 9, 2)][0] == bytes(5)
    E.objects[(s, 9, 2)][0] = b"\0" + u32(len(c.textures)) + b"".join(c.textures)

    # Collision
    grounds = [c.ground(get(p, 28), move_plate, sector), c.ground(get(p, 32), move_plate, sector), c.ground(get(g, 43), move_gate, sector)]
    b = E.objects[(s, 12, 66)][0]
    n = struct.unpack_from("<H", b, 24)[0]
    E.objects[(s, 12, 66)][0] = b[:24] + u16(n + 3) + b[26:30 + 4 * n] + u32(*grounds) + b[30 + 4 * n:]

    # The two objects. Their events must be in place before the rules are written, so the links are calculated first
    plate_sound, gate_sound = c.sounds(get(p, 36)), c.sounds(get(g, 39))
    new_gate = add_hook(E, (2, 101, g[:20] + u32(right) + g[24:39] + u32(gate_sound, grounds[2], left) + g[51:63] + u32(0) + g[71:]), "test_gate")
    opened, pressed = add_rule(E, source, "Test plate opens gate", "test_plate :: Activation", 842, new_gate, OPEN)
    closed, released = add_rule(E, source, "Test plate closes gate", "test_plate :: Désactivation", 842, new_gate, CLOSE)
    events = u32(1, pressed, 0, 0, 0, 1, released)
    assert get(p, 40) == 1 and get(p, 56) == 1 and get(p, 64) == 3
    new_plate = add_hook(E, (2, 21, p[:20] + u32(stone_ring, stone, *grounds[:2], plate_sound) + events + p[80:]), "test_plate")

    # A rule group for the sector, off at the start like those of all sectors
    group = E.add(-1, (12, 163), u32(NONE, SECTOR, 0, 0, 2, opened, closed), "S10_Secteur_10 - test")
    b = E.objects[(-1, 12, 163)][0]
    assert get(b, 4) == 0 and len(b) == 20 + 4 * (get(b, 12) + get(b, 16))
    q = 20 + 4 * get(b, 12)
    E.objects[(-1, 12, 163)][0] = b[:12] + u32(get(b, 12) + 1) + b[16:q] + u32(group) + b[q:]
    b = E.objects[(-1, 1, 18)][0]
    E.objects[(-1, 1, 18)][0] = b[:4] + u32(get(b, 4) + 2, get(b, 8) + 2)
    print("plate", hex(new_plate), "gate", hex(new_gate), "| textures", len(c.textures), "recordings", len(c.recordings),
          "| new objects in the sector", len(c.done))


def main(target):
    if os.path.realpath(target) == os.path.realpath(common.GAME):
        sys.exit("This is the original game. Use a copy.")
    folder = os.path.join(target, f"LVL{LEVEL:03}")
    if not os.path.exists(folder):
        sys.exit("There is no level 11 in this folder. Run make_test_level.py first.")
    L = kwn.load_level(target, LEVEL, kwn.load_game(os.path.join(target, "GAME.KWN")))
    if L.num_sectors != SECTOR:
        sys.exit("The test level has no floor yet. Run add_test_floor.py first.")
    if any(o.cat == 2 and o.name and o.name.startswith("test_") for o in L.lvl.objects):
        sys.exit("The plate and the gate are already there. Nothing was changed.")
    E = F.Editable(L)
    old = [L.lvl.data] + [s.data for s in L.sectors]
    assert E.build() == old, "taking the level apart does not work"
    add_objects(E, common.level(3))
    files = E.build()
    changed = [i for i in range(1, 10) if files[i] != old[i]]
    assert not changed, changed
    for i, name in ((SECTOR, f"STR{LEVEL:02}_{SECTOR - 1:02}.KWN"), (0, f"LVL{LEVEL:02}.KWN")):
        with open(os.path.join(folder, name), "wb") as f:
            f.write(files[i])
    M = kwn.load_level(target, LEVEL, kwn.load_game(os.path.join(target, "GAME.KWN")))
    print("test level can be read again:", len(M.sectors[-1].objects), "objects in the new sector")


if __name__ == "__main__":
    main(sys.argv[1])
