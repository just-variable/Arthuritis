"""Lets Qwen write texts, without an agent: this script asks, checks every answer and asks again if something is wrong.

  python arthuritis/tools/qwen_texts.py names        short English names for all that are longer than 30 characters
  python arthuritis/tools/qwen_texts.py recheck      asks again for short names that lost an important word, such as "deactivation"
  python arthuritis/tools/qwen_texts.py types        one sentence and a group for each object type
  add --limit 40 to do only the first 40

It can be stopped at any time and continues where it was. Results: arthuritis/data/*.tsv
"""
import csv
import json
import os
import re
import sys
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.dirname(HERE)
ROOT = os.path.dirname(ART)
sys.path.insert(0, os.path.join(ROOT, "arthur-research", "tools"))
import run_queue as rq  # noqa: E402

DATA = os.path.join(ART, "data")
MAX = 30
GROUPS = ["mechanism", "platform", "enemy", "character", "item", "effect", "sound", "camera", "scene", "zone", "menu", "logic", "world", "other"]


def tsv(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8", newline="") as f:
        return [r for r in csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE) if r]


def add(path, rows):
    with open(path, "a", encoding="utf-8", newline="") as f:
        for r in rows:
            f.write("\t".join(r) + "\n")


def ask(prompt, schema, temperature):
    body = {"model": "qwen3-coder-next", "messages": [{"role": "user", "content": prompt}], "temperature": temperature, "max_tokens": 4000,
            "response_format": {"type": "json_schema", "json_schema": {"name": "answer", "schema": schema}}}
    r = urllib.request.Request(rq.server() + "/v1/chat/completions", json.dumps(body).encode(), {"Content-Type": "application/json"})
    return json.loads(json.load(urllib.request.urlopen(r, timeout=600))["choices"][0]["message"]["content"])


def ask_lines(prompt, temperature):
    """Plain lines "12. Text". Twice as fast as JSON."""
    body = {"model": "qwen3-coder-next", "messages": [{"role": "user", "content": prompt}], "temperature": temperature, "max_tokens": 1500}
    r = urllib.request.Request(rq.server() + "/v1/chat/completions", json.dumps(body).encode(), {"Content-Type": "application/json"})
    text = json.load(urllib.request.urlopen(r, timeout=180))["choices"][0]["message"]["content"]
    return [(int(m[1]), m[2]) for m in re.finditer(r"^\s*(\d+)[.)]\s*(.+?)\s*$", text, re.M)]


def easy(name):
    """The harmless first rules of cleanName and shortenName in arthuritis/app/Names.cpp. If the result fits, Qwen is not needed."""
    s = re.sub(r"^[sS]\d\d(?!\d)[_ -]*", "", name)
    s = re.sub(r"^(mec|vie|her|MEC|VIE|Dct|Dom)_", "", s)
    s = re.sub(r"^N\d\d_M\d\d_Mod_(S\d\d_)?", "", s)
    s = s.replace(" :: ", ", ").replace("_", " ")
    for a, b in ((r"^(sector|secteur) ?\d+ *- *", ""), (r"^\(step ?\w+\) *", ""), (r" +is the current state", " active"), (r"\bcinemati(c|que)\b", "scene"),
                 (r"\bcine\b", "scene"), (r" +:", ":"), (r"\b(the|a|an) +", "")):
        s = re.sub(a, b, s, flags=re.I)
    s = re.sub(r"\s+", " ", s).strip(" ,-:;")
    return s[:1].upper() + s[1:]


def repair(full, short):
    """Qwen takes a number at the start of a name for the number of the line and leaves it out: put it back."""
    short = short[0].upper() + short[1:] if short else short
    first = re.match(r"\d+", full)
    if first and numbers(short) != numbers(full) and numbers(first[0] + " " + short) == numbers(full):
        return first[0] + " " + short
    return short


def numbers(s):
    return sorted(re.findall(r"\d+", s))


NAMES = """These are names of things and rules in a video game level (Arthur and the Minimoys). Make each name short and clear for a list in a level editor.
- Very short: at most 4 words and 28 characters, numbers included.
- Simple English. Keep the words that tell it apart from similar names. Drop filler words.
- Keep every number, exactly as it is, and every abbreviation in capital letters that you do not know.
- No underscores, use spaces. Start with a capital letter. Do not invent anything.
Examples:
"Progression Music Start, Door opened by the block" -> "Progress music, door by block"
"Mogoth is balanced again after relay point 2" -> "Mogoth balanced at relay 2"
"Heroes_too_far_from_the_zone_during_fight" -> "Heroes too far in fight"

Answer with one line for each name, nothing else: the number, a dot and the short name.

"""


