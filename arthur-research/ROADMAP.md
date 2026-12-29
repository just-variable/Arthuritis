# Roadmap: understanding Arthur's level data

**The plan for the whole project is now in [ROADMAP.md](../ROADMAP.md).** This file is kept as the record of how the object types were decoded.

## Where we are (2026-12-26)

| Part of a level | State |
|---|---|
| File structure of GAME, LVL and STR | Works. An independent reader finds every object in all 14 levels |
| Saving without edits | Works for 13 of 14 levels. Same size, sector files identical, only recalculated numbers differ. Level 0 was not saved, so it is untested |
| 154 classes with every field listed | Load with the right size. Field meanings are only partly known |
| 27 classes with a raw tail | Partly understood. Mostly hooks |
| 184 classes the editor does not know | Kept as raw bytes |

The last two rows are the job. Of those 211 classes, 3 are always empty and 8 only hold level data for objects in `GAME.KWN`. That leaves **200 classes to decode, 4 of them already done**.

**Why it matters:** object ids change when objects are added or removed. The editor updates ids only in fields it knows. Until the ids inside raw data are found, adding or deleting objects can silently break a level.

## Who does what

| Who | Job |
|---|---|
| Scripts | Read bytes and decide if a layout is right. The model never reads binary files itself |
| Qwen | Paused by the user on 2026-12-27 after 16 classes and 3 trials. Before that: batches 1 and 2, one class per chat: look at the output, write a layout, test it, write a short fact file |
| You | Start chats, run the game and editor tests |
| Claude | All remaining batches, review after each group, tools, editor code. Stop at 70% of the 5-hour limit |

## Phases

### Phase 0: check Qwen (3 chats)
First set up the coding agent.

Three classes whose answer we already know, marked in [TASKS.md](TASKS.md). **Go on only if at least 2 of 3 pass.** Otherwise the setup or the prompt needs changing first.

**Result 2026-12-27: passed, 3 of 3.** All field positions and sizes were right. Qwen does guess meanings, so those need review.

### Phase 1: small fixed-size classes (batch 1, 47 classes)
Every object has the same size, so each byte column has one meaning. This is the best work for Qwen and covers the most objects.
**Done when:** `progress.py` shows no batch 1 classes, or the rest are marked stuck.

**First ten, 2026-12-27:** all pass and are reviewed. Four stayed as they were, four needed a better field name or type, (13,45) was split differently, and (12,131) passed with wrong field borders. The checker now warns about that last case. Review every group: a pass alone is not proof.

### Phase 2: small classes with varying size (batch 2, 32 classes)
These contain lists or text. Qwen must find the count field first. Many belong to the menu and effects system.

### Phase 3: small hooks, groups and components (batch 3, 43 classes)
The gameplay objects. Their first fields are known, so start from `base/hook.txt` or `base/group.txt`. **Most valuable for a level editor.**

**Done 2026-12-27:** all 43 classes have a complete layout and a fact file, made by Claude. Lesson: rescue zones (2,51) hold a hidden 16-byte id of a (12,115) object in `GAME.KWN`, without the usual marker. Look for such ids in other classes too.

### Phase 4: large hooks and enemies (batch 4, 52 classes)
Hundreds of bytes each. Work in pieces: name what is certain, leave the rest in `rest`. Partial results are useful here, above all the references.

**Done 2026-12-27:** batches 1, 2 and 4 are complete too, made by Claude. Only batch 5 is left. Rules an editor must follow when adding or deleting objects:
- (2,51) zones and (2,24) save points each point by UUID to their own object in `GAME.KWN`. (4,10) lists every zone of its level.
- (12,35) start points find beacons by number (sector, kluster, handler, position), not by id.
- (6,14) enemy looks and (4,9) push-block groups point into a sector file without storing which one.
- (2,64) beacons are linked in both directions.

### Phase 5: large single objects (batch 5, 22 classes)
Mostly one object per level. Few examples, so expect many unknowns. Lowest priority.

**Done 2026-12-27:** 21 of 22 complete, made by Claude. (13,27), the menu files, is partial: its drawing data is not explained, and its last 4 bytes are a link that must be updated too. (13,46) lists all kinds of small decoration, (12,22) links to every menu, display and camera of a level.

### Phase 6: meanings
A correct layout says where fields are, not what they do. For the fields that matter, change one value in the editor, run the game and compare. This needs you.

## In parallel, not for Qwen

1. Save level 0 again and compare it.
2. Build the editor once Visual Studio is ready.
3. Register `CKGroupRoot` for Arthur. The files match its layout exactly, and it is what keeps the Hooks window closed.
4. Decode the level data of the 8 `GAME.KWN` classes (`--kind global`).
5. Add reviewed layouts to the editor, batch by batch.

## Review after each batch

1. Run `python arthur-research/tools/progress.py --save`.
2. Ask Claude to review the new layouts and fact files.
3. Only then are they moved from draft to reviewed, and listed in `facts/README.md`.
