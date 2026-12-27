@start "" pythonw -x "%~f0" %* & exit /b
"""Window that shows what Qwen is doing: which task of the current group, and its log.

Double-click this file. It only reads files, so closing it does not stop Qwen.
The first line starts Python with this same file (-x makes Python skip that line). Keep it as the first line.
"""
import ctypes
import glob
import json
import os
import time
import tkinter as tk
from tkinter import messagebox, ttk

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
LOGS = os.path.join(OUT, "qwen-logs")
QUEUE = os.path.join(OUT, "queue.json")
FACTS = os.path.join(os.path.dirname(os.path.dirname(OUT)), "facts")
BG, PANEL, FG, DIM = "#1e1f26", "#282a33", "#e6e6e6", "#8b8f9c"
BLUE, GREEN, RED, YELLOW = "#6cb6ff", "#7ee787", "#ff7b72", "#e3b341"


def alive(pid):
    k = ctypes.windll.kernel32
    h = k.OpenProcess(0x1000, False, int(pid or 0))
    if not h:
        return False
    code = ctypes.c_ulong()
    k.GetExitCodeProcess(h, ctypes.byref(code))
    k.CloseHandle(h)
    return code.value == 259


def by_claude():
    """Types decoded by Claude, as (key, name), taken from the fact files."""
    out = []
    for f in glob.glob(os.path.join(FACTS, "class-*.md")):
        try:
            with open(f, encoding="utf-8", errors="replace") as h:
                head = h.read(400)
        except OSError:
            continue
        if "decoded by Claude" in head:
            key = os.path.basename(f)[6:-3].replace("-", ",")
            first = head.split("\n", 1)[0]
            out.append((tuple(int(x) for x in key.split(",")), key, first.split(": ", 1)[1] if ": " in first else ""))
    return [(k, n) for _, k, n in sorted(out)]


def log_file(key):
    return os.path.join(LOGS, key.replace(",", "_") + ".jsonl")


def read_labels():
    """(title of the group, {key: text to show}). Decoding tasks have no labels and show their number."""
    try:
        with open(QUEUE, encoding="utf-8") as f:
            q = json.load(f)
        return q.get("title", "Decode types"), q.get("labels", {})
    except (OSError, ValueError):
        return "", {}


def read_queue():
    """(keys, state of each key, results, running). States: wait, now, done, skip."""
    try:
        with open(QUEUE, encoding="utf-8") as f:
            q = json.load(f)
    except (OSError, ValueError):
        return [], {}, {}, False
    keys, results = q["keys"], q.get("results", {})
    running = not q.get("finished") and alive(q.get("pid"))
    started = [k for k in keys if os.path.exists(log_file(k)) and os.path.getmtime(log_file(k)) >= q["start"]]
    state = {}
    for k in keys:
        if results.get(k, "").startswith("skipped"):
            state[k] = "skip"
        elif k in results or k in started and (k != started[-1] or not running):
            state[k] = "done"
        else:
            state[k] = "now" if k in started else "wait"
    return keys, state, results, running


def cut(t, n):
    lines = str(t).replace("\r", "").strip("\n").split("\n")
    more = [f"... {len(lines) - n} more lines"] if len(lines) > n else []
    return "\n".join("    " + x[:170] for x in lines[:n] + more) + "\n"


def entries(line):
    """One log line as a list of (text, style)."""
    try:
        d = json.loads(line)
    except ValueError:
        return []
    p, at = d.get("part") or {}, time.strftime("%H:%M:%S  ", time.localtime(d.get("timestamp", 0) / 1000))
    if d.get("type") == "text":
        return [("\n" + at, "dim"), ("Qwen\n", "qwen"), (p.get("text", "").strip() + "\n", "say")]
    if d.get("type") == "error":
        return [("\n" + at, "dim"), ("Error\n", "bad"), (json.dumps(d.get("error"))[:400] + "\n", "bad")]
    if d.get("type") != "tool_use":
        return []
    s, tool = p.get("state") or {}, str(p.get("tool"))
    i = s.get("input") or {}
    what = str(i.get("command") or i.get("path") or i.get("pattern") or "").replace("\\", "/").split("XXL-Editor/")[-1]
    name = {"shell": "Runs", "read": "Reads", "write": "Writes", "edit": "Changes", "grep": "Searches", "glob": "Looks for"}.get(tool, tool)
    out = [("\n" + at, "dim"), (name + "  ", "tool"), (what + "\n", "say")]
    if s.get("status") == "error":
        out.append((cut(s.get("error"), 5), "bad"))
    elif i.get("content") or i.get("newString"):
        out.append((cut(i.get("content") or i["newString"], 40), "code"))
    elif tool != "read":
        out.append((cut(s.get("output"), 14), "dim"))
    return out


