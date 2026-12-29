"""Lets Qwen write texts, without an agent: this script asks, checks every answer and asks again if something is wrong.

  python arthuritis/tools/qwen_texts.py names        short English names for all that are longer than 30 characters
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


def numbers(s):
    return sorted(re.findall(r"\d+", s))


NAMES = """These are names of things and rules in a video game level (Arthur and the Minimoys). Make each name short and clear for a list in a level editor.
- At most 28 characters. Count carefully: that is about 4 or 5 words.
- Simple English. Keep the words that tell it apart from similar names. Drop filler words.
- Keep every number, exactly as it is, and every abbreviation in capital letters that you do not know.
- No underscores, use spaces. Start with a capital letter. Do not invent anything.
Examples:
"Progression Music Start, Door opened by the block" -> "Progress music, door by block"
"Mogoth is balanced again after relay point 2" -> "Mogoth balanced at relay 2"
"Heroes_too_far_from_the_zone_during_fight" -> "Heroes too far in fight"

Answer with the number and the short name of each.

"""


def names(limit):
    out = os.path.join(DATA, "short-names.tsv")
    done = {r[0] for r in tsv(out)}
    todo = {}
    for r in tsv(os.path.join(ROOT, "resources", "Names_Arthur.tsv")):
        if len(r) > 1 and len(r[1]) > MAX and r[1] not in done:
            todo.setdefault(r[1], None)
    todo = list(todo)[:limit]
    # similar names next to each other, so that Qwen sees what tells them apart
    todo.sort(key=str.lower)
    schema = {"type": "array", "items": {"type": "object", "properties": {"n": {"type": "integer"}, "short": {"type": "string"}}, "required": ["n", "short"]}}
    print(f"{len(todo)} names to do, {len(done)} done", flush=True)
    failed, t0, count = [], time.time(), 0
    for i in range(0, len(todo), 30):
        rest = todo[i:i + 30]
        taken = {}
        for attempt in range(3):
            text = NAMES + ("Your last answers for these were too long, lost a number or were doubled. Shorter, please.\n\n" if attempt else "") + "\n".join(f"{n}. {x}" for n, x in enumerate(rest, 1))
            try:
                ans = ask(text, schema, 0.4 + 0.2 * attempt)
            except (ValueError, KeyError, OSError) as e:
                print("  no usable answer:", type(e).__name__, flush=True)
                time.sleep(3)
                continue
            for a in ans:
                if not 1 <= a["n"] <= len(rest):
                    continue
                full, s = rest[a["n"] - 1], re.sub(r"\s+", " ", a["short"].replace("_", " ")).strip(" .\"")
                if s and len(s) <= MAX and numbers(s) == numbers(full) and s.lower() not in taken.values() and full not in taken:
                    taken[full] = s.lower()
                    add(out, [[full, s[0].upper() + s[1:]]])
            rest = [x for x in rest if x not in taken]
            if not rest:
                break
        failed += rest
        count += len(taken)
        print(f"  {min(i + 30, len(todo))}/{len(todo)}, not solved {len(failed)}, {(time.time() - t0) / max(count, 1):.2f} s per name", flush=True)
    with open(os.path.join(DATA, "short-names-open.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(failed))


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
    if not a or a[0] not in ("names", "types"):
        sys.exit(__doc__)
    rq.wait_idle(3)
    names(lim) if a[0] == "names" else types(lim)
