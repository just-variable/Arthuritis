# Open questions

Rewritten 2026-12-27, at the end of phase 1. The full list of checks is in [verification-checklist.md](verification-checklist.md).

Remove a question here once a fact file answers it.

**For adding and removing objects (phase 3)**
- Does the game have fixed limits on the number of objects?
- Do old saved games still work after objects were added or removed?
- What do the values in the lists of game steps (12,26) mean?

**For your own content (phase 5)**
- What are the two extra values per animation?
- Which class are the sounds in the sound dictionary?
- What is in the end of particle geometry?

**For new levels (phase 6)**
- Is progress in an extra level saved?
- Can the menu show a new chapter?
- Does story mode continue into a new level?
- What are the pathfinding quadtree and the cell values? Characters need them to walk.

**Meaning only, nothing depends on it**
- The trigger actions without a name, 30% of all uses.
- The squad values `ogBytes` and `ogVeryUnk`.
- The drawing data of the Flash menus (13,27).

---
Basis: the other files in this folder.
