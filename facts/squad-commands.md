# Commands of a squad, and what its numbers mean

Read from the game code and checked with the triggers of 10 original levels, 2026-12-31. Not tried in the game yet.

## The commands (squad, class 4,24)

| Command | What it does | Proof |
|---|---|---|
| 0D00 n | Switch to state n: place, formation, and if new enemies come. Enemies that are there stay | code 4BDAC0, n is always a state |
| 0D02 n | **Bring the missing enemies of kind n at once**, without waiting. Only while the leading hero is inside the fight | code 4BF570. n is a kind of enemy of the zone in 164 of 164 uses |
| 0D03 | Bring all missing enemies, of every kind | code 4BF2E0, used once |
| 0D07 | Remove the enemies of the squad | code 4BF1D0 |
| 0D0D n | Begin in state n next time | code 4BDBA0, used once (level 2, the archers) |

**Correction:** 0D02 was called "use list of respawn times number" before. That was wrong: in 94 of the 164 uses there is no list with that number. The list of respawn times is not chosen by a command. It belongs to the state (`autoRespawn`, 255 = no new enemies).

## Leaving the fight and coming back

When the leading hero leaves the border, the enemies go away and the squad goes back to its begin state. That is 0 unless 0D0D changed it, and 0 means rest. A start zone that works only once does not wake it again.

- New fights now send 0D0D 1 at the start, and 0D0D 0 when the fight is over or the gate is open.
- Fights made before: the button "Repair this fight" in Details adds what is missing.

## Names of the states

- The makers gave names to many states. They are in the conditions of the triggers: "S05_Squad_Tracker :: Escorte est l'état courant". Property 0 of the squad, and the first number is the state.
- Examples: No spawn, Attack tracker 01, Escort, Retreat (Retrait), Attack key carrier, Brute on, Brute off, Waiting.
- States without a name: the editor shows which trigger switches to them.
- New squads have two: 0 rest, 1 fight.
- Code: `arthuritis/app/SquadWords.cpp`.

## Start zone and fight zone

- **Fight (sword): the main thing.** It holds the enemies, their number and places, and the border.
- **Start zone (green): only the switch.** It tells the trigger "Fight starts" that somebody entered. Then it is switched off.
- Both show the same trigger, because it connects them: one starts it, the other gets its commands.
- The border of the fight alone wakes the zone, but not the squad. So without a start (this zone or another trigger) no normal enemies come.
