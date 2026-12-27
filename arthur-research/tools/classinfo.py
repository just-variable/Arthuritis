"""Work out, from the editor source, which classes are registered for Arthur and how each is stored.

full  = every field is listed in the source
tail  = CKPartlyUnknown: known fields first, then raw bytes
raw   = not registered: the whole object is raw bytes
"""
import glob
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
HEADERS = ["CoreClasses/*.h", "GameClasses/CKGameX1.h", "GameClasses/CKGameX2.h", "GameClasses/CKGameOG.h"]
BASE_CAT = {"CKManager": 0, "CKService": 1, "CKHook": 2, "CKHookLife": 3, "CKGroup": 4, "CKGroupLife": 5,
            "CKComponent": 6, "CKCameraBase": 7, "CKCinematicNode": 8, "CKDictionary": 9, "CKAnyGeometry": 10, "IKRenderable": 13,
            "CKSceneNode": 11, "CKLogic": 12, "CKGraphical": 13}


def _split(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        depth += (ch in "<(") - (ch in ">)")
        if ch == "," and depth == 0:
            out.append(cur.strip()); cur = ""
        else:
            cur += ch
    return out + [cur.strip()]


def parse_headers():
    decl = {}
    for pat in HEADERS:
        for path in glob.glob(os.path.join(ROOT, pat)):
            ns = {"CKGameX1.h": "GameX1", "CKGameX2.h": "GameX2", "CKGameOG.h": "GameOG"}.get(os.path.basename(path), "")
            for no, line in enumerate(open(path, encoding="latin-1"), 1):
                m = re.match(r"\s*(?:template\s*<.*?>\s*)?struct\s+(\w+)\s*(?:final\s*)?:\s*(?:public\s+)?(.+?)\s*(?:\{.*)?$", line)
                if m and not line.strip().startswith("//"):
                    decl[(ns, m[1])] = (m[2].rstrip("{ ;"), os.path.relpath(path, ROOT).replace("\\", "/"), no)
    return decl


def describe(decl, ns, name, seen=()):
    """-> (category, own id, parent name, has raw tail)"""
    if name in BASE_CAT:
        return (BASE_CAT[name], None, None, False)
    key = (ns, name) if (ns, name) in decl else ("", name)
    if key not in decl or key in seen:
        return (BASE_CAT.get(name), None, None, False)
    base = decl[key][0]
    m = re.match(r"(\w+(?:::\w+)?)<(.*)>$", base)
    cid, tail, parent = None, False, base
    if m and m[1] == "CKCategory":
        return (int(m[2]), None, None, False)
    if m:
        a = _split(m[2])
        tail = m[1] == "CKPartlyUnknown"
        nums = [x for x in a if re.fullmatch(r"0x[0-9A-Fa-f]+|\d+", x)]
        cid = int(nums[0], 0) if nums else None
        if m[1] == "CKGraphicalRenderable":
            return (13, cid, None, False)
        names = [x for x in a if x not in nums and x.split("::")[-1] != name]
        parent = names[-1] if names else None
        while parent and (mm := re.match(r"\w+<(.*)>$", parent)):
            parent = _split(mm[1])[-1]
    pns, pname = ns, parent
    if parent and "::" in parent:
        pns, pname = parent.split("::")
    cat = describe(decl, pns, pname, seen + (key,))[0] if pname else None
    return (cat, cid, parent, tail)


def arthur_classes():
    """{(cat, id): dict(name, mode, src)}; also returns names that could not be resolved."""
    decl = parse_headers()
    src = open(os.path.join(ROOT, "ClassRegister.cpp"), encoding="latin-1").read()
    body = src[src.index("static void registerClassesForArthur"):]
    body = body[:body.index("\n}")]
    out, bad = {}, []
    for line in body.splitlines():
        if line.strip().startswith("//"):
            continue
        m = re.search(r"addFactory<(.+)>\(\)", line)
        if not m:
            continue
        full = m[1]
        if pm := re.match(r"CKPartlyUnknown<(\w+)::(\w+), (\d+)>", full):
            cat = describe(decl, pm[1], pm[2])[0]
            out[(cat, int(pm[3]))] = dict(name=pm[2], mode="tail", src="ClassRegister.cpp")
            continue
        ns, name = full.split("::") if "::" in full else ("", full)
        cat, cid, _, tail = describe(decl, ns, name)
        if cat is None or cid is None or (cat, cid) in out:
            bad.append((full, cat, cid)); continue
        d = decl.get((ns, name)) or decl.get(("", name))
        out[(cat, cid)] = dict(name=full, mode="tail" if tail else "full", src=f"{d[1]}:{d[2]}")
    return out, bad


def other_names():
    """Names the source gives to classes that are not registered for Arthur: {(cat,id): [names]}"""
    decl, out = parse_headers(), {}
    for ns, name in decl:
        cat, cid, _, _ = describe(decl, ns, name)
        if cat is not None and cid is not None:
            out.setdefault((cat, cid), []).append(f"{ns}::{name}" if ns else name)
    return out


if __name__ == "__main__":
    c, bad = arthur_classes()
    print(len(c), "registered;", "unresolved:", bad)
