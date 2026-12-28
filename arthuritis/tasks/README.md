# Who does what

Only Claude changes this page. The plan behind it: [detailed plan](../../facts/arthuritis-detailed-plan.md). ✅ added, 🔶 in work, ⬜ open

| Card | Part | Who | State |
|---|---|---|---|
| Q01 | Trial: cut long texts | Qwen | ✅ |
| Q06 | Tell equal names apart | Qwen | 🔶 |
| Q08 | Back, forward and recent | Qwen | ✅ |
| Q09 | Search | Qwen | 🔶 |
| Q03, Q04 | One sentence and a group for each type | Qwen | ⬜ |
| Q02 | Short English names | Qwen | ⬜ |
| 2.1 | Folders, rules, check command | Claude | ✅ |
| 2.2 | The Arthuritis program | Claude | ✅ |
| 2.3 | Sketch of the logic map and the details | Claude | 🔶 waits for an opinion |
| 2.4 | Windows on another screen | Claude | ⬜ |
| 2.8 | Collect all links of a level: scenes, detectors, timers and more | Claude | 🔶 96% of events |

Q11 and Q12 were dropped: the second version of the logic map works differently, and Claude wrote it.

Next cards for Qwen, when their contracts are written: Q05 shorten French names, Q07 settings, Q10 filters, Q13 sentences, Q15 follow a chain, Q16 find broken rules.

## How it works

- `app/StandIns.cpp` has a simple version of Q09 by Claude. It switches itself off when the real part is added.
- `contracts/` what a part must do, and its test. Written by Claude, fixed while a card is open.
- `parts/` finished code parts, `data/` finished texts, `reports/` Qwen's reports.
- Qwen works in its own folder outside the project (`Arthuritis-Qwen`, next to it). It only gets the contracts, the rules and `check.py`. OpenCode lets it write only the two files of the current card.
- `python arthuritis/tools/qwen.py run Q01 Q06` gives Qwen these cards one after another.
- `python arthuritis/tools/qwen.py take Q01` tests a finished part and copies it into the project, after Claude has read it.
- `python arthuritis/tools/qwen_texts.py types` and `names` let Qwen write texts. They can be stopped and continue later.
- "Watch Qwen live" in `arthur-research` shows the cards too.