def names(limit):
    out = os.path.join(DATA, "short-names.tsv")
    done = {r[0] for r in tsv(out)}
    todo = {}
    for r in tsv(os.path.join(ROOT, "resources", "Names_Arthur.tsv")):
        if len(r) > 1 and len(easy(r[1])) > MAX and r[1] not in done:
            todo.setdefault(r[1], None)
    todo = list(todo)[:limit]
    # similar names next to each other, so that Qwen sees what tells them apart
    todo.sort(key=str.lower)
    print(f"{len(todo)} names to do, {len(done)} done", flush=True)
    failed, t0, count, lost = [], time.time(), 0, 0
    for i in range(0, len(todo), 30):
        rest = todo[i:i + 30]
        taken, tried = {}, {}
        for attempt in range(3):
            # Qwen cannot count characters, so it is told how much too long its answer was
            lines = []
            for n, x in enumerate(rest, 1):
                last = tried.get(x)
                note = "" if not last else f"   (not \"{last}\": {len(last) - 28} characters too long, leave out words)" if len(last) > MAX else f"   (not \"{last}\": it lost a number or is used already)"
                lines.append(f"{n}. {easy(x)}{note}")
            text = NAMES + "\n".join(lines)
            try:
                ans = ask_lines(text, 0.3 + 0.2 * attempt)
            except (ValueError, KeyError, OSError) as e:
                print("  no usable answer:", type(e).__name__, flush=True)
                lost += 1
                if lost == 5:
                    sys.exit("The server does not answer. Start this again later, it continues here.")
                time.sleep(3)
                continue
            lost = 0
            for n, short in ans:
                if not 1 <= n <= len(rest):
                    continue
                full, s = rest[n - 1], re.sub(r"\s+", " ", short.replace("_", " ")).strip(" .\"")
                s = repair(easy(full), s)
                tried[full] = s
                if s and len(s) <= (MAX + 6 if attempt == 2 else MAX) and numbers(s) == numbers(easy(full)) and (attempt >= 2 or s.lower() not in taken.values()) and full not in taken:  # Arthuritis numbers equal names and cuts the last characters
                    taken[full] = s.lower()
                    add(out, [[full, s]])
            rest = [x for x in rest if x not in taken]
            if not rest:
                break
        failed += rest
        count += len(taken)
        print(f"  {min(i + 30, len(todo))}/{len(todo)}, not solved {len(failed)}, {(time.time() - t0) / max(count, 1):.2f} s per name", flush=True)
    with open(os.path.join(DATA, "short-names-open.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(failed))


# Words that tell a thing apart from its counterpart. Each line: words in the long name, and beginnings of words that are good enough in the short one
IMPORTANT = [
    (r"no longer|not|never|without|cannot|doesn't|isn't", "no not never without cannot doesn isn un hidden gone"),
    (r"deactivat\w*|desactivat\w*|disabl\w*|off", "deact off disab stop inactiv"),
    (r"activat\w*|reactivat\w*|enabl\w*", "act react on enab start open"),
    (r"opening|opens?|opened", "open"), (r"closing|closes|closed|closure", "clos shut"),
    (r"start\w*|launch\w*|beginning", "start launch begin go play intro"), (r"stop\w*", "stop end halt"),
    (r"end|ends|ended|ending|finish\w*|completed?", "end finish complet done over stop"),
    (r"before", "before pre"), (r"after", "after post"), (r"attack\w*", "attack fight hit"), (r"despawn\w*", "despawn"),
    (r"entrance|enters?|entering|entry", "ent in"), (r"exit\w*|leaves|leaving", "exit leav out"),
    (r"loaded|loading", "load"), (r"unload\w*", "unload"), (r"disappear\w*|hid\w*", "disap hid gone vanish"),
    (r"descent|descends?|fall\w*", "desc fall down low drop"), (r"left", "left"), (r"right", "right"),
    (r"fast", "fast"), (r"slow", "slow"), (r"normal", "normal norm"), (r"mega\w*", "mega"), (r"very", "very"), (r"special", "special spec"),
    (r"detector", "det"), (r"timer", "timer"), (r"jingle", "jingle"), (r"music", "music"), (r"camera", "cam"), (r"safety", "safe"), (r"teleport\w*", "tele"),
]


def lost_words(full, short):
    words = re.findall(r"[a-z']+", short.lower())
    result = []
    for pattern, good in IMPORTANT:
        found = re.search(r"(?<![A-Za-z])(" + pattern + r")(?![A-Za-z])", full.replace("_", " "), re.I)
        if found and not any(w.startswith(g) for w in words for g in good.split()):
            result.append(found[1])
    last = re.search(r"[ _]([A-Z])\W*$", full)      # "window_A" and "window_B"
    if last and not re.search(r"(?<![A-Za-z])" + last[1] + r"(?![a-z])", short):
        result.append(last[1])
    return result


def recheck(limit):
    path, checked = os.path.join(DATA, "short-names.tsv"), os.path.join(DATA, "short-names-checked.txt")
    short = {r[0]: r[1] for r in tsv(path)}
    done = {r[0] for r in tsv(checked)}
    todo = sorted((x for x in short if x not in done and lost_words(easy(x), short[x])), key=str.lower)[:limit]
    print(f"{len(todo)} of {len(short)} names lost an important word", flush=True)
    better, t0, lost = 0, time.time(), 0
    for i in range(0, len(todo), 20):
        batch = todo[i:i + 20]
        rest = list(batch)
        for attempt in range(3):
            lines = [f"{n}. {easy(x)}   (must contain: {', '.join(lost_words(easy(x), short[x]))})" for n, x in enumerate(rest, 1)]
            text = NAMES + "The words after \"must contain\" are the most important ones. You may write them shorter, such as \"deact.\" for deactivation. Leave out other words instead.\n\n" + "\n".join(lines)
            try:
                ans = ask_lines(text, 0.3 + 0.2 * attempt)
            except (ValueError, KeyError, OSError) as e:
                print("  no usable answer:", type(e).__name__, flush=True)
                lost += 1
                if lost == 5:
                    sys.exit("The server does not answer. Start this again later, it continues here.")
                time.sleep(3)
                continue
            lost = 0
            for n, s in ans:
                if not 1 <= n <= len(rest):
                    continue
                full = rest[n - 1]
                s = repair(easy(full), re.sub(r"\s+", " ", re.sub(r"\(must contain.*", "", s).replace("_", " ")).strip(" .\""))
                if s and len(s) <= MAX and numbers(s) == numbers(easy(full)) and set(lost_words(easy(full), s)) < set(lost_words(easy(full), short[full])):
                    short[full] = s
            rest = [x for x in rest if lost_words(easy(x), short[x])]
            if not rest:
                break
        better += len(batch) - len(rest)
        with open(path + ".new", "w", encoding="utf-8", newline="") as f:
            f.write("".join(f"{a}\t{b}\n" for a, b in short.items()))
        os.replace(path + ".new", path)
        add(checked, [[x] for x in batch])
        print(f"  {min(i + 20, len(todo))}/{len(todo)}, good now {better}, {(time.time() - t0) / (i + len(batch)):.2f} s per name", flush=True)


TYPES = """An editor for the video game Arthur and the Minimoys shows a short explanation for each type of object. Write it for this type.
- "text": one simple sentence, at most 110 characters, that says what this thing is or does in a level. No file format details, no numbers of types.
- Use only what the notes say. If they do not say what it does, write exactly: Unknown.
- "group": the best fitting one of: {groups}

Name of the type: {name}
Notes:
{notes}
"""


def types(limit):
    out = os.path.join(DATA, "types.tsv")
    done = {(r[0], r[1]) for r in tsv(out)}
    schema = {"type": "object", "properties": {"text": {"type": "string"}, "group": {"type": "string", "enum": GROUPS}}, "required": ["text", "group"]}
    todo = [r for r in tsv(os.path.join(ROOT, "resources", "Types_Arthur.tsv")) if (r[0], r[1]) not in done][:limit]
    print(f"{len(todo)} types to do, {len(done)} done", flush=True)
    for i, (cat, cls, name) in enumerate(todo, 1):
        path = os.path.join(ROOT, "facts", f"class-{cat}-{cls}.md")
        notes = open(path, encoding="utf-8").read()[:3000] if os.path.exists(path) else "(none, only the name is known)"
        for attempt in range(3):
            try:
                a = ask(TYPES.format(groups=", ".join(GROUPS), name=name, notes=notes), schema, 0.3 + 0.2 * attempt)
            except (ValueError, KeyError, OSError) as e:
                print("  no usable answer:", type(e).__name__, flush=True)
                continue
            text = re.sub(r"\s+", " ", a["text"]).strip()
            if text and len(text) <= 120 and "(" not in text[:3] and not re.search(r"\(\d+,\d+\)", text):
                add(out, [[cat, cls, name, a["group"], text]])
                break
        if i % 20 == 0 or i == len(todo):
            print(f"  {i}/{len(todo)}", flush=True)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    a = sys.argv[1:]
    lim = int(a[a.index("--limit") + 1]) if "--limit" in a else None
    if not a or a[0] not in ("names", "types", "recheck"):
        sys.exit(__doc__)
    rq.wait_idle(3)
    {"names": names, "types": types, "recheck": recheck}[a[0]](lim)
