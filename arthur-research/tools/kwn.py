"""Read-only reader for Arthur (PC) GAME, LVL and STR containers.

It finds every object and its exact bytes. It does not interpret object contents.
Layout follows KEnvironment.cpp (loadGame, loadLevel, loadSector) at commit d606cfc.
Every stored offset is checked. A mismatch raises FormatError; nothing is skipped or guessed.
"""
import os
import struct

ORDER = [9, 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14]   # KEnvironment.cpp:23-26
INST = {0: "Globally", 1: "LevelUnique", 2: "SectorShared"}
CATEGORIES = ["Manager", "Service", "Hook", "HookLife", "Group", "GroupLife", "Component", "Camera",
              "CineBloc", "Dictionary", "Geometry", "Node", "Logic", "Graphic", "Error"]


class FormatError(Exception):
    pass


class Cur:
    def __init__(self, data, pos=0):
        self.d, self.p = data, pos

    def _u(self, fmt, n):
        if self.p + n > len(self.d):
            raise FormatError(f"read past end at 0x{self.p:X}")
        v = struct.unpack_from(fmt, self.d, self.p)[0]
        self.p += n
        return v

    def u8(self): return self._u("<B", 1)
    def u16(self): return self._u("<H", 2)
    def u32(self): return self._u("<I", 4)
    def i32(self): return self._u("<i", 4)
    def f32(self): return self._u("<f", 4)

    def raw(self, n):
        if self.p + n > len(self.d):
            raise FormatError(f"read past end at 0x{self.p:X}")
        v = self.d[self.p:self.p + n]
        self.p += n
        return v

    def expect(self, value, what):
        if self.p != value:
            raise FormatError(f"{what}: at 0x{self.p:X}, file says 0x{value:X}")


class Obj:
    """One object. sector: -1 = level file, 0.. = STR file, 'game' = GAME.KWN."""
    __slots__ = ("cat", "cls", "index", "sector", "start", "end", "file", "uuid", "kind", "name")

    def __init__(self, cat, cls, index, sector, start, end, file, uuid=None, kind="object"):
        self.cat, self.cls, self.index, self.sector = cat, cls, index, sector
        self.start, self.end, self.file, self.uuid, self.kind = start, end, file, uuid, kind
        self.name = None

    @property
    def size(self): return self.end - self.start
    @property
    def id(self): return self.cat | (self.cls << 6) | (self.index << 17)
    @property
    def bytes(self): return self.file.data[self.start:self.end]

    def label(self):
        where = {-1: "LVL", "game": "GAME"}.get(self.sector, f"STR{self.sector}")
        extra = " (level data of global)" if self.kind == "global" else ""
        return f"{where} ({self.cat},{self.cls}) #{self.index}{extra}" + (f" '{self.name}'" if self.name else "")


class KFile:
    def __init__(self, path):
        self.path = path
        with open(path, "rb") as f:
            self.data = f.read()
        self.objects = []
        self.regions = []      # (start, end, description) of everything that is not object data


def read_ref(c):
    """Object reference: u32 id, or 0xFFFFFFFD + 16-byte UUID."""
    v = c.u32()
    return ("uuid", c.raw(16)) if v == 0xFFFFFFFD else ("id", v)


def read_names(c, count):
    out = []
    for _ in range(count):
        ref = read_ref(c)
        name = c.raw(c.u16()).decode("latin-1")
        other = c.u32()
        user = read_ref(c)
        zeros = c.raw(16)
        user2 = read_ref(c)
        last = c.u32()
        if zeros != bytes(16) or last != 0xFFFFFFFF:
            raise FormatError(f"name entry has unexpected constants near 0x{c.p:X}")
        out.append((ref, name, other, user, user2))
    return out


def load_game(path):
    f = KFile(path)
    c = Cur(f.data)
    n = c.u32()
    f.uuid = c.raw(16)
    f.manager_id = c.u32()
    while len(f.objects) < n:
        fid, count, has = c.u32(), c.u32(), c.u8()
        for i in range(count):
            f.objects.append(Obj(fid & 63, fid >> 6, i, "game", 0, 0, f, c.raw(16) if has else None))
    f.regions.append((0, c.p, "GAME header"))
    for o in f.objects:
        end = c.u32()
        o.start, o.end = c.p, end
        if end < c.p or end > len(f.data):
            raise FormatError(f"bad object end 0x{end:X}")
        c.p = end
    s = c.p
    f.names = read_names(c, c.u32())
    f.regions.append((s, c.p, "GAME name table"))
    f.tail = f.data[c.p:]      # bytes after the name table, which the editor never reads
    by_uuid = {o.uuid: o for o in f.objects if o.uuid}
    by_id = {o.id: o for o in f.objects}
    for ref, name, *_ in f.names:
        o = by_uuid.get(ref[1]) if ref[0] == "uuid" else by_id.get(ref[1])
        if o:
            o.name = name
    return f


class Level:
    """lvl: KFile, sectors: [KFile], classes[(cat, cls)] = dict with inst, total, count, globs, globByte."""

    def objects(self):
        yield from self.lvl.objects
        for s in self.sectors:
            yield from s.objects

    def resolve(self, ref, sector):
        """Return the object a reference points to, None for null. KeyError if nothing is there."""
        if ref[0] == "uuid":
            return self.by_uuid[ref[1]]
        v = ref[1]
        if v == 0xFFFFFFFF:
            return None
        key = (v & 63, (v >> 6) & 2047, v >> 17)
        if key in self.unique:
            return self.unique[key]
        return self.shared.get((sector,) + key) or self.shared[(-1,) + key]


