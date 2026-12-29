"""Hands cards to Qwen and takes finished parts.

  python arthuritis/tools/qwen.py run Q01 Q06     one card after another, a new session for each
  python arthuritis/tools/qwen.py take Q01        test a finished part and copy it into the project
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.dirname(HERE)
ROOT = os.path.dirname(ART)
QWEN = os.path.join(os.path.dirname(ROOT), "Arthuritis-Qwen")
sys.path[:0] = [HERE, os.path.join(ROOT, "arthur-research", "tools")]
import check            # noqa: E402
import run_queue as rq  # noqa: E402

LIMIT = 25 * 60     # seconds for one card
MAX_CHECKS = 9      # it is told to stop after 8 failed checks, but does not always do it
PARTS = json.load(open(os.path.join(ART, "contracts", "parts.json"), encoding="utf-8"))
SYSTEM = ("You write small, separate C++ parts for a level editor. Read RULES.md first and follow it exactly. "
          "Run commands exactly as given, from the project folder. If an action is denied, do not look for a way around it.")


def prepare(card):
    """Fresh copies of the contracts and rules, and OpenCode settings that only allow this card's two files."""
    part = PARTS[card]["part"]
    for d in ("contracts", "parts", "reports"):
        os.makedirs(os.path.join(QWEN, d), exist_ok=True)
    for f in ("test.h", part + ".h", part + "_test.cpp"):
        shutil.copy(os.path.join(ART, "contracts", f), os.path.join(QWEN, "contracts", f))
    shutil.copy(os.path.join(ART, "contracts", "parts.json"), os.path.join(QWEN, "contracts"))
    shutil.copy(os.path.join(ART, "tasks", "RULES.md"), QWEN)
    shutil.copy(os.path.join(HERE, "check.py"), QWEN)
    allow = lambda a, r: {"action": a, "resource": r, "effect": "allow"}
    deny = lambda a, r: {"action": a, "resource": r, "effect": "deny"}
    cfg = {
        "$schema": "https://opencode.ai/config.json", "model": "local/qwen", "default_agent": "parts", "share": "disabled",
        "providers": {"local": {"name": "Local Qwen", "package": "@opencode/ai/providers/openai-compatible", "settings": {"baseURL": rq.server() + "/v1"},
                                "models": {"qwen": {"name": "Qwen3-Coder-Next", "modelID": "qwen3-coder-next", "capabilities": {"tools": True, "input": ["text"], "output": ["text"]},
                                                    "limit": {"context": 65536, "output": 8192}}}}},
        "policies": [deny("provider.use", "*"), allow("provider.use", "local")],
        "permissions": [deny("*", "*"), allow("read", "*"), allow("glob", "*"), allow("grep", "*"), deny("question", "*"), deny("external_directory", "*"),
                        allow("shell", f"python check.py {card}"), deny("shell", "*>*"),
                        allow("edit", f"parts/{part}.cpp"), allow("edit", f"reports/{card}.md")],
        "agents": {"parts": {"description": "Writes one part per session", "mode": "primary", "system": SYSTEM}},
    }
    with open(os.path.join(QWEN, "opencode.jsonc"), "w", encoding="utf-8") as f:
        json.dump(cfg, f, indent="\t")


def ask(exe, text, log, session=None):
    cmd = [exe, "run", "--standalone", "--agent", "parts", "--format", "json"] + (["--session", session] if session else []) + [text]
    with open(log, "ab") as f:
        p = subprocess.Popen(cmd, cwd=QWEN, env=dict(os.environ, QWEN_TRIES=log[:-6] + ".tries"), stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT)
        try:
            end = time.time() + LIMIT
            while p.poll() is None:
                time.sleep(2)
                if time.time() > end or sum(1 for _ in open(log[:-6] + ".tries")) > MAX_CHECKS:
                    print("  stopped: too many checks or too much time", flush=True)
                    break
        finally:
            if p.poll() is None:
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(p.pid)], capture_output=True)
    m = re.search(rb'"sessionID":\s*"([^"]+)"', open(log, "rb").read())
    return m and m.group(1).decode()


def judge(card):
    """Tests Qwen's part with the project's own check and test, not with the copies in Qwen's folder."""
    part = PARTS[card]["part"]
    src = os.path.join(QWEN, "parts", part + ".cpp")
    if not os.path.exists(src):
        return False, "no part written"
    keep = check.BASE
    check.BASE = os.path.join(ART, "build", "judge")
    try:
        for d in ("contracts", "parts"):
            os.makedirs(os.path.join(check.BASE, d), exist_ok=True)
        for f in ("test.h", part + ".h", part + "_test.cpp", "parts.json"):
            shutil.copy(os.path.join(ART, "contracts", f), os.path.join(check.BASE, "contracts", f))
        shutil.copy(src, os.path.join(check.BASE, "parts"))
        return check.check(card)
    finally:
        check.BASE = keep


def run(cards):
    exe = rq.opencode()
    os.makedirs(rq.LOGS, exist_ok=True)
    state = {"title": "Arthuritis", "labels": {c: f"{c} {PARTS[c]['title']}" for c in cards}, "start": time.time(), "pid": os.getpid(), "keys": cards, "results": {}}
    rq.save(state)
    for card in cards:
        if os.path.exists(rq.STOP):
            os.remove(rq.STOP)
            print("Stopped by the STOP file.")
            break
        rq.wait_idle(5)
        print(f"{card} started at {time.strftime('%H:%M:%S')}", flush=True)
        prepare(card)
        part = PARTS[card]["part"]
        log = os.path.join(rq.LOGS, card + ".jsonl")
        open(log, "wb").close()
        open(log[:-6] + ".tries", "w").close()
        t = time.time()
        text = f"Your card is {card}: {PARTS[card]['title']}. NAME is {part}, so you write parts/{part}.cpp and reports/{card}.md. Read RULES.md, then contracts/{part}.h and contracts/{part}_test.cpp, and do the card."
        ses = ask(exe, text, log)
        if ses and sum(1 for _ in open(log[:-6] + ".tries")) < 8 and not os.path.exists(os.path.join(QWEN, "reports", card + ".md")):
            print("  not finished, asking it to continue once", flush=True)
            ask(exe, f"Continue. Finish parts/{part}.cpp, run python check.py {card}, and write reports/{card}.md.", log, ses)
        ok, out = judge(card)
        tries = sum(1 for _ in open(log[:-6] + ".tries"))
        state["results"][card] = ("COMPLETE, " if ok else "FAILS, ") + out.split("\n")[0]
        rq.save(state)
        print(f"  {state['results'][card]}  ({tries} checks, {(time.time() - t) / 60:.1f} min)", flush=True)
    rq.save({**state, "finished": True})


def take(card):
    ok, out = judge(card)
    print(out)
    if not ok:
        sys.exit("Not taken.")
    part = PARTS[card]["part"]
    shutil.copy(os.path.join(QWEN, "parts", part + ".cpp"), os.path.join(ART, "parts"))
    rep = os.path.join(QWEN, "reports", card + ".md")
    if os.path.exists(rep):
        shutil.copy(rep, os.path.join(ART, "reports"))
    print(f"Taken: arthuritis/parts/{part}.cpp")


if __name__ == "__main__":
    a = sys.argv[1:]
    if len(a) < 2 or a[0] not in ("run", "take") or any(c not in PARTS for c in a[1:]):
        sys.exit(__doc__)
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    run(a[1:]) if a[0] == "run" else [take(c) for c in a[1:]]
