# Hooks: what they do, in plain words

Added 2026-12-28 at the user's request.

**How hooks and triggers are linked (Confirmed)**
- A hook holds no WHEN and DO itself. Its built-in behaviour comes from its type, and the triggers connect it to the rest of the level.
- **To the hook:** an action of a trigger has the hook as its target. The target is an id, or a UUID for objects shared between levels.
- **From the hook:** a condition checks an event of the hook (the hook holds a list of (12,141) objects) or a property of it (the (12,141) object points to the hook).
- The name of such a (12,141) object is `name of the object :: what happened`.

| Level | Hooks | Commanded by triggers | Triggers wait for them | Either | Only their group is used |
|---|---|---|---|---|---|
| 2 | 491 | 246 | 133 | 306 | 22 |
| 3 | 676 | 240 | 41 | 259 | 136 |
| 6 | 472 | 152 | 101 | 202 | 35 |
| 13 | 218 | 41 | 50 | 75 | 0 |

The "commanded" column was counted a second time from the game files with a separate script: the same numbers.

**In the editor**
- Hooks window, section "In plain words", for hooks and groups: "Triggers tell it to", "Triggers wait for" and "Part of group". A line opens to show the whole trigger. "Open this trigger" jumps to it.
- In the plain words of a trigger, ">" jumps to the hook or group that receives the action.
- "Find hook" in the Scene graph window clears the search, opens the tree at the hook and shows its details. Without a hook of its own, the object shows the hook of the nearest object above it. Otherwise a message says there is none.
- Both trees open at whatever was selected elsewhere.

**Limits**
- Hook types that are not decoded are covered too: their raw data is searched for event ids. A chance match is possible but very unlikely.
- It does not show links between hooks without a trigger, or what a type does on its own.

**Where:** `IGObjectLogic` and `getObjectLogic` in `EditorUI/IGTriggerEditor.cpp`, `goToHook`, `goToGroup`, `goToTrigger` and `goToHookOfNode` in `EditorInterface.cpp`.

**Checked** with simulated clicks in level 3, and by drawing every trigger, hook and group of all 14 levels. Level 3 saved unchanged: same size, 239 of the known harmless bytes differ.
