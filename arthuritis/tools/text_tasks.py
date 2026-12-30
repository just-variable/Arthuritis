"""Text tasks for any AI model, as a TSV file.

  python arthuritis/tools/text_tasks.py export             writes the names that still need a better short name
  python arthuritis/tools/text_tasks.py import FILE        checks the answers and takes the good ones

Export writes to arthuritis/data/tasks: names.tsv and names-prompt.txt (what to tell the model).
Answers: one line for each name, the id, a tab and the short name. Extra columns or a header do no harm.
Import can be repeated. Wrong answers are listed and stay in the next export. Nothing here contacts a server.
"""
import hashlib
import os
import re
import sys

import qwen_texts as q

NAMES = os.path.join(q.DATA, "short-names.tsv")
OPEN = os.path.join(q.DATA, "short-names-open.txt")
TASKS = os.path.join(q.DATA, "tasks")

PROMPT = """The file names.tsv lists names of things and rules in a video game level (Arthur and the Minimoys). Write a short, clear name for each one, for a list in a level editor.

Columns: id, name, must_keep, old_short (a bad short name, only for comparison).

Rules:
- At most 30 characters, spaces included. Shorter is better.
- Simple English. If a word is French, translate it.
- The words in must_keep are the most important ones. You may shorten them, such as "deact." for deactivation. Leave out other words instead.
- Keep every number exactly as it is, and every abbreviation in capital letters that you do not know.
- Use spaces, no underscores. Start with a capital letter. Do not invent anything.
- Similar names must stay different from each other.

Answer only with TSV: one line for each row, the id, a tab and the new short name. No header, no other text. Do not skip a row.
"""


def key(full):
    return hashlib.sha1(full.encode()).hexdigest()[:8]    # stays the same if the list changes


def load():
    short = {r[0]: r[1] for r in q.tsv(NAMES)}
    unsolved = open(OPEN, encoding="utf-8").read().splitlines() if os.path.exists(OPEN) else []
    todo = {x: short[x] for x in short if q.lost_words(q.easy(x), short[x])}
    todo.update({x: "" for x in unsolved if x and x not in short})
    return short, todo


def export():
    _, todo = load()
    os.makedirs(TASKS, exist_ok=True)
    with open(os.path.join(TASKS, "names.tsv"), "w", encoding="utf-8", newline="") as f:
        f.write("id\tname\tmust_keep\told_short\n")
        for x in sorted(todo, key=str.lower):
            f.write("\t".join([key(x), q.easy(x).replace('"', ""), ", ".join(q.lost_words(q.easy(x), "")), todo[x]]) + "\n")
    with open(os.path.join(TASKS, "names-prompt.txt"), "w", encoding="utf-8") as f:
        f.write(PROMPT)
    print(f"{len(todo)} names written to {TASKS}")


def problem(full, new, old):
    name = q.easy(full)
    if not new:
        return "empty"
    if len(new) > q.MAX:
        return f"{len(new) - q.MAX} characters too long"
    if q.numbers(new) != q.numbers(name):
        return "a number is missing or wrong"
    lost = q.lost_words(name, new)
    if lost and (not old or not set(lost) < set(q.lost_words(name, old))):
        return "lost: " + ", ".join(lost)
    return ""


def take(path):
    short, todo = load()
    ids = {key(x): x for x in todo}
    taken, bad, unknown = {}, {}, 0
    for line in open(path, encoding="utf-8-sig", errors="replace"):
        cells = [c.strip().strip('"') for c in line.rstrip("\r\n").split("\t")]
        if len(cells) < 2 or not re.fullmatch(r"[0-9a-f]{8}", cells[0]):
            continue
        full = ids.get(cells[0])
        if not full:
            unknown += 1
            continue
        # the answer is the last cell if the model repeated the other columns
        new = q.repair(q.easy(full), re.sub(r"\s+", " ", cells[-1].replace("_", " ")).strip(" ."))
        why = problem(full, new, todo[full])
        if why:
            bad[full] = (new, why)
        else:
            taken[full] = new
            bad.pop(full, None)
    if taken:
        short.update(taken)
        with open(NAMES + ".new", "w", encoding="utf-8", newline="") as f:
            f.write("".join(f"{a}\t{b}\n" for a, b in short.items()))
        os.replace(NAMES + ".new", NAMES)
    for full, (new, why) in list(bad.items())[:20]:
        print(f"  not taken: {q.easy(full)} -> {new}   ({why})")
    print(f"{len(taken)} taken, {len(bad)} not good enough, {len(ids) - len(taken) - len(bad)} without an answer, {unknown} already done or unknown")
    if taken:
        export()


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    a = sys.argv[1:]
    if a == ["export"]:
        export()
    elif len(a) == 2 and a[0] == "import":
        take(a[1])
    else:
        sys.exit(__doc__)