def _category_data(c, f, counts, sector, level):
    for cat in ORDER:
        n = c.u16()
        cat_end = c.u32()
        used = 0
        for cls, info in enumerate(counts[cat]):
            globs = info["globs"] if sector == -1 else []
            if not info["n"] and not globs:
                continue
            used += 1
            cls_end = c.u32()
            start_id = 0
            if sector != -1:
                start_id = c.u16()
                if start_id != info["start"]:
                    raise FormatError(f"start id of ({cat},{cls}) is {start_id}, expected {info['start']}")
            elif info["inst"] != 0:
                if c.u16() != len(globs):
                    raise FormatError(f"global count mismatch for ({cat},{cls})")
                for gi, g in enumerate(globs):
                    end = c.u32()
                    f.objects.append(Obj(cat, cls, gi, -1, c.p, end, f, g, "global"))
                    c.p = end
                if c.u16() != 0:
                    raise FormatError("level start id is not 0")
            for i in range(info["n"]):
                end = c.u32()
                if end < c.p or end > cls_end:
                    raise FormatError(f"bad object end 0x{end:X} in ({cat},{cls})")
                uuid = info["uuids"][i] if sector == -1 and info["uuids"] else None
                f.objects.append(Obj(cat, cls, start_id + i, sector, c.p, end, f, uuid))
                c.p = end
            c.expect(cls_end, f"end of class ({cat},{cls})")
        if used != n:
            raise FormatError(f"category {cat}: {n} classes stored, {used} found")
        c.expect(cat_end, f"end of category {cat}")


def load_level(folder, num, game=None):
    """folder = game folder. game = result of load_game, used to resolve global objects."""
    L = Level()
    d = os.path.join(folder, f"LVL{num:03}")
    f = L.lvl = KFile(os.path.join(d, f"LVL{num:02}.KWN"))
    c = Cur(f.data)
    L.header_end = c.u32()
    L.num_sectors = c.u8()
    L.game_uuid = c.raw(16)
    L.unk2 = c.u32()
    f.regions.append((0, c.p, "LVL header start"))
    table = c.p
    L.classes, counts = {}, []
    for cat in range(15):
        row = []
        for cls in range(c.u16()):
            total, n, ng, gb, inst = c.u16(), c.u16(), c.u16(), c.u8(), c.u8()
            info = dict(total=total, n=n, globByte=gb, inst=inst, start=0,
                        globs=[c.raw(16) for _ in range(ng)], uuids=[c.raw(16) for _ in range(n)] if gb else [])
            row.append(info)
            L.classes[(cat, cls)] = info
        counts.append(row)
    L.table_end = c.p
    f.regions.append((table, c.p, "class table"))
    L.eight = c.raw(8)
    f.regions.append((c.p - 8, c.p, "8 bytes after class table"))
    _category_data(c, f, counts, -1, L)
    s = c.p
    off = c.u32()
    c.expect(off, "name table offset")
    if c.u32() != 1 + L.num_sectors:
        raise FormatError("wrong number of name tables")
    L.names = [read_names(c, c.u32()) for _ in range(1 + L.num_sectors)]
    f.regions.append((s, c.p, "name tables"))
    L.tail = f.data[c.p:]
    L.sectors = []
    running = {k: v["n"] for k, v in L.classes.items()}
    for si in range(L.num_sectors):
        sf = KFile(os.path.join(d, f"STR{num:02}_{si:02}.KWN"))
        sc = Cur(sf.data)
        scounts = []
        for cat in range(15):
            row = []
            nc = sc.u16()
            if nc != len(counts[cat]):
                raise FormatError(f"STR{si} category {cat} has {nc} classes, LVL has {len(counts[cat])}")
            for cls in range(nc):
                n = sc.u16()
                info = L.classes[(cat, cls)]
                start = info["n"] if info["inst"] == 2 else running[(cat, cls)]
                row.append(dict(n=n, start=start))
                running[(cat, cls)] += n
            scounts.append(row)
        sf.regions.append((0, sc.p, "STR class table"))
        _category_data(sc, sf, scounts, si, L)
        sc.expect(len(sf.data), f"end of STR{si}")
        L.sectors.append(sf)
    L.unique, L.shared, L.by_uuid = {}, {}, {}
    if game:
        L.by_uuid.update({o.uuid: o for o in game.objects if o.uuid})
    for o in L.objects():
        if o.kind != "object":
            continue
        key = (o.cat, o.cls, o.index)
        if L.classes[(o.cat, o.cls)]["inst"] == 2:
            L.shared[(o.sector,) + key] = o
        else:
            L.unique[key] = o
        if o.uuid:
            L.by_uuid[o.uuid] = o
    for ti, tab in enumerate(L.names):
        for ref, name, *_ in tab:
            try:
                o = L.resolve(ref, ti - 1)
            except KeyError:
                continue
            if o and not o.name:
                o.name = name
    return L


def levels(folder):
    return [n for n in range(100) if os.path.exists(os.path.join(folder, f"LVL{n:03}", f"LVL{n:02}.KWN"))]
