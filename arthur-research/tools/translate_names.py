"""Lets the local model translate the French object names of gameplay objects and groups into English.

  python arthur-research/tools/translate_names.py 1          task 1: glossary of the recurring words
  python arthur-research/tools/translate_names.py 2 3 ... 10 tasks 2 to 10: the names, most used first
  python arthur-research/tools/translate_names.py more       tasks 11 and up: triggers, events, cutscenes, dialogues, cameras
  python arthur-research/tools/translate_names.py todo       trigger names as numbered files for another translator
  python arthur-research/tools/translate_names.py take       check their answers in translation/done and use them
  python arthur-research/tools/translate_names.py export     write resources/Names_Arthur.tsv for the editor
  python arthur-research/tools/translate_names.py merge      write all names into translation/names-en.tsv
  python arthur-research/tools/translate_names.py check      flag names that do not follow the glossary

It talks to llama-server directly, 20 lines per request, and checks every answer: no line missing, all numbers kept.
Prefixes such as mec_ and vie_ are never sent, the script puts them back. Results are in arthur-research/translation.
Finished lines are kept, so a task can be started again after a stop. Game files are only read.
"""
import json
import os
import re
import sys
import time
import urllib.request
from collections import Counter

import run_queue as rq

DIR = os.path.join(rq.RES, "translation")
GLOSSARY = os.path.join(DIR, "glossary.tsv")
NAMES = 9       # tasks 2 to 10
SIZE = 20
LOG = None      # shows messages in the Qwen window
MORE = 300      # names per task from 11 on
# tasks from 11 on: (title, classes), most useful for the editor first
SETS = [("Triggers", [(12, 163), (12, 160), (12, 142)]), ("Trigger conditions", [(12, 141), (8, 25), (12, 37), (12, 187), (12, 214)]),
        ("Cutscenes and dialogues", [(12, 61)]), ("Cameras", [(7, 1), (7, 10), (12, 8)])]
CONTEXT = """The names come from the level files of the French video game "Arthur and the Minimoys" (Arthur et les Minimoys, 2006). They are short labels that the developers gave to objects.
Proper names stay as they are: Arthur, Sélénia, Bétamèche, Darkos, Maltazard, Mogoth, Gamoul, Mul-Mul, Minimoy, Séide, Pashmi. Codes, abbreviations and words that are already English also stay as they are."""


def base(name):
    b = re.sub(r"(_\d+)+$", "", str(name).split(" (/")[0]).strip()
    return re.sub(r"^[sS]\d+_", "", b)


def all_names():
    """(name, number of objects), most used first. Without the sector prefix and the counter at the end."""
    import common
    c = Counter()
    for n in common.kwn.levels(common.GAME):
        for o in common.level(n).objects():
            if o.name and o.cat in (2, 4):
                c[base(o.name)] += 1
    return sorted(c.items(), key=lambda t: (-t[1], t[0]))


def split(name):
    m = re.match(r"((?:mec|vie|her|MEC|VIE)_)?(.*)", name, re.S)
    return m.group(1) or "", m.group(2)


def parts(name):
    """The texts of a name that are translated one by one: 'A :: B' has two."""
    p = (re.sub(r"^(Dct|Dom)_", "", x.strip()) for x in split(base(name))[1].split(" :: "))
    return [x for x in p if x]


def more_tasks():
    """[(label, [texts])] for tasks 11 and up, without texts that tasks 2 to 10 already cover."""
    import common
    seen = {split(n)[1] for n, _ in all_names()}
    objs = [o for n in common.kwn.levels(common.GAME) for o in common.level(n).objects() if o.name]
    tasks = []
    for title, classes in SETS:
        c = Counter(p for o in objs if (o.cat, o.cls) in classes for p in parts(o.name) if p not in seen and re.search(r"[^\W\d_]{3,}", p))
        seen |= set(c)
        texts = [p for p, _ in sorted(c.items(), key=lambda t: (-t[1], t[0]))]
        chunks = [texts[i:i + MORE] for i in range(0, len(texts), MORE)]
        tasks += [(f"{title} {i}/{len(chunks)}", x) for i, x in enumerate(chunks, 1)]
    return tasks


