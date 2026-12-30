"""Adds the test level to a COPY of the game: level 11, a copy of the original level 3. Chapter 1 of the menu starts it.

Usage: python make_test_level.py FOLDER_OF_THE_COPY
It reads the clean files from the folder in game-folder.txt and never writes there. It stops if the copy already has a
level 11 or a changed GAME.KWN. To go back: delete LVL011 and copy the original GAME.KWN again.
"""
import os
import shutil
import struct
import sys
import uuid

import common
import kwn

SOURCE, NUMBER, CHAPTER = 3, 11, b"N01_S01_EJeu_01_Start"
REF = b"\xfd\xff\xff\xff"
STAGE, SPAWN, STRUCTURE, STATE = [12 | i << 6 for i in (29, 35, 25, 32)]


def u32(x):
    return struct.pack("<I", x)


def new_uuid(text):
    return uuid.uuid5(uuid.NAMESPACE_DNS, "arthuritis.testlevel." + text).bytes


def after_name(b):
    return 2 + struct.unpack_from("<H", b)[0]


def main(target):
    source_game = os.path.join(common.GAME, "GAME.KWN")
    target_game = os.path.join(target, "GAME.KWN")
    folder = os.path.join(target, f"LVL{NUMBER:03}")
    if os.path.realpath(target) == os.path.realpath(common.GAME):
        sys.exit("This is the original game. Use a copy.")
    if os.path.exists(folder):
        sys.exit("There is already a level 11 in this folder. Nothing was changed.")
    g = common.game()
    data = g.data
    if open(target_game, "rb").read() != data:
        sys.exit("GAME.KWN in this folder is not the original one. Nothing was changed.")

    # Take GAME.KWN apart: header with the lists of UUIDs, objects, names
    c = kwn.Cur(data)
    count = c.u32()
    c.raw(20)
    header, seen = [], 0
    while seen < count:
        full, n, has = c.u32(), c.u32(), c.u8()
        header.append([full, has, [c.raw(16) if has else None for _ in range(n)]])
        seen += n
    it = iter(g.objects)
    objects = {full: [next(it).bytes for _ in ids] for full, _, ids in header}
    names = data[g.objects[-1].end:len(data) - len(g.tail)]

    def build():
        out = bytearray(u32(sum(len(ids) for _, _, ids in header)) + data[4:24])
        for full, has, ids in header:
            out += u32(full) + u32(len(ids)) + bytes([has]) + b"".join(x for x in ids if x)
        for full, _, _ in header:
            for b in objects[full]:
                out += u32(len(out) + 4 + len(b)) + b
        return bytes(out) + names + g.tail

    assert build() == data, "taking GAME.KWN apart does not work"

    by_type = lambda i: [o for o in g.objects if (o.cat, o.cls) == (12, i)]
    raw_name = lambda o: o.bytes[2:after_name(o.bytes)]
    stage = [o for o in by_type(29) if raw_name(o).startswith(b"N%02d_" % SOURCE)][0]
    menu_stage = [o for o in by_type(29) if raw_name(o).startswith(b"N00_")][0]
    spawns = [o for o in by_type(35) if stage.uuid in o.bytes]

    # Start points: one new one for each of the source level, so that no checkpoint leads back to the original level
    stage_uuid = new_uuid("stage")
    spawn_uuid = {o.uuid: new_uuid("spawn%d" % i) for i, o in enumerate(spawns)}
    new_spawns = []
    for o in spawns:
        b = o.bytes.replace(stage.uuid, stage_uuid)
        p = after_name(b)
        new_spawns.append((spawn_uuid[o.uuid], b[:2] + b"N%02d_" % NUMBER + b[6:p] + b[p:]))
    start = [o for o in spawns if raw_name(o).endswith(b"_Spwn_Start")][0]

    # Stage: like the one of the menu, without any game steps. The game steps stay with the original level
    title = b"N%02d_Niv_test" % NUMBER
    b = menu_stage.bytes
    p = after_name(b)
    number, modules, count_spawns = struct.unpack_from("<I", b, p + 8)[0], struct.unpack_from("<I", b, p + 28)[0], struct.unpack_from("<I", b, p + 32)[0]
    assert (number, modules, count_spawns) == (0, 0, 1)
    new_stage = (struct.pack("<H", len(title)) + title + b[p:p + 8] + u32(NUMBER) + new_uuid("stage.inner") + u32(0)
                 + u32(len(new_spawns)) + b"".join(REF + x for x, _ in new_spawns) + b[p + 36 + 20:])

    # Structure: lists of all stages and start points
    s = objects[STRUCTURE][0]
    assert struct.unpack_from("<I", s, 8)[0] == 14 and struct.unpack_from("<I", s, 1824)[0] == 191
    end = 1828 + 191 * 20
    s = (s[:8] + u32(15) + s[12:12 + 280] + REF + stage_uuid + s[12 + 280:1824]
         + u32(191 + len(new_spawns)) + s[1828:end] + b"".join(REF + x for x, _ in new_spawns) + s[end:])
    objects[STRUCTURE][0] = s

    # Chapter 1 gets the contents of chapter 3 with the new start point, but keeps its own name
    states = by_type(32)
    chapter = [i for i, o in enumerate(states) if raw_name(o) == CHAPTER][0]
    model = [o for o in states if start.uuid == o.bytes[after_name(o.bytes) + 12:after_name(o.bytes) + 28]
             and b"_S01_EJeu" in raw_name(o)][0]
    m = model.bytes
    assert m.count(start.uuid) == 1
    objects[STATE][chapter] = struct.pack("<H", len(CHAPTER)) + CHAPTER + m[after_name(m):].replace(start.uuid, spawn_uuid[start.uuid])

    for entry in header:
        if entry[0] == STAGE:
            entry[2].append(stage_uuid)
        if entry[0] == SPAWN:
            entry[2] += [x for x, _ in new_spawns]
    objects[STAGE].append(new_stage)
    objects[SPAWN] += [x for _, x in new_spawns]

    def name_entry(id_, text):
        return REF + id_ + struct.pack("<H", len(text)) + text + u32(0) + u32(0xffffffff) + bytes(16) + u32(0xffffffff) * 2

    group = b" (Structure de jeu"
    extra = [name_entry(stage_uuid, title + group + b")")]
    extra += [name_entry(x, b[2:after_name(b)] + group + b"/" + title + b")") for x, b in new_spawns]
    names = u32(struct.unpack_from("<I", names)[0] + len(extra)) + names[4:] + b"".join(extra)
    new_game = build()

    # The level: same files with another number, and its own stage and start points
    source = os.path.join(common.GAME, f"LVL{SOURCE:03}")
    L = common.level(SOURCE)
    old, new = f"{SOURCE:02}", f"{NUMBER:02}"
    os.mkdir(folder)
    for f in sorted(os.listdir(source)):
        path = os.path.join(source, f)
        if os.path.isdir(path):
            shutil.copytree(path, os.path.join(folder, f))
            continue
        if f == f"LVL{old}.KWN": to = f"LVL{new}.KWN"
        elif f.startswith(f"STR{old}_"): to = f"STR{new}_" + f[6:]
        elif "LLOC" in f: to = f.replace("LLOC" + old, "LLOC" + new)
        else: raise SystemExit("unknown file " + f)
        shutil.copyfile(path, os.path.join(folder, to))
    path = os.path.join(folder, f"LVL{new}.KWN")
    level = open(path, "rb").read()
    q = level.find(stage.uuid)
    assert 0 < q < L.table_end
    level = level[:q] + stage_uuid + level[q + 16:]
    replaced = 0
    for a, b in spawn_uuid.items():
        replaced += level.count(a)
        level = level.replace(a, b)
    open(path, "wb").write(level)
    open(target_game, "wb").write(new_game)
    print(f"level {NUMBER} made from level {SOURCE}: {len(new_spawns)} start points, replaced {replaced} times. Chapter 1 starts it.")

    x = kwn.load_game(target_game)
    assert len(x.objects) == len(g.objects) + 1 + len(new_spawns) and x.tail == g.tail
    print("GAME.KWN can be read again:", len(x.objects), "objects")


if __name__ == "__main__":
    main(sys.argv[1])
