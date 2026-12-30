# Adding lifts and bridges

Made 2026-12-30 for step 4.8. Code: `arthuritis/app/AddThings.cpp`, `arthuritis/app/Lift.cpp`, `EditorInterface.cpp` (moving), types in `GameClasses`.

**State, 2026-12-30:** a new lift and a new bridge **work in the game**, tried by the user. Also checked in the editor on copies of all levels.

## Lifts, moving platforms (2,233)

All numbers: [class-2-233.md](class-2-233.md).

- The platform stores its own place, turn and way. When it is carried, the editor has to change these too, not only the model.
- New lifts do not take over the way of the original, because it only makes sense in the old place. They all start the same: 4 m up, 2 m per second, 2 seconds of pause, back and forth by themselves.
- In the Details window of an added lift: metres up, forward and sideways, speed, pause, "Moves by itself", "Tilts under a hero".
- When "Moves by itself" is off, it waits for a rule: 099E moves it to the end, 099F back to the start.
- Platforms cannot have another size: the game builds their place from place and turn only.
- A new lift lies with its top 0.11 above the floor. Slanted ones (more than 0.5 m difference) stand with their low end there. Alt places them freely.
- Cannot be copied: platforms that carry something else (6 of them), and platforms without a visible model.
- "Invisible" helper boxes have bit 0x1000 in the flags of their model (`relais.kif` in levels 3 and 6). **Inference:** the game does not draw them. They are not offered.

## Drawer bridges (2,45)

- The bridge has moving grounds for drawers and parts, and a fixed wall that blocks the way while it is closed.
- Rules: 0996 opens it, 0997 closes it. Events for rules: 1 "is open", 3 "is closed".
- The four ways on the walking maps belong to the old place, so new bridges have none (one bridge in level 3 has none either). Friends follow over a new bridge anyway, confirmed in the game by the user on 2026-12-30.
- The type is decoded in the editor now. The table `effects.tsv` had to use the new slot names `bridgeEvent1` and `bridgeEvent3`.

## Checks

- Unchanged levels are saved the same as before: 118 of 118 files.
- Everything that can be copied added in all 13 playable levels and the test level: all links, places, turns and lengths checked by a separate script, no errors.
- Everything added and removed again in all levels: no part left over.
- Window test on a copy of the test level: add, set, turn, save, open again, remove.
