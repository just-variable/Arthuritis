# Changing a rule in the Details window

Built 2026-12-29 (step 2.10 of the roadmap).

**How it works**
- Open a rule in Details and press **Change**. The sentence stays, but its parts can be clicked. **Done** goes back to reading.
- **WHEN:** "released" can become "not released", numbers and comparisons ("is at least") can be changed, and also "all of these" or "at least one of these".
- **DO:** for each command, the left list is the target, the right list is what it should do, and the value is below it if it has a meaning.
- **>** goes to the thing, **x** removes the command, **Add command** adds one.
- **Undo changes** brings the rule back to how it was before the first change since the level was loaded. It works for one rule at a time.
- A new command shows "Not finished" until it has a target and a command. What the game does with an unfinished command is **unknown**, so remove it before saving.
- "Yes (meaning unknown)": the game gives a yes with this command, but nobody knows what it is for. Leave it.

**Since 2026-12-30** this is in [the Triggers window](triggers-window.md), no longer in Details.

**Since step 4.5:** new rules, and waiting for another event, see [the Add window](adding-things-in-the-editor.md).

**Code:** `arthuritis/app/RuleEditor.cpp`. The lists come from `Picker.cpp`.

**Checked with a simulated mouse and all 13 levels**
- All 5,729 rules were opened: opening changes nothing. Random changes to each rule were undone completely.
- Level 3 after changing and undoing all 844 rules: the 10 saved files are the same as without any change.
- The gate lesson (close door to open door) was done in this window alone, saved and loaded again. Only `LVL03.KWN` changed.
- **Confirmed in the game (2026-12-29):** the user changed a rule in this window, and it worked.
