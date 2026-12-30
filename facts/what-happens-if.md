# "What happens if...?" and warnings

Built 2026-12-29 (step 2.12 of the roadmap).

**What it does**
- Choose an event, such as "released" on a plate, and see step by step which rules start, what they do, and what follows from that. It opens with the toolbar button, or with "What happens?" next to an event in Details.
- Yellow text says what is not certain, such as "only if the door is open".
- "not at the start of the level": the rule needs another change first. It is folded away.
- "goes in a circle": the chain starts itself again and again.
- The second tab lists rules that look broken: no target, no command, an incomplete WHEN, a command that this kind of thing does not know, or the wrong kind of value.

**It is a prediction, not a test**
- It starts from the state at the beginning of the level. The hero is in the sector where the event happens.
- What a command leads to is in `arthuritis/data/effects.tsv`. Only some types are in it: doors, timers, counters, cutscenes, dialogues, platforms, camera beacons, breakable zones, drawer bridges, sectors, detectors and game steps. Doors and timers are confirmed by experiments in the game, the others are **inference** from names.
- Unknown: whether stopping a cutscene also sends its "end" event. The program assumes it does not.
- How long cutscenes and dialogues take is not known, so then it says "may be stopped before that".
- **Inference:** rules without any event, only with states such as "door is open", start when the state changes.

**Checked**
- The chain of the gate in level 3 is what the experiments showed: pressed > cutscene > door opens during it. Released > door closes > timer of 4 seconds > music stops.
- The [timed gate](test-timed-gate.md) without its third rule: the program finds the circle that this rule prevents.
- 10,255 chains in the 13 levels with rules: at most 0.6 ms, none too long to show.
- 0 warnings in the original levels. Partly by design: the list of normal commands (`arthuritis/data/commands.tsv`, 351) was made from these levels. Three rules broken on purpose were all found.
