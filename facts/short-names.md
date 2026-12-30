# Short, simple names in Arthuritis

Built 2026-12-28 for step 2.5. Only for display, names in the game files are not changed.

**What you see**
- At most 30 characters, no codes, no folders, one language. The original name and the whole English text are in the details.
- Equal names of the same type get the sector or a number: "Gate (S3)", "Gate 2".
- EN/FR in the logic map, or Advanced > French names, switches all windows. The old Hooks and Triggers windows use the short names too.
- **Own names:** "Rename" in the details. An empty name brings the normal one back. They are found by the search too.
- Own names are saved in `Documents/Arthuritis/own-names.tsv`, not next to the program, so that they stay when the program folder is deleted. They belong to level, type and original name.

**Where a name comes from, in this order:** own name, cleaned English name if it fits, short name by Qwen, name shortened by rules, name of the type.

**Rules for shortening** (`arthuritis/app/Names.cpp`): leave out "Sector 05 -", articles, small words and brackets. Then cut, but keep a short last word such as a number.

**Short names by Qwen:** `arthuritis/data/short-names.tsv`, built into the program. Made with `arthuritis/tools/qwen_texts.py names`. It can be stopped and continues later.

**Learned about asking Qwen**
- Mistakes in our script made Qwen look bad: with a JSON list as answer, an empty list was allowed, and Qwen returned one.
- Plain numbered lines are twice as fast as JSON.
- A number at the start of a name ("01 - MES") gets lost, because it looks like the number of the line. The script puts it back.
- The server became unreachable twice on 2026-12-28, once after a strict JSON request and once during plain ones after about 120 names. So the format is probably not the cause. **Unknown** why. The script keeps what is done and continues later.

**Checked:** all things that take part in rules, in all 14 levels: longest name 30, no equal names of one type, every thing has a name. Making the names takes under a second when a level opens, a rename about 0.1 seconds. Renaming with the mouse and accents works, and own names are still there after a restart. Level 3 saves the same 10 files. The speed stays at about 4 ms per picture.

**Names that lost an important word (2026-12-28)**
- Qwen finished: 2,987 of 3,121 long names are done, the rest is shortened by simple rules in the program.
- 631 of them had lost a word that tells them apart, such as "deactivation", "before" or the letter of "window A". A list of such word pairs is in `arthuritis/tools/qwen_texts.py` (`IMPORTANT`).
- `python arthuritis/tools/qwen_texts.py recheck` sends these names to Qwen again and says which words must stay. A new name is only taken if it lost less than the old one, and nothing new.
