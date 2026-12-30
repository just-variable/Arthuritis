# Who does what

Only Claude changes this page. The plan behind it: [detailed plan](../../facts/arthuritis-detailed-plan.md). ✅ added, 🔶 in work, ⬜ open

| Card | Part | Who | State |
|---|---|---|---|
| Q01 | Trial: cut long texts | Qwen | ✅ |
| Q06 | Tell equal names apart | Claude took it over | ✅ in `app/Names.cpp` |
| Q08 | Back, forward and recent | Qwen | ✅ |
| Q09 | Search | Claude took it over | ✅ |
| Q03, Q04 | One sentence for each type | Claude, from the notes | ✅ |
| Q02 | Short English names | Qwen, the rest as a text task | 🔶 about 820 left |
| 2.1 | Folders, rules, check command | Claude | ✅ |
| 2.2 | The Arthuritis program | Claude | ✅ |
| 2.3 | Sketch of the logic map and the details | Claude | ✅ |
| 2.4 | Windows on another screen | Claude | ✅ resizing sometimes gets stuck, for later |
| 2.5 | Short names everywhere, own names | Claude | ✅ |
| 2.6 | One selection, favourites | Claude | ✅ |
| 2.7 | One list to find everything | Claude | ✅ |
| 2.8 | Logic map: pins, connecting chains | Claude | ✅ |
| 2.9 | Clear details for objects | Claude | ✅ |
| 2.10 | Changing rules in Details | Claude | ✅ |
| 2.11 | Lines in the level | Claude | ✅ |
| 2.12 | "What happens if...?" and warnings | Claude | ✅ |
| 2.8 | Collect all links of a level: scenes, detectors, timers and more | Claude | 🔶 96% of events |

Q11 and Q12 were dropped: the second version of the logic map works differently, and Claude wrote it.

Q13, Q15 and Q16 are not needed as cards any more: Claude does steps 2.10 to 2.12. Text tasks go to a fast local model instead of Qwen, see `facts/text-tasks.md`.

## How it works

- `contracts/` what a part must do, and its test. Written by Claude, fixed while a card is open.
- `parts/` finished code parts, `data/` finished texts, `reports/` Qwen's reports.
- Qwen works in its own folder outside the project (`Arthuritis-Qwen`, next to it). It only gets the contracts, the rules and `check.py`. OpenCode lets it write only the two files of the current card.
- `python arthuritis/tools/qwen.py run Q01 Q09` gives Qwen these cards one after another.
- `python arthuritis/tools/qwen.py take Q01` tests a finished part and copies it into the project, after Claude has read it.
- Texts no longer go to Qwen: `python arthuritis/tools/text_tasks.py export` and `import FILE`, see [text tasks](../../facts/text-tasks.md).
- "Watch Qwen live" in `arthur-research` shows the cards too.
