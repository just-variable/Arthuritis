# Locked gates, keys and cages

Read on 2026-12-30 from all gates of the game and from the game code. The editor can add one now. **The user confirmed on 2026-12-31 that it works in the game, from the first key to the open gate.**

## The gate (2,56)

- One to three wings. One wing: level 2 "s01", level 7 "s06", level 9 "s01". Gates with more wings close off a whole room, and cannot be copied yet.
- `gatePadlocks` = number of padlocks, 1 to 3. The list of nodes after the wings and walls: first the padlocks, then the **key**, then the **bar**. The key hangs directly under the sector.
- It also has: one animation list for each hero, a sound list for each wing and one more, two places for heroes (bar and key), two camera beacons (2,22) (at the gate and at the key), dust and a shake (6,20) that all gates of a level share.
- The camera beacons must be there, the game does not check for them. The ways for enemies (12,2) can be empty.

| Event | Meaning |
|---|---|
| 1 | A padlock is open, the next key is needed |
| 2, 3 | A hero tries to open a padlock, stops trying |
| 5, 6, 7 | Arthur, Selenia, Betameche opens the gate |
| 9 | The last padlock is open. **The gate then opens by itself** |

| Command | Meaning |
|---|---|
| 0996 | Close the first wing. Gates with one wing use this when the fight starts |
| 0997 | Close the second wing |
| 099A | Close all wings and start again from the first padlock (probably) |

## The key

- An enemy carries it. He appears at a **wave** of the fight zone (`constrainedSpawnPoints`) whose flag is 4 or more.
- His settings must allow it: bit 5 of the attack bits. In the file they are the 4 bytes at 59 of `settings2`. Small sword seides have 0x27, archers have bit 6.
- The second flag of the fight in the enemy group (4,94) must be 1, and the fight must link to the gate and to the main squad.
- 0D01 with the number of the wave on the fight zone sends him.

## The cage

New fights have one now: [hero-cage.md](hero-cage.md). What follows is about fights without it.

- **A fight works without a cage.** All 9 places in the game code that ask for the cage were read. Eight can deal with "no cage": an enemy who holds a hero then goes back to his own place. The ninth is for one special scene. It is started by another kind of object, never by a grab.
- Bit 2 of the attack bits (carry a hero to the cage) does nothing without a cage.

## New enemies until the gate is open

- A squad state with `autoRespawn` 255 sends no new enemies. Other values are the number of a list of times. State 0 of nearly every squad is "no new enemies".
- 65535 as the number of enemies means no limit.

## In the editor

Add window, "Fights", "Fight with a locked gate". Or in the Details of an added fight: "Add a locked gate", with 1 to 3 padlocks. The gate comes from level 2 ("s01"), with the start settings of level 7, because the one of level 2 belongs to the lesson with Pinpin.

A zone and three triggers come with it, and can be changed:

1. A hero enters the zone: fight mode on, gate closes, key carrier comes, zone off.
2. Padlock open: the next key carrier comes.
3. Last padlock open: no more new enemies (squad state 0).

Removing the fight also removes its gate, zone and triggers. Removing only the gate makes it a normal fight with two enemies again.

**To be tried in the game:** does the gate close, does the key appear, does each padlock open, and does another key carrier come after the last padlock (event 1 may also happen then).

Code: `addGate`, `linkGate`, `triggersForGate` in `arthuritis/app/AddThings.cpp`, windows in `Fight.cpp`. Dust effects in the common file shifted links in sentinels, cages and scenes: see [raw-links-into-sectors.md](raw-links-into-sectors.md).
