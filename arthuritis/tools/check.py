"""Builds one part and runs its test.   python check.py Q01

Works in Qwen's folder (check.py next to contracts/) and in the project (tools/check.py).
Before building, it refuses code that could touch files, programs or the network. That is a guard rail, not a sandbox.
"""
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
BASE = HERE if os.path.isdir(os.path.join(HERE, "contracts")) else os.path.dirname(HERE)
ALLOWED = set("algorithm array cctype climits cmath cstdint deque functional initializer_list iterator limits list map memory numbers numeric optional queue set span sstream stack string string_view tuple unordered_map unordered_set utility variant vector".split())
FORBIDDEN = ("system popen _popen fopen freopen tmpfile exec spawn remove rename getenv putenv asm __asm extern goto reinterpret_cast volatile "
             "fstream ifstream ofstream filesystem thread socket Windows LoadLibrary signal abort exit _exit quick_exit atexit throw main").split()


def problems(text):
    out = []
    for no, line in enumerate(text.split("\n"), 1):
        line = line.rstrip("\r")
        if line.endswith("\\") or "??" in line or "%:" in line:
            out.append(f"line {no}: a line must not end with \\ or contain ?? or %:")
        m = re.match(r"\s*#\s*(.*)", line)
        if m:
            inc = re.match(r'include\s*(?:<([a-z_]+)>|"\.\./contracts/([a-z_]+)\.h")\s*(//.*)?$', m[1])
            if not inc or inc[1] and inc[1] not in ALLOWED:
                out.append(f"line {no}: not allowed: {line.strip()}   (only standard headers such as <string>, <vector>, <algorithm>, and the contract)")
            continue
        code = re.sub(r'"(\\.|[^"\\])*"|\'(\\.|[^\'\\])*\'|//.*', " ", line)
        for w in re.findall(r"[A-Za-z_]\w*", code):
            if w in FORBIDDEN or w.startswith("__"):
                hint = "  (use std::erase or std::remove_if)" if w == "remove" else ""
                out.append(f"line {no}: the word {w} is not allowed{hint}")
    return out


def vcvars():
    for f in sorted(glob.glob(r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Auxiliary\Build\vcvarsall.bat")):
        return f
    sys.exit("The C++ compiler was not found. This is not your mistake: stop and report it.")


def check(card):
    """Returns (ok, text)"""
    info = json.load(open(os.path.join(BASE, "contracts", "parts.json"), encoding="utf-8")).get(card)
    if not info:
        return False, f"There is no code part {card}."
    name = info["part"]
    src = os.path.join(BASE, "parts", name + ".cpp")
    if not os.path.exists(src):
        return False, f"parts/{name}.cpp does not exist yet."
    text = open(src, encoding="utf-8", errors="replace").read()
    bad = problems(text)
    if bad:
        return False, "NOT BUILT:\n" + "\n".join(bad[:8])
    out = os.path.join(BASE, "build", name)
    os.makedirs(out, exist_ok=True)
    exe = os.path.join(out, "test.exe")
    if os.path.exists(exe):
        os.remove(exe)
    bat = os.path.join(out, "build.bat")
    with open(bat, "w") as f:
        f.write(f'@call "{vcvars()}" x86 >nul 2>nul\n@cd /d "%~dp0"\n@cl /nologo /std:c++20 /EHsc /O2 /D_MSVC_STL_HARDENING=1 /MD /W3 /Zc:char8_t- /utf-8 "..\\..\\contracts\\{name}_test.cpp" "..\\..\\parts\\{name}.cpp" /Fe:test.exe\n')
    p = subprocess.run(["cmd", "/c", bat], capture_output=True, text=True, errors="replace", stdin=subprocess.DEVNULL, timeout=120)
    if not os.path.exists(exe):
        err = [re.sub(r"^.*[\\/](?=\w+\.(cpp|h)\()", "", x) for x in p.stdout.split("\n") if " error " in x]
        return False, "BUILD FAILED:\n" + "\n".join(err[:8] or p.stdout.split("\n")[-8:])
    try:
        r = subprocess.run([exe], cwd=out, capture_output=True, text=True, encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL, timeout=15)
    except subprocess.TimeoutExpired:
        return False, "The test ran longer than 15 seconds. Is there an endless loop?"
    if r.returncode == 0 and "CHECKS OK" in r.stdout:
        return True, r.stdout.strip()
    return False, (r.stdout.strip()[-2500:] or "") + (f"\nThe program crashed (code {r.returncode & 0xffffffff:X})." if r.returncode not in (0, 1) else "")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    ok, text = check(sys.argv[1])
    if os.environ.get("QWEN_TRIES"):
        with open(os.environ["QWEN_TRIES"], "a") as f:
            f.write("ok\n" if ok else "failed\n")
        n = sum(1 for _ in open(os.environ["QWEN_TRIES"]))
        if not ok and n >= 8:
            text += "\nThis was try number %d. Stop now and write the report." % n
    print(text + ("\nDONE. Now write the report." if ok else ""))
    sys.exit(0 if ok else 1)
