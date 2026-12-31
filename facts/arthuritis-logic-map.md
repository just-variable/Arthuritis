# The logic map and the details window (step 2.3)

Second version, 2026-12-28. For looking only, editing still happens in the old windows. The code is `arthuritis/app/MapWindow.cpp`.

**What the user wants from it:** a simple graph to understand things visually, such as "pressure plate > rule > door". Enough space between the boxes. Nothing may disappear or jump because of a click.

**How it works**
- A new map shows one thing, what is directly before and after it, and for each rule the most important thing behind it. Objects come first, then scenes, then sounds and dialogues. The heroes come last, because half the level uses them.
- **Click:** selects, the map does not move. Everything that leads to the thing or comes from it stays bright, the rest gets darker.
- **+ and - on a box:** show or hide its causes (left) or effects (right). The clicked box stays where it is, others make room but never change their order.
- **Double-click** or "New map from here": a new map.
- The line at the top is the way the user took. Click a name to go back.
- "Large" gives the map nearly the whole window, "Fit" shows all of it.
- 4 or more similar things are one box ("5 x Breakable object"). A + adds at most 6 boxes, the last one can be "12 more". A click opens such a box.
- Main lines connect a box with the one it came out of. Other connections are thinner, and their text shows below the mouse.
- **Pin:** the small pin in the corner of a box, or "Pin" in the details. Pinned things stay in every new map, until "Unpin all" or another level. Pinning itself moves nothing.
- If a chain of at most 4 steps leads from a pinned thing to the new map, or back, the map shows it. With the plate of the gate pinned, a map of the door shows plate > rule > scene > rule > door.
- If there are several chains, the one that starts farthest from the middle is used, because the shortest one skips the scene. Chains over things with more than 30 links, such as the heroes, are not used. They would connect everything with everything.
- Pinned things without such a chain get their own row at the bottom.
- "Fit" really shows the whole map, also if the texts get small. A new map stays readable instead.
- Everything glides to its new place in about half a second.

**Checked:** 3290 maps in all 14 levels, with random + and -: no crash, no overlapping boxes, at most 30 boxes. Changing levels works. Level 3 still saves the same 10 files as the old editor.

**Pins, checked 2026-12-28:** about 120,000 random maps with 1 to 4 pins in the 13 levels with rules: no overlapping boxes, no pinned thing missing, at most 44 boxes.

**What did not work (first version)**
- Every click built a new map around the clicked box, so the user lost their place. Gliding alone would not have solved that.
- Two steps in each direction with everything on it: too many boxes, texts and lines crossed.
- For this version, Qwen's cards Q11 and Q12 (what to show, where to put it) are no longer needed. Their files were removed.

**Known weak points**
- Commands without a known meaning are shown as a code, such as "command 0501".
- Many names are still clumsy ("Slab pressure Grate"). Qwen's short names come in step 2.5.
- Two different things can have the same name. Q06 will tell them apart.

**Search fixed on 2026-12-30:** from the second search on, the list of results was behind the map window, because it opens without focus. It is now always in front, and a click into the field marks the old text, so typing replaces it.
