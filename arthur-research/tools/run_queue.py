"""Gives Qwen one class after another through OpenCode, a new session for each.

  python arthur-research/tools/run_queue.py --next 5            the next 5 open classes of batches 1 and 2
  python arthur-research/tools/run_queue.py 12,176 12,145       these classes
  add --dry-run to only show the prompts

Before each class it waits until Qwen has been idle for a minute, so it does not disturb a session you are using.
Classes that already have a layout file are skipped. Logs: arthur-research/out/qwen-logs.
To stop it: Ctrl+C, or create the file arthur-research/out/STOP to stop after the current class.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
RES = os.path.join(ROOT, "arthur-research")
LOGS = os.path.join(RES, "out", "qwen-logs")
STOP = os.path.join(RES, "out", "STOP")
QUEUE = os.path.join(RES, "out", "queue.json")     # read by "Watch Qwen live.bat"
LIMIT = 30 * 60     # seconds for one class


def server():
    cfg = open(os.path.join(ROOT, "opencode.jsonc"), encoding="utf-8").read()
    return re.search(r'"baseURL": "(.+?)/v1"', cfg).group(1)


def busy():
    s = json.load(urllib.request.urlopen(server() + "/slots", timeout=15))
    return any(x["is_processing"] for x in s)


def wait_idle(seconds=60):
    since, told = None, False
    while True:
        if busy():
            since = None
            if not told:
                print("  Qwen is busy, waiting...", flush=True)
                told = True
        elif since is None:
            since = time.time()
        elif time.time() - since >= seconds:
            return
        time.sleep(3)


def opencode():
    base = os.path.join(os.path.dirname(shutil.which("opencode") or ""), "node_modules", "@opencode")
    for d, _, files in os.walk(base):
        if "opencode.exe" in files and os.path.getsize(os.path.join(d, "opencode.exe")) > 10 ** 7:
            return os.path.join(d, "opencode.exe")      # the .cmd wrapper cuts prompts at the first line break
    sys.exit("OpenCode was not found.")


def prompts(keys):
    import common
    import progress
    st = progress.todo()
    blocks = [b.strip("\n") for b in open(os.path.join(RES, "TASKS.md"), encoding="utf-8").read().split("```")[1::2]]
    main_, varies, hooks = blocks[0], blocks[1], blocks[2]
    assert "CAT_CLS" in main_ and varies.startswith("The size varies") and hooks.startswith("Start from base")
    out = {}
    for k in keys:
        if k not in st:
            sys.exit(f"{k} is not on the to-do list.")
        p = main_.replace("CAT_CLS", "%d_%d" % k).replace("CAT-CLS", "%d-%d" % k).replace("CAT,CLS", "%d,%d" % k).replace("CAT CLS", "%d %d" % k)
        g = progress.group(k, st[k])
        if g == 2:
            p += "\n" + varies
        elif g >= 3:
            p += "\n" + hooks
        if k in common.registered():
            p += "\nThe editor knows the first fields. Find the class in GameClasses/ or CoreClasses/ and use its reflectMembers2 function."
        out[k] = p
    return out


def next_keys(n):
    import progress
    st = progress.todo()
    # only batches 1 and 2: the gameplay objects (3 and 4) are done by Claude
    ks = [k for k in st if max(st[k]["sizes"]) and progress.group(k, st[k]) <= 2 and not os.path.exists(files(k)[0])]
    return sorted(ks, key=lambda k: (progress.group(k, st[k]), -st[k]["n"], k))[:n]


def files(k):
    return os.path.join(RES, "layouts", "%d_%d.txt" % k), os.path.join(ROOT, "facts", "class-%d-%d.md" % k)


def ask(exe, text, log, session=None):
    """One OpenCode run. Returns its session id."""
    cmd = [exe, "run", "--standalone", "--agent", "arthur", "--format", "json"] + (["--session", session] if session else []) + [text]
    with open(log, "ab") as f:
        env = dict(os.environ, QWEN_TRIES=log[:-6] + ".tries")      # layout.py counts the tests of this task there
        p = subprocess.Popen(cmd, cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT)
        try:
            p.wait(LIMIT)
        except BaseException as e:
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(p.pid)], capture_output=True)
            if not isinstance(e, subprocess.TimeoutExpired):
                raise
            print("  stopped: time limit reached", flush=True)
    m = re.search(rb'"sessionID":\s*"([^"]+)"', open(log, "rb").read())
    return m and m.group(1).decode()


def result(k):
    import layout
    lay, fact = files(k)
    if not os.path.exists(lay):
        return "no layout written"
    try:
        _, ok, total, rest, named, size, sus = layout.check(lay)
    except (Exception, SystemExit) as e:
        return f"layout has an error: {e}"
    s = "COMPLETE" if ok == total and not rest and not sus else "partial" if ok == total else "FAILS"
    return f"{s}, {ok}/{total} objects, {100 * named // max(size, 1)}% named" + (f", suspect: {', '.join(sus)}" if sus else "") + ("" if os.path.exists(fact) else ", no fact file")


def save(state):
    with open(QUEUE + ".tmp", "w", encoding="utf-8") as f:
        json.dump(state, f)
    for _ in range(20):
        try:
            return os.replace(QUEUE + ".tmp", QUEUE)
        except PermissionError:     # the window is reading it right now
            time.sleep(0.1)


def main():
    a = [x for x in sys.argv[1:] if x != "--dry-run"]
    if not a:
        sys.exit(__doc__)
    keys = next_keys(int(a[1])) if a[0] == "--next" else [tuple(map(int, x.split(","))) for x in a]
    ps = prompts(keys)
    if "--dry-run" in sys.argv:
        for k, p in ps.items():
            print(f"=== {k}\n{p}\n")
        return
    exe = opencode()
    os.makedirs(LOGS, exist_ok=True)
    state = {"start": time.time(), "pid": os.getpid(), "keys": ["%d,%d" % k for k in ps], "results": {}}
    save(state)
    for i, (k, p) in enumerate(ps.items(), 1):
        if os.path.exists(STOP):
            os.remove(STOP)
            print("Stopped by the STOP file.")
            break
        name = "(%d,%d)" % k
        if os.path.exists(files(k)[0]):
            print(f"{i}/{len(ps)} {name}: skipped, already has a layout", flush=True)
            state["results"]["%d,%d" % k] = "skipped"
            save(state)
            continue
        print(f"{i}/{len(ps)} {name}: {time.strftime('%H:%M')}", flush=True)
        wait_idle()
        if os.path.exists(files(k)[0]):
            print("  skipped, someone else did it meanwhile", flush=True)
            state["results"]["%d,%d" % k] = "skipped"
            save(state)
            continue
        print(f"  started at {time.strftime('%H:%M')}", flush=True)
        t, log = time.time(), os.path.join(LOGS, "%d_%d.jsonl" % k)
        open(log, "wb").close()
        open(log[:-6] + ".tries", "w").close()
        ses = ask(exe, p, log)
        if ses and not all(map(os.path.exists, files(k))):
            print("  not finished, asking it to continue once", flush=True)
            ask(exe, "Continue with the steps that are not done yet.", log, ses)
        state["results"]["%d,%d" % k] = res = result(k)
        save(state)
        print(f"  {res}  ({(time.time() - t) / 60:.1f} min)", flush=True)

    save({**state, "finished": True})


if __name__ == "__main__":
    main()
