# Arthur file research

Finds out what the Arthur (PC) level data means. Separate from the editor source, and only reads the game files.

| Item | Purpose |
|---|---|
| [ROADMAP.md](ROADMAP.md) | The plan, phase by phase |
| [QWEN-RULES.md](QWEN-RULES.md) | Rules to give Qwen at the start of every chat |
| [TASKS.md](TASKS.md) | Prompts to copy into Qwen |
| `tools/` | Python scripts that read the bytes. Qwen must not change them |
| `layouts/` | One file per class: the result of the work |
| `out/` | Saved results: full class list, save comparison, progress |

The scripts need only Python 3. Run them from `arthur-research/tools`:

```powershell
python progress.py
python classview.py 12 107
python layout.py ../layouts/12_107.txt
```

The game folder is set at the top of `tools/common.py`.

**Before the first use:** write the path of a clean game folder into `arthur-research/game-folder.txt`. The file is not part of the repository.