class App:
    def __init__(self, root):
        self.root, self.pinned, self.shown, self.pos, self.buf, self.keys = root, None, None, 0, b"", []
        root.title("Qwen live")
        root.geometry("1000x640")
        root.minsize(640, 360)
        root.configure(bg=BG)
        top = tk.Frame(root, bg=BG)
        top.pack(fill="x", padx=16, pady=(12, 8))
        self.big = tk.Label(top, bg=BG, fg=FG, font=("Segoe UI Semibold", 20), anchor="w")
        self.big.pack(fill="x")
        self.small = tk.Label(top, bg=BG, fg=DIM, font=("Segoe UI", 10), anchor="w")
        self.small.pack(fill="x", pady=(0, 8))
        st = ttk.Style()
        st.theme_use("clam")
        st.configure("Q.Horizontal.TProgressbar", troughcolor=PANEL, background=GREEN, bordercolor=PANEL, lightcolor=GREEN, darkcolor=GREEN)
        self.bar = ttk.Progressbar(top, style="Q.Horizontal.TProgressbar")
        self.bar.pack(fill="x")
        body = tk.Frame(root, bg=BG)
        body.pack(fill="both", expand=True, padx=16, pady=(4, 14))
        left = tk.Frame(body, bg=BG)
        left.pack(side="left", fill="y", padx=(0, 10))
        head = dict(bg=BG, fg=DIM, font=("Segoe UI", 9), anchor="w")
        self.head = tk.Label(left, text="Qwen, this group", **head)
        self.head.pack(fill="x")
        self.list = tk.Listbox(left, width=26, height=10, bg=PANEL, fg=FG, font=("Segoe UI", 11), bd=0, highlightthickness=0,
                               selectbackground="#3d4252", selectforeground=FG, activestyle="none", exportselection=False)
        self.list.pack(fill="x")
        self.claude_head = tk.Label(left, **head)
        self.claude_head.pack(fill="x", pady=(10, 0))
        self.claude = tk.Listbox(left, width=26, bg=PANEL, fg=GREEN, font=("Segoe UI", 10), bd=0, highlightthickness=0,
                                 selectbackground=PANEL, selectforeground=GREEN, activestyle="none", exportselection=False)
        self.claude.pack(fill="both", expand=True)
        self.list.bind("<<ListboxSelect>>", self.pick)
        st.configure("Q.Vertical.TScrollbar", troughcolor=PANEL, background="#4a5063", bordercolor=PANEL, lightcolor="#4a5063", darkcolor="#4a5063", arrowcolor=DIM)
        st.map("Q.Vertical.TScrollbar", background=[("active", "#5d647a"), ("disabled", PANEL)])
        sb = ttk.Scrollbar(body, style="Q.Vertical.TScrollbar")
        sb.pack(side="right", fill="y")
        self.text = tk.Text(body, bg=PANEL, fg=FG, font=("Consolas", 10), wrap="word", bd=0, padx=12, pady=8,
                            highlightthickness=0, yscrollcommand=sb.set, state="disabled")
        self.text.pack(side="left", fill="both", expand=True)
        sb.config(command=self.text.yview)
        for n, c, f in (("dim", DIM, None), ("qwen", BLUE, "bold"), ("tool", GREEN, "bold"), ("say", FG, None), ("code", YELLOW, None), ("bad", RED, None)):
            self.text.tag_configure(n, foreground=c, font=("Consolas", 10, f) if f else ("Consolas", 10))
        self.fresh = True
        self.root.update()
        self.tick()

    def pick(self, _):
        s = self.list.curselection()
        if s:
            k = self.keys[s[0]]
            self.pinned = k if self.state.get(k) == "done" else None     # a click on the current task follows it again

    def tick(self):
        try:
            self.update()
        finally:
            self.root.after(1000, self.tick)

    def update(self):
        keys, state, results, running = read_queue()
        title, labels = read_labels()
        label = lambda k: labels.get(k, f"({k})")
        self.head["text"] = f"Qwen: {title}" if title else "Qwen, this group"
        self.keys, self.state = keys, state
        now = next((k for k in keys if state[k] == "now"), None)
        done = sum(state[k] in ("done", "skip") for k in keys)
        if self.pinned not in keys:
            self.pinned = None
        if not keys:
            self.big["text"], self.small["text"] = "No tasks yet", "Waiting for the first group..."
        elif now:
            quiet = max(0, int(time.time() - os.path.getmtime(log_file(now))))
            self.big["text"] = f"Task {keys.index(now) + 1}/{len(keys)}   {label(now)}"
            self.small["text"] = f"{done} finished   ·   last step {quiet // 60}:{quiet % 60:02} ago" + ("   ·   Qwen is still thinking about the next one" if quiet > 20 else "")
        elif running:
            self.big["text"] = f"Task {min(done + 1, len(keys))}/{len(keys)}   starts soon"
            self.small["text"] = f"{done} finished   ·   waits until Qwen has been free for a minute"
        elif done == len(keys):
            self.big["text"], self.small["text"] = f"All {len(keys)} tasks finished", "Tell Claude to review them. Click a task to read its log."
        else:
            self.big["text"], self.small["text"] = f"Stopped after {done}/{len(keys)}", "The group ended early. Tell Claude."
        self.bar.configure(maximum=max(len(keys), 1), value=done)

        view = self.pinned or now or next((k for k in reversed(keys) if state[k] == "done"), None)
        rows = []
        for i, k in enumerate(keys, 1):
            mark = {"now": "▶", "done": "✓", "skip": "–", "wait": " "}[state[k]]
            r = results.get(k, "")
            color = {"now": BLUE, "wait": DIM, "skip": DIM}.get(state[k], GREEN if not r or r.startswith("COMPLETE") else YELLOW)
            rows.append((f"  {mark}  {i}.  {label(k)}", color))
        if rows != getattr(self, "rows", None):
            self.rows = rows
            self.list.delete(0, "end")
            for i, (t, c) in enumerate(rows):
                self.list.insert("end", t)
                self.list.itemconfig(i, foreground=c, selectforeground=c)
        self.list.selection_clear(0, "end")
        if view:
            self.list.selection_set(keys.index(view))
            self.follow(view)
        mine = by_claude()
        if mine != getattr(self, "mine", None):
            self.mine = mine
            self.claude_head["text"] = f"Claude, finished: {len(mine)}"
            self.claude.delete(0, "end")
            for k, n in mine:
                self.claude.insert("end", f"  ✓  ({k})  {n}")

    def follow(self, key):
        path = log_file(key)
        if not os.path.exists(path):
            return
        if key != self.shown or os.path.getsize(path) < self.pos:
            self.shown, self.pos, self.buf = key, 0, b""
            self.write([], clear=True)
        with open(path, "rb") as f:
            f.seek(self.pos)
            new = f.read()
        self.pos += len(new)
        *lines, self.buf = (self.buf + new).split(b"\n")
        self.write([e for x in lines for e in entries(x)])

    def write(self, parts, clear=False):
        if not parts and not clear:
            return
        end = clear or self.fresh or self.text.yview()[1] > 0.999      # only scroll along when the user is at the bottom
        self.fresh = clear
        self.text["state"] = "normal"
        if clear:
            self.text.delete("1.0", "end")
        for t, style in parts:
            self.text.insert("end", t, style)
        self.text["state"] = "disabled"
        if end:
            self.root.update_idletasks()
            self.text.yview_moveto(1.0)


def main():
    try:
        ctypes.windll.shcore.SetProcessDpiAwareness(1)
    except (AttributeError, OSError):
        pass
    root = tk.Tk()
    try:
        App(root)
        root.mainloop()
    except Exception as e:      # there is no console that could show it
        messagebox.showerror("Qwen live", f"{type(e).__name__}: {e}")


if __name__ == "__main__":
    main()
