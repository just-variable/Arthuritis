"""Shared helpers. The game folder is read from arthur-research/game-folder.txt so no command needs it."""
import os
import struct
import sys
from functools import lru_cache
import classinfo
import kwn

# clean game files, read only. The folder is written in arthur-research/game-folder.txt
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "game-folder.txt"), encoding="utf-8") as _f:
    GAME = _f.read().strip()
sys.stdout.reconfigure(encoding="utf-8")


@lru_cache(None)
def game():
    return kwn.load_game(GAME + "/GAME.KWN")


@lru_cache(None)
def level(n):
    return kwn.load_level(GAME, n, game())


@lru_cache(None)
def registered():
    return classinfo.arthur_classes()[0]


@lru_cache(None)
def _others():
    return classinfo.other_names()


def cname(cat, cls):
    r = registered().get((cat, cls))
    if r:
        return f"({cat},{cls}) {r['name']}"
    o = _others().get((cat, cls))
    return f"({cat},{cls})" + (f" maybe {'/'.join(o)}" if o else "")


def instances(cat, cls, kind="object"):
    """Yield (level number, Level, Obj). kind: object, global (level data of a global) or game (in GAME.KWN)."""
    if kind == "game":
        for o in game().objects:
            if (o.cat, o.cls) == (cat, cls):
                yield 0, level(0), o
        return
    for n in kwn.levels(GAME):
        L = level(n)
        for o in L.objects():
            if (o.cat, o.cls) == (cat, cls) and o.kind == kind:
                yield n, L, o


def target(L, value, sector):
    """Object for a u32 id, or None. Shared classes are searched in the given sector, then in the level file."""
    key = (value & 63, (value >> 6) & 2047, value >> 17)
    if key[0] > 14:
        return None
    return L.unique.get(key) or L.shared.get((sector,) + key) or L.shared.get((-1,) + key)


def target_any(L, value):
    """Like target, but accepts a shared object from any sector. For fields whose sector is not known yet."""
    for s in range(-1, L.num_sectors):
        t = target(L, value, s)
        if t:
            return t
    return None
