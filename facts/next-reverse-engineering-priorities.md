# Reverse-engineering priorities

**Steps 1 and 2 are done.** The current plan is `arthur-research/ROADMAP.md`. The list below is the original order.

1. **Round trip of the PC files.** Load each level from a copy, save it elsewhere with no edits, and compare every LVL and STR byte.
2. **Inventory of unknown classes**, including those with a raw tail.
3. **Ids inside raw data**, and the right sector for each unbound reference.
4. **Hook root group** and hook layouts.
5. **`GAME.KWN` layout** for Arthur.
6. **Enemy group (4, 94)**, squads and fight zones.
7. **Names** of events, properties and beacons.
8. **Pathfinding quadtree.**
9. **Animation and sound extras.**
10. **Fog, effects and particles.**

Step 1 comes first because every later result depends on the files surviving a save. Use the disc version as the baseline.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
