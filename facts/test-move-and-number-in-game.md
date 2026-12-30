# Fourth test: move an object and change a number

Both changes are on the gate at the start of level 3, `s01_mec_Porte`.

| Change | Where | Result in the game, 2026-12-27 |
|---|---|---|
| Height 105 to 107 | Local Position (second number) of its node | **Confirmed:** the gate hangs higher |
| `ckhdUnk0_C` 5 to 0.3 | Hooks window | **No difference**, neither when the gate opens nor when it closes |
| `ckhdUnk0` 1.8 to 0.6 and `ckhdNonFinalFloat` 2 to 0.2, both at once | Hooks window | **Confirmed:** opens only a small part of the way, and both opens and closes slowly |

- **Confirmed by the user:** the closed gate still blocks the way, although there is a gap under it.
- **Confirmed:** both changes are in the saved level.
- The pressure plate next to it is not suitable for moving: it sits in a fitted hole on a narrow path with a drop on both sides.

# What we know about doors (2,101)

**Confirmed**
- The barrier is separate from the model. Moving the node moves only the picture. The barrier is probably `ckhdGround`, a fixed ground of its own ("Ground statique"). **Rule for the editor:** a tool that moves doors must move both. Arthuritis does since 2026-12-29.
- Three numbers. There are only 13 different sets in the 108 doors of the game.
- `ckhdUnk6` is the second leaf. Doors with one leaf have none.

**The three numbers**, from the test above and all 108 doors

| Field | Meaning | Evidence |
|---|---|---|
| `ckhdUnk0` | **How far a leaf moves** | Smaller value, smaller opening in the game. Two leaves: 1 to 2.7, the widest doors 3.8. One leaf: 2 to 6 |
| `ckhdNonFinalFloat` | **Speed, for opening and closing** | Smaller value, slower in the game. 0.85 to 6 in all doors |
| `ckhdUnk0_C` | Unknown | 2 to 5, added in Arthur |

**Names of the events**, confirmed: the conditions connected to them have the same name in every level. The first two belong to doors, the others to pressure plates (2,21).

| Field | Name in the game files | Uses |
|---|---|---|
| `ckhdUnk9` / `ckhdUnk10` | Ouverture / Fermeture (opening, closing) | 22 / 54 |
| `ckhpsUnk10` / `ogEvent5` | Activation / Désactivation (pressed, released) | 123 / 75 |
| `ckhpsUnk12` | Activation par un héros (by a hero) | 10 |
| `ogEvent4` | Activation par un mécanisme (by a mechanism) | 17 |

This also works for other types: an event is named by the conditions that listen to it.

**In the editor:** known names of values and events are in `resources/Events_Arthur.json`, under `properties`. The Hooks window shows them instead of the code names.

**Wrong guesses, corrected:** `ckhdUnk0_C` is not the opening distance and not the closing speed. At 0.3 the gate opened and closed normally.

**Not exact:** both numbers were changed in one test. A third of the distance was expected, the user saw about 20% or less. So the unit of the distance is not certain.