def translations():
    import glob
    en = {}
    for p in sorted(glob.glob(os.path.join(DIR, "names-[0-9]*.tsv"))):
        en.update(read(p))
    return en


def export():
    en = {k: v for k, v in translations().items() if k != v}
    with open(os.path.join(rq.RES, "..", "resources", "Names_Arthur.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.writelines(f"{k}\t{v}\n" for k, v in sorted(en.items()))
    print(len(en), "translations written for the editor")


def template(text):
    """Names that differ only in numbers are translated once: 'Porte 02' and 'Porte 03' are 'Porte #'."""
    return re.sub(r"\d+", "#", re.sub(r"(_\d+)+$", "", text))


def todo():
    """Write the trigger names as numbered templates to translation/todo, for a translator other than the local model."""
    os.makedirs(os.path.join(DIR, "todo"), exist_ok=True)
    c = Counter(template(s) for label, texts in more_tasks() if label.startswith("Trigger") for s in texts)
    items = sorted(c)       # similar names next to each other
    for i in range(0, len(items), 300):
        with open(os.path.join(DIR, "todo", f"{i // 300 + 1:02}.txt"), "w", encoding="utf-8", newline="\n") as f:
            f.writelines(f"{j}|{s}\n" for j, s in enumerate(items[i:i + 300], 1))
    print(len(items), "texts in", -(-len(items) // 300), "files")


def end_first(french, english):
    """'Fin_cine_dalles' was often answered as 'Slabs cine End': make it 'End of slabs cine'."""
    if re.match(r"fin(?![a-zé])", french, re.I) and len(re.findall(r"\bEnd(?![a-z])", english)) == 1:
        before, after = re.split(r"[ _]End(?![a-z])", english, maxsplit=1) if re.search(r"[ _]End(?![a-z])", english) else ("", "")
        if before:
            return f"End of {before}{after}"
    return english


def take():
    """Check translation/done/NN.txt against todo/NN.txt and write names-11.tsv with the numbers put back."""
    import glob
    gl, en, problems = read(GLOSSARY), {}, 0
    for p in sorted(glob.glob(os.path.join(DIR, "todo", "*.txt"))):
        q = p.replace("todo", "done")
        if not os.path.exists(q):
            continue
        src = dict(l.rstrip("\n").split("|", 1) for l in open(p, encoding="utf-8") if "|" in l)
        out = dict(l.rstrip("\n").split("|", 1) for l in open(q, encoding="utf-8") if "|" in l)
        for n, s in src.items():
            o = out.get(n, "").strip()
            if not o:       # left out means: stays the same. Report it if it still looks French
                w = [x for x in words(s) if gl.get(x, x).lower() != x]
                if w or re.search(r"[éèêàçùûîô]", re.sub(r"(?i)s[ée][ïi]de|s[ée]l[ée]nia|b[ée]tam[èe]che", "", s)):
                    problems += 1
                    print(f"{os.path.basename(p)} {n}: missing, looks French: {s}")
            elif o.count("#") != s.count("#") or "\t" in o:
                problems += 1
                print(f"{os.path.basename(p)} {n}: number of # differs: {s} -> {o}")
            else:
                en[s] = end_first(s, o)
        for n in out.keys() - src.keys():
            problems += 1
            print(f"{os.path.basename(p)} {n}: no such line")
    rows = {}
    for label, texts in more_tasks():
        for s in texts:
            o = en.get(template(s))
            if o:
                nums = iter(re.findall(r"\d+|#", s))      # a few names contain a real "#"
                tail = re.search(r"(_\d+)*$", s).group() if template(s) != re.sub(r"\d+", "#", s) else ""
                o = re.sub("#", lambda m: next(nums), o)
                o = re.sub(r"(?<!\d)(0*)([123])th\b", lambda m: m[1] + m[2] + {"1": "st", "2": "nd", "3": "rd"}[m[2]], o)
                rows[s] = o + tail
    with open(os.path.join(DIR, "names-11.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.writelines(f"{k}\t{v}\n" for k, v in rows.items())
    print(len(en), "texts accepted,", len(rows), "names translated,", problems, "problems")


def words(text):
    return {w.lower() for w in re.findall(r"[^\W\d_]{3,}", text)}


def read(path):
    if not os.path.exists(path):
        return {}
    with open(path, encoding="utf-8") as f:
        return dict(line.rstrip("\n").split("\t")[:2] for line in f if "\t" in line)


def ask(prompt):
    body = {"model": "qwen3-coder-next", "temperature": 0.2, "max_tokens": 2000, "messages": [{"role": "user", "content": prompt}]}
    r = urllib.request.Request(rq.server() + "/v1/chat/completions", json.dumps(body).encode(), {"content-type": "application/json"})
    waited = 0
    while True:
        try:
            return json.load(urllib.request.urlopen(r, timeout=300))["choices"][0]["message"]["content"]
        except OSError as e:        # PC B asleep, cable out, server restarting: wait and go on
            if waited == 0:
                print(f"  {time.strftime('%H:%M')} Qwen is not reachable, waiting: {e}", flush=True)
                if LOG:
                    LOG("PC B is not reachable. Waiting, I will go on by myself when it is back.")
            waited += 30
            if waited > 6 * 3600:
                raise
            time.sleep(30)


def good(src, out):
    return bool(out) and "\t" not in out and len(out) <= 3 * len(src) + 40 and sorted(re.findall(r"\d+", src)) == sorted(re.findall(r"\d+", out))


def batch(lines, rules, log):
    """lines: {source: text shown to the model}. Returns {source: translation} for the lines that pass the check."""
    todo, done = list(lines), {}
    for size in (SIZE, 5, 1):           # what fails is asked again in smaller groups
        for i in range(0, len(todo), size):
            part = todo[i:i + size]
            text = ask(f"{CONTEXT}\n\n{rules(part)}\n\nAnswer with exactly {len(part)} lines in the form NUMBER|ENGLISH and nothing else.\n\n"
                       + "\n".join(f"{j}|{lines[s]}" for j, s in enumerate(part, 1)))
            got = dict(re.findall(r"^\s*(\d+)\s*\|\s*(.+?)\s*$", text, re.M))
            for j, s in enumerate(part, 1):
                if good(s, got.get(str(j), "")):
                    done[s] = got[str(j)]
            log("\n".join(f"{s}  →  {done.get(s, '(asked again)')}" for s in part))
        todo = [s for s in todo if s not in done]
        if not todo:
            break
    return done


def glossary_rules(_):
    return ("Translate each French word into the English word that fits these object names. The examples after the word show how it is used, do not translate them. "
            "Use one short translation, no explanation. Ignore missing accents. If it is a proper name, a code, an abbreviation or already English, repeat it unchanged.")


def name_rules(gl):
    def rules(part):
        w = set().union(*(words(s) for s in part))
        known = "\n".join(f"{k} = {v}" for k, v in sorted(gl.items()) if k in w and k != v.lower())
        return ("Translate each French object name into short, natural English. Keep all numbers, underscores, codes and signs such as -> in place. "
                "Accents are often missing. Names that are already English or only a code are repeated unchanged. Do not explain anything."
                + (f"\n\nAlways use these translations:\n{known}" if known else ""))
    return rules


def run(task, log, texts=None):
    """Returns the result line. texts: given for tasks 11 and up."""
    names = [] if texts else all_names()
    if task == 1:
        c, ex = Counter(), {}
        for n, _ in names:
            for w in words(split(n)[1]):
                c[w] += 1
                ex.setdefault(w, []).append(split(n)[1])
        src = {w: f"{w}   (examples: {'; '.join(ex[w][:3])})" for w, k in c.most_common() if k >= 4}
        path, rules = GLOSSARY, glossary_rules
    elif texts:
        src = {s: s for s in texts}
        path, rules = os.path.join(DIR, f"names-{task:02}.tsv"), name_rules(read(GLOSSARY))
    else:
        texts = list(dict.fromkeys(split(n)[1] for n, _ in names if split(n)[1]))
        k = -(-len(texts) // NAMES)
        src = {s: s for s in texts[(task - 2) * k:(task - 1) * k]}
        path, rules = os.path.join(DIR, f"names-{task:02}.tsv"), name_rules(read(GLOSSARY))
    have = read(path)
    todo = [s for s in src if s not in have]
    for i in range(0, len(todo), SIZE):
        new = batch({s: src[s] for s in todo[i:i + SIZE]}, rules, log)
        with open(path, "a", encoding="utf-8", newline="\n") as f:
            f.writelines(f"{s}\t{t}\n" for s, t in new.items())
    n = sum(s in read(path) for s in src)
    return f"{'COMPLETE' if n == len(src) else 'partial'}, {n}/{len(src)} {'words' if task == 1 else 'names'}"


def merge():
    en = {}
    en = translations()
    names, missing = all_names(), 0
    with open(os.path.join(DIR, "names-en.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("french\tenglish\tobjects\n")
        for n, c in names:
            p, s = split(n)
            missing += bool(s) and s not in en
            f.write(f"{n}\t{p + en.get(s, s)}\t{c}\n")
    print(f"{len(names)} names written, {missing} without a translation")


def check():
    """Cheap check without a model: names in which a glossary word was not translated as agreed."""
    gl, bad, total = read(GLOSSARY), [], 0
    for fr, en in translations().items():
            total += 1
            out = en.lower()
            miss = [w for w in words(fr) if gl.get(w, w).lower() != w and w in words(en) and w not in gl.values()]
            wrong = [w for w in words(fr) if gl.get(w, w).lower() != w and gl[w].lower()[:4] not in out and w not in miss]
            if miss or wrong:
                bad.append((fr, en, miss, wrong))
    print(f"{total} names, {len(bad)} flagged")
    for k, i in (("left in French", 2), ("translated differently", 3)):
        c = Counter(w for b in bad for w in b[i])
        print(f"{k}: {sum(bool(b[i]) for b in bad)} names;", ", ".join(f"{w} {n}" for w, n in c.most_common(25)))
    return bad


def main():
    a = sys.argv[1:]
    if a == ["merge"]:
        return merge()
    if a == ["todo"]:
        return todo()
    if a == ["take"]:
        return take()
    if a == ["export"]:
        return export()
    more = []
    if a == ["more"]:
        more = more_tasks()
        a = [str(i) for i in range(11, 11 + len(more))]
    if a == ["check"]:
        check()
        return
    if not a or not all(x.isdigit() and 1 <= int(x) <= NAMES + 1 for x in a) and not more:
        sys.exit(__doc__)
    os.makedirs(DIR, exist_ok=True)
    os.makedirs(rq.LOGS, exist_ok=True)
    keys = {f"names-{int(x):02}": int(x) for x in a}
    label = {k: "Glossary" if t == 1 else f"Names, part {t - 1}" for k, t in keys.items()}
    if more:
        label = {k: more[t - 11][0] for k, t in keys.items()}
    state = {"start": time.time(), "pid": os.getpid(), "title": "Translate names", "keys": list(keys), "labels": label, "results": {}}
    rq.save(state)
    for k, t in keys.items():
        print(f"{label[k]}: {time.strftime('%H:%M')}", flush=True)
        t0 = time.time()
        with open(os.path.join(rq.LOGS, k + ".jsonl"), "w", encoding="utf-8") as f:
            def log(text):
                f.write(json.dumps({"type": "text", "timestamp": int(time.time() * 1000), "part": {"text": text}}) + "\n")
                f.flush()
            log(f"Starting: {label[k]}")
            global LOG
            LOG = log
            state["results"][k] = res = run(t, log, more[t - 11][1] if more else None)
        rq.save(state)
        print(f"  {res}  ({(time.time() - t0) / 60:.1f} min)", flush=True)
    rq.save({**state, "finished": True})


if __name__ == "__main__":
    main()
