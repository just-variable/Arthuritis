# Scripts for reading Arthur's files

In `arthur-research/tools`. They only read the game files, need Python 3, and do not depend on the editor.

| Script | Purpose |
|---|---|
| `kwn.py` | Finds every object in GAME, LVL and STR. Stops on any offset that does not fit |
| `classview.py` | Byte patterns of one class |
| `layout.py` | Tests a layout on every object of a class |
| `progress.py` | Checks all layouts, shows what is left |
| `inventory.py` | Full class list |
| `compare_levels.py` | Compares saved levels with the originals |

**Tested:** the known class (12,140) passes on all 10,202 objects. Deliberately wrong layouts fail. References written as plain numbers are flagged.

**Limit:** a matching layout proves size and references, not the meaning of a field. Two neighbouring fields of the same type can be swapped without notice.

Plan: `arthur-research/ROADMAP.md`.

---
Basis: Arthur PC files read with `arthur-research/tools`, 2026-12-26. Labels are explained in [README.md](README.md).

**Added 2026-12-27**
- `run_queue.py`: gives Qwen one class after another through OpenCode, with a new session, a time limit of 30 minutes and an automatic check for each. `--next 5` takes the next open classes.
- `arthur-research/Watch Qwen live.bat`: a window with the task count (such as 3/10) and Qwen's log. It is one file: the first line starts Python with the rest. It reads `out/queue.json` and `out/qwen-logs`, and changes nothing.
- `layout.py` prints a `HINT` when a number is probably four single bytes.
