# The Triggers window

Made on 2026-12-30, asked for by the user: everything about triggers is in one window. Code: `arthuritis/app/TriggerWindow.cpp`, the parts to change a trigger are in `RuleEditor.cpp`.

- It shows the **selected thing**: the triggers it starts, buttons for a new trigger, and the triggers that change or check it.
- A click on a line shows that trigger below, to change, rename, undo or remove. The thing stays selected.
- **Add condition**: see [conditions](conditions.md).
- If a trigger itself is selected, for example in the map, it is shown together with a thing that belongs to it.
- Details only has a button with the number of triggers. The Add window only adds things.
- **Search all triggers** at the top finds every trigger of the level by its name, what it waits for and what it does.
- An empty trigger is shown in red at the top, with a button that opens it. It has no connection to anything, so it could not be found by clicking a thing.
- The old window with the tree of all triggers is in the Advanced menu.
- In the windows it is now "trigger" everywhere, not "rule". New ones are called `new_trigger_01`. The older `new_rule_01` still count as added.

**Clicking somewhere else** in the level (floor, scenery, nothing) now selects nothing, and the arrows go away. The back button brings the thing back. Windows and the view do not move.

**Checked** with a simulated mouse: floor, plate, background, back; all 3,451 triggers of six levels opened, changed at random and undone completely.
