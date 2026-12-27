# Open questions

Short list. The full list, with ids and tests, is in [verification-checklist.md](verification-checklist.md).

Remove a question here once a fact file answers it.

- Does a level saved with no edits match the original?
- Are the 8 skipped LVL header bytes always zero?
- Is 167 the right game manager id?
- Which classes in the PC files are unregistered?
- Which class is the root of Arthur's hook groups?
- Which globals are in `GAME.KWN`, and which have level-specific data?
- Which raw bytes contain object ids?
- What is in the raw tail of enemy group (4, 94)?
- What are the pathfinding quadtree layout and the cell meanings?
- What are the two extra values per animation?
- Which class are the wave objects in the sound dictionary?
- Do the Test button addresses match the disc version?

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
