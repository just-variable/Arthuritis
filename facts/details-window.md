# The Details window: what it says about a thing

Built 2026-12-29 (step 2.9 of the roadmap).

**Order**
1. Name, and one sentence that says what this type of thing is.
2. For squads, fight zones and detectors: the most important facts.
3. What it is told to do: each command once, with all rules that give it.
4. What it sets off: each event, with the rules that wait for it. Then the events that nothing uses.
5. Settings with a known meaning. All others are folded away under "Not understood yet".

- Every blue or green name can be clicked.
- All texts are in `arthuritis/data/details.tsv`: sentences (`text`), readable names of settings (`setting`) and clearer words for events (`event`). Code: `Describe.cpp`, `MapWindow::details`.
- "(probably)" and "probably" mean that it is a guess from names or typical values.
- **Limit:** about 65 types of objects are only partly known to the program. They show the sentence and the rules, but almost no settings. Their layouts in `arthur-research/layouts` could be used for that later.

**Found out about enemy groups**
- **Data, strong:** the number of enemies of a squad is the length of its lists of respawn times. A second number in the file (`ogVeryUnk`) is the same in all 42 squads that were checked (levels 3, 5, 7, 9, 12).
- **Data:** the kinds of enemies are stored in the fight zone, as links to pools: weakling, flying, brute, weakling on a Moustik.
- **Unknown:** the number 0 to 2 for each enemy (`ogt1`). It is neither the place in the list of pools (fits 85 of 109 squads) nor the kind of enemy (34 of 109). So the window does not say which enemy is of which kind.
- **Unknown:** the maximum number for each pool. 65535 in 61 of 72 cases probably means no limit.

**Checked:** up to 25 things of every type in the 13 levels with rules were opened, no errors, at most 13 ms. Two rare types have no sentence: (12,172) and (12,272). Level 3 still saves the same 10 files.

**Since 2026-12-30:** triggers are no longer listed or changed here. A button opens [the Triggers window](triggers-window.md).
